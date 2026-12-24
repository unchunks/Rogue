#include "Gameplay/Skills/SkillSystem.h"

#include <algorithm>
#include <cstdlib>
#include <random>

#include "Core/GameEvents.h"
#include "Gameplay/Skills/AbilitySystem.h"
#include "Gameplay/Systems/CombatSystem.h"

extern std::mt19937 random_engine;
extern std::uniform_int_distribution<int> random_num;

namespace
{
bool isOccupiedByAny(
    Ivec2 _pos,
    const Character& _leader,
    const std::vector<Partner>* _partners,
    const std::vector<Enemy>& _enemies)
{
    if (_leader.getState() != DEAD && _leader.getDataPos() == _pos)
    {
        return true;
    }
    if (_partners != nullptr)
    {
        for (const auto& partner : *_partners)
        {
            if (partner.getState() != DEAD && partner.getDataPos() == _pos)
            {
                return true;
            }
        }
    }
    for (const auto& enemy : _enemies)
    {
        if (enemy.getState() != DEAD && enemy.getDataPos() == _pos)
        {
            return true;
        }
    }
    return false;
}

Enemy* findAliveEnemyAt(Ivec2 _pos, std::vector<Enemy>& _enemies)
{
    for (auto& enemy : _enemies)
    {
        if (enemy.getState() != DEAD && enemy.getDataPos() == _pos)
        {
            return &enemy;
        }
    }
    return nullptr;
}

bool tryKnockback(
    Character& _target,
    Ivec2 _stepOffset,
    const Character& _leader,
    const std::vector<Partner>* _partners,
    const std::vector<Enemy>& _enemies,
    const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
    EventBus* _eventBus)
{
    if (_stepOffset.x == 0 && _stepOffset.y == 0)
    {
        return false;
    }

    const Ivec2 dest = _target.getDataPos() + _stepOffset;
    if (!SkillSystem::IsWalkableTile(_floor, dest))
    {
        return false;
    }
    if (isOccupiedByAny(dest, _leader, _partners, _enemies))
    {
        return false;
    }

    _target.setDataPos(dest);
    if (_eventBus)
    {
        _eventBus->Publish(LogMessageEvent{_target.getName() + "は ふきとばされた！"});
    }
    return true;
}

void applySkillEffectOnHit(
    const SkillData& _skill,
    Ivec2 _stepOffset,
    Character& _user,
    Character& _target,
    int _damageDealt,
    const Character& _leader,
    const std::vector<Partner>* _partners,
    const std::vector<Enemy>& _enemies,
    const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
    EventBus* _eventBus)
{
    // 与ダメ依存の使用者側効果（ドレイン・反動）は対象が倒れても発動する
    if (_skill.effect == SkillEffect::DRAIN && _damageDealt > 0 && _user.getState() != DEAD)
    {
        const int drainHeal = std::max(1, _damageDealt * _skill.effectValue / 100);
        const int prevHp = _user.getNowHP();
        CombatSystem::ProcessHeal(_user, drainHeal, _eventBus);
        const int actual = _user.getNowHP() - prevHp;
        if (actual > 0 && _eventBus)
        {
            _eventBus->Publish(LogMessageEvent{
                _user.getName() + "は 体力を " + std::to_string(actual) + " すいとった！"
            });
        }
    }
    else if (_skill.effect == SkillEffect::RECOIL && _damageDealt > 0 && _user.getState() != DEAD)
    {
        const int recoil = std::max(1, _damageDealt * _skill.effectValue / 100);
        const int actual = _user.applyDirectDamage(recoil, true);
        if (actual > 0 && _eventBus)
        {
            const Ivec2 uPos = _user.getDataPos();
            _eventBus->Publish(CombatEvent{
                _skill.name,
                _user.getName(),
                actual,
                _user.getState() == DEAD,
                false,
                _user.getType() == PLAYER,
                uPos.x,
                uPos.y
            });
            _eventBus->Publish(LogMessageEvent{
                _user.getName() + "は 反動で " + std::to_string(actual) + "のダメージを受けた！"
            });
        }
    }

    if (_target.getState() == DEAD)
    {
        return;
    }

    if (_skill.effect == SkillEffect::STUN && _skill.effectValue > 0)
    {
        const bool stunned = _target.applyStun(_skill.effectValue);
        if (_eventBus)
        {
            _eventBus->Publish(LogMessageEvent{_target.getName() + (stunned ? "は しびれて 動けなくなった！" : "は しびれを こらえた！")});
        }
    }
    else if (_skill.effect == SkillEffect::POISON && _skill.effectValue > 0)
    {
        if (AbilitySystem::BlocksPoison(_target))
        {
            if (_eventBus)
            {
                _eventBus->Publish(LogMessageEvent{_target.getName() + "の 清めの血が どくを防いだ！"});
            }
        }
        else
        {
            _target.applyPoison(_skill.effectValue);
            if (_eventBus)
            {
                _eventBus->Publish(LogMessageEvent{_target.getName() + "は どく状態になった！"});
            }
        }
    }
    else if (_skill.effect == SkillEffect::SLEEP && _skill.effectValue > 0)
    {
        if (AbilitySystem::BlocksSleep(_target))
        {
            if (_eventBus)
            {
                _eventBus->Publish(LogMessageEvent{_target.getName() + "は 寝ずの番で ねむらなかった！"});
            }
        }
        else
        {
            const bool asleep = _target.applySleep(_skill.effectValue);
            if (_eventBus)
            {
                _eventBus->Publish(LogMessageEvent{_target.getName() + (asleep ? "は ねむってしまった！" : "は ねむけを こらえた！")});
            }
        }
    }
    else if (_skill.effect == SkillEffect::KNOCKBACK)
    {
        tryKnockback(_target, _stepOffset, _leader, _partners, _enemies, _floor, _eventBus);
    }
}

void executeOffensiveHit(
    const SkillData& _skill,
    Ivec2 _stepOffset,
    Character& _user,
    Character& _target,
    const Character& _leader,
    const std::vector<Partner>* _partners,
    const std::vector<Enemy>& _enemies,
    const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
    EventBus* _eventBus)
{
    if (_skill.powerMultiplier <= 0.0)
    {
        // ステータス技（子守の花粉等）
        applySkillEffectOnHit(_skill, _stepOffset, _user, _target, 0, _leader, _partners, _enemies, _floor, _eventBus);
        return;
    }

    const int hits = (_skill.effect == SkillEffect::MULTI_HIT && _skill.effectValue > 1) ? _skill.effectValue : 1;
    const bool forceCrit = (_skill.effect == SkillEffect::HIGH_CRIT);
    int totalDamage = 0;

    for (int h = 0; h < hits; ++h)
    {
        if (_target.getState() == DEAD || _user.getState() == DEAD)
        {
            break;
        }
        const DamageResult res = CombatSystem::ApplyDamageWithAbilities(
            _user,
            _target,
            _skill.powerMultiplier,
            true,
            _eventBus,
            forceCrit
        );
        totalDamage += res.finalDamage;
    }

    applySkillEffectOnHit(_skill, _stepOffset, _user, _target, totalDamage, _leader, _partners, _enemies, _floor, _eventBus);
}

void healAndCureAlly(Character& _ally, int _percent, EventBus* _eventBus)
{
    if (_ally.getState() == DEAD)
    {
        return;
    }
    const bool hadAilment = _ally.isPoisoned() || _ally.isSleeping() || _ally.isStunned();
    const int speedKeep = _ally.getSpeedBoostTurns();
    if (hadAilment)
    {
        _ally.clearStatusConditions();
        if (speedKeep > 0)
        {
            _ally.applySpeedBoost(speedKeep);
        }
    }

    const int healAmount = std::max(1, _ally.getMaxHP() * _percent / 100);
    const int prevHp = _ally.getNowHP();
    CombatSystem::ProcessHeal(_ally, healAmount, _eventBus);
    const int actual = _ally.getNowHP() - prevHp;

    if (_eventBus)
    {
        if (actual > 0)
        {
            _eventBus->Publish(LogMessageEvent{
                _ally.getName() + "の HPが " + std::to_string(actual) + "回復した！"
            });
        }
        if (hadAilment)
        {
            _eventBus->Publish(LogMessageEvent{_ally.getName() + "の 体が 軽くなった！"});
        }
    }
}

DIRECTION directionBetween(Ivec2 _from, Ivec2 _to)
{
    const int dx = _to.x - _from.x;
    const int dy = _to.y - _from.y;
    if (std::abs(dx) >= std::abs(dy))
    {
        if (dx < 0) return LEFT;
        if (dx > 0) return RIGHT;
    }
    if (dy < 0) return UP;
    if (dy > 0) return DOWN;
    return NO_DIRECTION;
}

bool hasLineOfSight(
    Ivec2 _from,
    Ivec2 _to,
    int _maxRange,
    bool _pierce,
    const std::vector<Enemy>& _enemies,
    const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
    DIRECTION& _outDir)
{
    const int dx = _to.x - _from.x;
    const int dy = _to.y - _from.y;
    if (dx != 0 && dy != 0)
    {
        return false;
    }

    const int dist = std::abs(dx) + std::abs(dy);
    if (dist <= 0 || dist > _maxRange)
    {
        return false;
    }

    _outDir = directionBetween(_from, _to);
    const Ivec2 step = SkillSystem::DirectionOffset(_outDir);

    for (int i = 1; i < dist; ++i)
    {
        const Ivec2 probe = _from + Ivec2(step.x * i, step.y * i);
        if (!SkillSystem::IsWalkableTile(_floor, probe))
        {
            return false;
        }
        if (!_pierce)
        {
            for (const auto& other : _enemies)
            {
                if (other.getState() != DEAD && other.getDataPos() == probe)
                {
                    return false;
                }
            }
        }
    }
    return true;
}
} // namespace

bool SkillSystem::IsWalkableTile(const CELL_TYPE _floor[FLOOR_H][FLOOR_W], Ivec2 _pos)
{
    if (_pos.x < 0 || _pos.x >= FLOOR_W || _pos.y < 0 || _pos.y >= FLOOR_H)
    {
        return false;
    }
    const CELL_TYPE cell = _floor[_pos.y][_pos.x];
    return (cell == FLOOR || cell == AISLE || cell == STEP);
}

Ivec2 SkillSystem::DirectionOffset(DIRECTION _dir)
{
    switch (_dir)
    {
    case LEFT:  return Ivec2(-1, 0);
    case RIGHT: return Ivec2(1, 0);
    case UP:    return Ivec2(0, -1);
    case DOWN:  return Ivec2(0, 1);
    case NO_DIRECTION:
    default:
        return Ivec2(0, 0);
    }
}

std::vector<Ivec2> SkillSystem::ReachedTiles(
    const SkillData& _skill,
    Ivec2 _origin,
    DIRECTION _dir,
    const std::vector<Enemy>& _enemies,
    const CELL_TYPE _floor[FLOOR_H][FLOOR_W])
{
    std::vector<Ivec2> tiles;
    const Ivec2 step = DirectionOffset(_dir);
    switch (_skill.shape)
    {
    case SkillShape::SELF:
    case SkillShape::PARTY_HEAL:
        tiles.push_back(_origin);
        break;
    case SkillShape::FRONT_TILE:
    case SkillShape::LINE:
    case SkillShape::LINE_PIERCE:
    {
        const int range = _skill.shape == SkillShape::FRONT_TILE ? 1 : _skill.range;
        for (int i = 1; i <= range && _dir != NO_DIRECTION; ++i)
        {
            const Ivec2 at = _origin + Ivec2(step.x * i, step.y * i);
            if (!IsWalkableTile(_floor, at))
            {
                break;
            }
            tiles.push_back(at);
            const bool blocked = std::any_of(_enemies.begin(), _enemies.end(), [&](const Enemy& e) { return e.getState() != DEAD && e.getDataPos() == at; });
            if (blocked && _skill.shape != SkillShape::LINE_PIERCE)
            {
                break;
            }
        }
        break;
    }
    case SkillShape::ADJACENT_ALL:
    case SkillShape::TWO_TILE_RADIUS:
    {
        const int radius = _skill.shape == SkillShape::TWO_TILE_RADIUS ? 2 : 1;
        for (int dy = -radius; dy <= radius; ++dy)
        {
            for (int dx = -radius; dx <= radius; ++dx)
            {
                const Ivec2 at = _origin + Ivec2(dx, dy);
                if ((dx != 0 || dy != 0) && IsWalkableTile(_floor, at))
                {
                    tiles.push_back(at);
                }
            }
        }
        break;
    }
    }
    return tiles;
}

bool SkillSystem::ExecutePlayerSkill(
    int _slotIndex,
    Player& _player,
    std::vector<Enemy>& _enemies,
    const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
    EventBus* _eventBus,
    std::vector<Partner>* _partners)
{
    return ExecuteAllySkill(_slotIndex, _player, _player, _partners, _enemies, _floor, _eventBus, false);
}

bool SkillSystem::ExecuteAllySkill(
    int _slotIndex,
    Character& _user,
    Character& _leader,
    std::vector<Partner>* _partners,
    std::vector<Enemy>& _enemies,
    const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
    EventBus* _eventBus,
    bool _suppressMissLog)
{
    if (_slotIndex < 0 || _slotIndex >= SKILL_SLOT_COUNT)
    {
        return false;
    }

    const SKILL_ID skillId = _user.getSkillSlot(_slotIndex);
    if (skillId == SKILL_NONE)
    {
        return false;
    }

    const SkillData& skill = SkillDatabase::Get(skillId);
    if (!_user.canUseSkillSlot(_slotIndex))
    {
        if (_eventBus && !_suppressMissLog)
        {
            const int cd = _user.getSkillCooldown(_slotIndex);
            _eventBus->Publish(LogMessageEvent{
                skill.name + "は まだ使えない！（あと" + std::to_string(cd) + "ターン）"
            });
        }
        return false;
    }

    _user.isMoved = false;
    const bool inspired = AbilitySystem::RollInspiration(_user);
    _user.setSkillCooldown(_slotIndex, inspired ? (skill.cooldown + 1) / 2 : skill.cooldown);

    if (_eventBus)
    {
        const Ivec2 uPos = _user.getDataPos();
        _eventBus->Publish(SkillUsedEvent{
            _user.getName(),
            skill.name,
            _slotIndex,
            skill.id,
            uPos.x,
            uPos.y,
            _user.getDir(),
            skill.range
        });
        _eventBus->Publish(LogMessageEvent{_user.getName() + "の " + skill.name + "！"});
        if (inspired)
        {
            _eventBus->Publish(AbilityTriggeredEvent{
                _user.getName(), ABILITY_INSPIRATION, AbilitySystem::GetAbilityName(ABILITY_INSPIRATION)
            });
        }
    }

    if (skill.shape == SkillShape::SELF)
    {
        if (skill.effect == SkillEffect::HEAL_SELF)
        {
            const int healAmount = std::max(1, _user.getMaxHP() * skill.effectValue / 100);
            const int prevHp = _user.getNowHP();
            CombatSystem::ProcessHeal(_user, healAmount, _eventBus);
            const int actual = _user.getNowHP() - prevHp;
            if (_eventBus)
            {
                if (actual > 0)
                {
                    _eventBus->Publish(LogMessageEvent{
                        _user.getName() + "の HPが " + std::to_string(actual) + "回復した！"
                    });
                }
                else
                {
                    _eventBus->Publish(LogMessageEvent{"HPは もう いっぱいだ！"});
                }
            }
            return true;
        }
        if (skill.effect == SkillEffect::SPEED_UP)
        {
            _user.applySpeedBoost(skill.effectValue);
            if (_eventBus)
            {
                _eventBus->Publish(LogMessageEvent{
                    _user.getName() + "は 追い風に のって 速くなった！"
                });
            }
            return true;
        }
        return true;
    }

    if (skill.shape == SkillShape::PARTY_HEAL && skill.effect == SkillEffect::HEAL_PARTY)
    {
        healAndCureAlly(_leader, skill.effectValue, _eventBus);
        if (_partners != nullptr)
        {
            for (auto& partner : *_partners)
            {
                healAndCureAlly(partner, skill.effectValue, _eventBus);
            }
        }
        return true;
    }

    bool hitAny = false;
    const Ivec2 origin = _user.getDataPos();
    const Ivec2 facingOffset = DirectionOffset(_user.getDir());

    if (skill.shape == SkillShape::FRONT_TILE)
    {
        Enemy* target = findAliveEnemyAt(origin + facingOffset, _enemies);
        if (target != nullptr)
        {
            hitAny = true;
            executeOffensiveHit(skill, facingOffset, _user, *target, _leader, _partners, _enemies, _floor, _eventBus);
        }
    }
    else if (skill.shape == SkillShape::LINE || skill.shape == SkillShape::LINE_PIERCE)
    {
        const bool pierce = (skill.shape == SkillShape::LINE_PIERCE);
        if (facingOffset.x != 0 || facingOffset.y != 0)
        {
            std::vector<Enemy*> hitTargets;
            for (int step = 1; step <= skill.range; ++step)
            {
                const Ivec2 probe = origin + Ivec2(facingOffset.x * step, facingOffset.y * step);
                if (!IsWalkableTile(_floor, probe))
                {
                    break;
                }
                Enemy* target = findAliveEnemyAt(probe, _enemies);
                if (target != nullptr)
                {
                    hitTargets.push_back(target);
                    if (!pierce)
                    {
                        break;
                    }
                }
            }
            // ノックバックで後続の敵と重ならないよう奥から順に処理
            for (auto it = hitTargets.rbegin(); it != hitTargets.rend(); ++it)
            {
                hitAny = true;
                executeOffensiveHit(skill, facingOffset, _user, **it, _leader, _partners, _enemies, _floor, _eventBus);
            }
        }
    }
    else if (skill.shape == SkillShape::ADJACENT_ALL || skill.shape == SkillShape::TWO_TILE_RADIUS)
    {
        const int radius = (skill.shape == SkillShape::TWO_TILE_RADIUS) ? 2 : 1;
        for (int dy = -radius; dy <= radius; ++dy)
        {
            for (int dx = -radius; dx <= radius; ++dx)
            {
                if (dx == 0 && dy == 0)
                {
                    continue;
                }
                Enemy* target = findAliveEnemyAt(origin + Ivec2(dx, dy), _enemies);
                if (target != nullptr)
                {
                    hitAny = true;
                    const Ivec2 pushStep(
                        (dx > 0) ? 1 : (dx < 0 ? -1 : 0),
                        (dy > 0) ? 1 : (dy < 0 ? -1 : 0)
                    );
                    executeOffensiveHit(skill, pushStep, _user, *target, _leader, _partners, _enemies, _floor, _eventBus);
                }
            }
        }
    }

    if (!hitAny && _eventBus && !_suppressMissLog)
    {
        _eventBus->Publish(LogMessageEvent{"しかし だれにも あたらなかった！"});
    }
    return true;
}

bool SkillSystem::TryExecuteEnemySkill(
    Enemy& _enemy,
    Player& _player,
    const std::vector<Enemy>& _allEnemies,
    const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
    EventBus* _eventBus)
{
    return TryExecuteEnemySkill(_enemy, static_cast<Character&>(_player), _allEnemies, _floor, _eventBus);
}

bool SkillSystem::TryExecuteEnemySkill(
    Enemy& _enemy,
    Character& _target,
    const std::vector<Enemy>& _allEnemies,
    const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
    EventBus* _eventBus)
{
    if (_enemy.getState() == DEAD || _target.getState() == DEAD || !_enemy.onTileCenter())
    {
        return false;
    }

    std::vector<int> usableSlots;
    std::vector<DIRECTION> slotDirs;

    const Ivec2 enemyPos = _enemy.getDataPos();
    const Ivec2 targetPos = _target.getDataPos();

    for (int slot = 0; slot < SKILL_SLOT_COUNT; ++slot)
    {
        const SKILL_ID skillId = _enemy.getSkillSlot(slot);
        if (skillId == SKILL_NONE || !_enemy.canUseSkillSlot(slot))
        {
            continue;
        }

        const SkillData& skill = SkillDatabase::Get(skillId);
        bool inRange = false;
        DIRECTION attackDir = directionBetween(enemyPos, targetPos);

        if (skill.shape == SkillShape::SELF || skill.shape == SkillShape::PARTY_HEAL)
        {
            if (skill.effect == SkillEffect::HEAL_SELF || skill.effect == SkillEffect::HEAL_PARTY)
            {
                inRange = (_enemy.getNowHP() * 2 < _enemy.getMaxHP());
            }
            else if (skill.effect == SkillEffect::SPEED_UP)
            {
                inRange = (!_enemy.isSpeedBoosted() && enemyPos.manhattan(targetPos) <= 4);
            }
        }
        else if (skill.shape == SkillShape::FRONT_TILE)
        {
            inRange = (enemyPos.manhattan(targetPos) == 1);
        }
        else if (skill.shape == SkillShape::ADJACENT_ALL || skill.shape == SkillShape::TWO_TILE_RADIUS)
        {
            const int radius = (skill.shape == SkillShape::TWO_TILE_RADIUS) ? 2 : 1;
            const int dx = std::abs(targetPos.x - enemyPos.x);
            const int dy = std::abs(targetPos.y - enemyPos.y);
            inRange = (dx <= radius && dy <= radius && (dx + dy) > 0);
        }
        else if (skill.shape == SkillShape::LINE || skill.shape == SkillShape::LINE_PIERCE)
        {
            const bool pierce = (skill.shape == SkillShape::LINE_PIERCE);
            inRange = hasLineOfSight(enemyPos, targetPos, skill.range, pierce, _allEnemies, _floor, attackDir);
        }

        if (inRange)
        {
            usableSlots.push_back(slot);
            slotDirs.push_back(attackDir);
        }
    }

    if (usableSlots.empty())
    {
        return false;
    }

    const int roll = random_num(random_engine) % 100;
    if (roll >= ENEMY_SKILL_USE_CHANCE_PERCENT)
    {
        return false;
    }

    const size_t pick = static_cast<size_t>(random_num(random_engine) % static_cast<int>(usableSlots.size()));
    const int slot = usableSlots[pick];
    const DIRECTION attackDir = slotDirs[pick];
    const SkillData& skill = SkillDatabase::Get(_enemy.getSkillSlot(slot));

    if (attackDir != NO_DIRECTION)
    {
        _enemy.setDir(attackDir);
    }
    _enemy.setSkillCooldown(slot, skill.cooldown);

    if (_eventBus)
    {
        _eventBus->Publish(SkillUsedEvent{
            _enemy.getName(),
            skill.name,
            slot,
            skill.id,
            enemyPos.x,
            enemyPos.y,
            _enemy.getDir(),
            skill.range
        });
        _eventBus->Publish(LogMessageEvent{_enemy.getName() + "の " + skill.name + "！"});
    }

    if (skill.shape == SkillShape::SELF || skill.shape == SkillShape::PARTY_HEAL)
    {
        if (skill.effect == SkillEffect::HEAL_SELF || skill.effect == SkillEffect::HEAL_PARTY)
        {
            const int healAmount = std::max(1, _enemy.getMaxHP() * skill.effectValue / 100);
            const int prevHp = _enemy.getNowHP();
            CombatSystem::ProcessHeal(_enemy, healAmount, _eventBus);
            const int actual = _enemy.getNowHP() - prevHp;
            if (actual > 0 && _eventBus)
            {
                _eventBus->Publish(LogMessageEvent{
                    _enemy.getName() + "の HPが " + std::to_string(actual) + "回復した！"
                });
            }
            return true;
        }
        if (skill.effect == SkillEffect::SPEED_UP)
        {
            _enemy.applySpeedBoost(skill.effectValue);
            if (_eventBus)
            {
                _eventBus->Publish(LogMessageEvent{_enemy.getName() + "は 風をまとって 速くなった！"});
            }
            return true;
        }
        return true;
    }

    const Ivec2 pushStep(
        (targetPos.x > enemyPos.x) ? 1 : (targetPos.x < enemyPos.x ? -1 : 0),
        (targetPos.y > enemyPos.y) ? 1 : (targetPos.y < enemyPos.y ? -1 : 0)
    );
    executeOffensiveHit(skill, pushStep, _enemy, _target, _target, nullptr, _allEnemies, _floor, _eventBus);
    return true;
}
