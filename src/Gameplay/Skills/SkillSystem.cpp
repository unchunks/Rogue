#include "Gameplay/Skills/SkillSystem.h"

#include <algorithm>
#include <cstdlib>
#include <random>

#include "Core/GameEvents.h"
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
    Character& _target,
    const Character& _leader,
    const std::vector<Partner>* _partners,
    const std::vector<Enemy>& _enemies,
    const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
    EventBus* _eventBus)
{
    if (_target.getState() == DEAD)
    {
        return;
    }

    if (_skill.effect == SkillEffect::STUN && _skill.effectValue > 0)
    {
        _target.applyStun(_skill.effectValue);
        if (_eventBus)
        {
            _eventBus->Publish(LogMessageEvent{_target.getName() + "は しびれて 動けなくなった！"});
        }
    }
    else if (_skill.effect == SkillEffect::KNOCKBACK)
    {
        tryKnockback(_target, _stepOffset, _leader, _partners, _enemies, _floor, _eventBus);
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
        for (const auto& other : _enemies)
        {
            if (other.getState() != DEAD && other.getDataPos() == probe)
            {
                return false;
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
    case LEFT:
        return Ivec2(-1, 0);
    case RIGHT:
        return Ivec2(1, 0);
    case UP:
        return Ivec2(0, -1);
    case DOWN:
        return Ivec2(0, 1);
    case NO_DIRECTION:
    default:
        return Ivec2(0, 0);
    }
}

bool SkillSystem::ExecutePlayerSkill(
    int _slotIndex,
    Player& _player,
    std::vector<Enemy>& _enemies,
    const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
    EventBus* _eventBus,
    const std::vector<Partner>* _partners)
{
    return ExecuteAllySkill(_slotIndex, _player, _player, _partners, _enemies, _floor, _eventBus, false);
}

bool SkillSystem::ExecuteAllySkill(
    int _slotIndex,
    Character& _user,
    const Character& _leader,
    const std::vector<Partner>* _partners,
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
    _user.setSkillCooldown(_slotIndex, skill.cooldown);

    if (_eventBus)
    {
        _eventBus->Publish(SkillUsedEvent{_user.getName(), skill.name, _slotIndex});
        _eventBus->Publish(LogMessageEvent{_user.getName() + "の " + skill.name + "！"});
    }

    if (skill.shape == SkillShape::SELF && skill.effect == SkillEffect::HEAL_SELF)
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
                _eventBus->Publish(LogMessageEvent{"HPは すでにまんたんだ！"});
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
            CombatSystem::ApplyDamageWithAbilities(_user, *target, skill.powerMultiplier, true, _eventBus);
            applySkillEffectOnHit(skill, facingOffset, *target, _leader, _partners, _enemies, _floor, _eventBus);
        }
    }
    else if (skill.shape == SkillShape::LINE)
    {
        if (facingOffset.x != 0 || facingOffset.y != 0)
        {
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
                    hitAny = true;
                    CombatSystem::ApplyDamageWithAbilities(_user, *target, skill.powerMultiplier, true, _eventBus);
                    applySkillEffectOnHit(skill, facingOffset, *target, _leader, _partners, _enemies, _floor, _eventBus);
                    break;
                }
            }
        }
    }
    else if (skill.shape == SkillShape::ADJACENT_ALL)
    {
        for (int dy = -1; dy <= 1; ++dy)
        {
            for (int dx = -1; dx <= 1; ++dx)
            {
                if (dx == 0 && dy == 0)
                {
                    continue;
                }
                Enemy* target = findAliveEnemyAt(origin + Ivec2(dx, dy), _enemies);
                if (target != nullptr)
                {
                    hitAny = true;
                    CombatSystem::ApplyDamageWithAbilities(_user, *target, skill.powerMultiplier, true, _eventBus);
                    applySkillEffectOnHit(skill, Ivec2(dx, dy), *target, _leader, _partners, _enemies, _floor, _eventBus);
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

    for (int slot = 0; slot < SKILL_SLOT_COUNT; ++slot)
    {
        const SKILL_ID skillId = _enemy.getSkillSlot(slot);
        if (skillId == SKILL_NONE || !_enemy.canUseSkillSlot(slot))
        {
            continue;
        }

        const SkillData& skill = SkillDatabase::Get(skillId);
        const Ivec2 enemyPos = _enemy.getDataPos();
        const Ivec2 targetPos = _target.getDataPos();
        bool inRange = false;
        DIRECTION attackDir = directionBetween(enemyPos, targetPos);

        if (skill.shape == SkillShape::SELF && skill.effect == SkillEffect::HEAL_SELF)
        {
            inRange = (_enemy.getNowHP() * 2 < _enemy.getMaxHP());
        }
        else if (skill.shape == SkillShape::FRONT_TILE)
        {
            inRange = (enemyPos.manhattan(targetPos) == 1);
        }
        else if (skill.shape == SkillShape::ADJACENT_ALL)
        {
            const int dx = std::abs(targetPos.x - enemyPos.x);
            const int dy = std::abs(targetPos.y - enemyPos.y);
            inRange = (dx <= 1 && dy <= 1 && (dx + dy) > 0);
        }
        else if (skill.shape == SkillShape::LINE)
        {
            inRange = hasLineOfSight(enemyPos, targetPos, skill.range, _allEnemies, _floor, attackDir);
        }

        if (!inRange)
        {
            continue;
        }

        const int roll = random_num(random_engine) % 100;
        if (roll >= ENEMY_SKILL_USE_CHANCE_PERCENT)
        {
            return false;
        }

        if (attackDir != NO_DIRECTION)
        {
            _enemy.setDir(attackDir);
        }
        _enemy.setSkillCooldown(slot, skill.cooldown);

        if (_eventBus)
        {
            _eventBus->Publish(SkillUsedEvent{_enemy.getName(), skill.name, slot});
            _eventBus->Publish(LogMessageEvent{_enemy.getName() + "の " + skill.name + "！"});
        }

        if (skill.shape == SkillShape::SELF && skill.effect == SkillEffect::HEAL_SELF)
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

        CombatSystem::ApplyDamageWithAbilities(_enemy, _target, skill.powerMultiplier, true, _eventBus);
        const Ivec2 pushStep(
            (targetPos.x > enemyPos.x) ? 1 : (targetPos.x < enemyPos.x ? -1 : 0),
            (targetPos.y > enemyPos.y) ? 1 : (targetPos.y < enemyPos.y ? -1 : 0)
        );
        applySkillEffectOnHit(skill, pushStep, _target, _target, nullptr, _allEnemies, _floor, _eventBus);
        return true;
    }

    return false;
}
