#include "Gameplay/Party/PartnerAIController.h"

#include <algorithm>
#include <cstdlib>
#include <random>

#include "Core/GameEvents.h"
#include "Gameplay/Pathfinding/AStarFinder.h"
#include "Gameplay/Skills/AbilitySystem.h"
#include "Gameplay/Skills/Skill.h"
#include "Gameplay/Skills/SkillSystem.h"
#include "Gameplay/Systems/CombatSystem.h"

extern std::mt19937 random_engine;
extern std::uniform_int_distribution<int> random_num;

namespace
{
DIRECTION directionTo(Ivec2 _from, Ivec2 _to)
{
    const int dx = _to.x - _from.x;
    const int dy = _to.y - _from.y;
    if (std::abs(dx) >= std::abs(dy))
    {
        if (dx < 0)
        {
            return LEFT;
        }
        if (dx > 0)
        {
            return RIGHT;
        }
    }
    if (dy < 0)
    {
        return UP;
    }
    if (dy > 0)
    {
        return DOWN;
    }
    return NO_DIRECTION;
}

bool isTileOccupied(
    Ivec2 _pos,
    const Partner& _self,
    const Player& _leader,
    const std::vector<Partner>& _allPartners,
    const std::vector<Enemy>& _enemies)
{
    if (_leader.getState() != DEAD && _leader.getDataPos() == _pos)
    {
        return true;
    }
    for (const auto& p : _allPartners)
    {
        if (&p == &_self)
        {
            continue;
        }
        if (p.getState() != DEAD && p.getDataPos() == _pos)
        {
            return true;
        }
    }
    for (const auto& e : _enemies)
    {
        if (e.getState() != DEAD && e.getDataPos() == _pos)
        {
            return true;
        }
    }
    return false;
}

/// @brief 主が溜めている大技の届くマスか
bool isInChargeArea(Ivec2 _pos, const std::vector<Enemy>& _enemies)
{
    return std::any_of(_enemies.begin(), _enemies.end(), [_pos](const Enemy& _enemy) {
        return _enemy.getState() != DEAD && _enemy.isCharging() && _enemy.chargeHits(_pos);
    });
}

bool hasLineTarget(
    Ivec2 _origin,
    int _range,
    const std::vector<Enemy>& _enemies,
    const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
    DIRECTION& _outDir)
{
    const DIRECTION dirs[4] = {UP, DOWN, LEFT, RIGHT};
    for (DIRECTION d : dirs)
    {
        const Ivec2 step = SkillSystem::DirectionOffset(d);
        for (int i = 1; i <= _range; ++i)
        {
            const Ivec2 probe = _origin + Ivec2(step.x * i, step.y * i);
            if (!SkillSystem::IsWalkableTile(_floor, probe))
            {
                break;
            }
            for (const auto& enemy : _enemies)
            {
                if (enemy.getState() != DEAD && enemy.getDataPos() == probe)
                {
                    _outDir = d;
                    return true;
                }
            }
        }
    }
    return false;
}

Enemy* findAliveEnemyAt(Ivec2 _pos, std::vector<Enemy>& _enemies)
{
    for (auto& e : _enemies)
    {
        if (e.getState() != DEAD && e.getDataPos() == _pos)
        {
            return &e;
        }
    }
    return nullptr;
}
} // namespace

bool PartnerAIController::IsPartyDefeated(const Player& _leader)
{
    return (_leader.getState() == DEAD);
}

PartnerDecision PartnerAIController::DecideAction(
    const Partner& _partner,
    const Player& _leader,
    const std::vector<Partner>& _allPartners,
    const std::vector<Enemy>& _enemies,
    const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
    int _forcedSkillRoll)
{
    PartnerDecision decision;

    if (_partner.getState() == DEAD)
    {
        decision.action = PartnerAction::NONE;
        return decision;
    }

    if (_partner.wasSwappedThisTurn())
    {
        decision.action = PartnerAction::WAIT;
        return decision;
    }

    const Ivec2 pos = _partner.getDataPos();

    // 0. 主の大技が届くマスにいて、となりに安全なマスがあれば、そこへ逃げる
    if (isInChargeArea(pos, _enemies))
    {
        const Ivec2 offsets[4] = {Ivec2(0, -1), Ivec2(0, 1), Ivec2(-1, 0), Ivec2(1, 0)};
        for (const Ivec2& off : offsets)
        {
            const Ivec2 candidate = pos + off;
            if (SkillSystem::IsWalkableTile(_floor, candidate) && !isInChargeArea(candidate, _enemies)
                && !isTileOccupied(candidate, _partner, _leader, _allPartners, _enemies))
            {
                decision.action = PartnerAction::MOVE;
                decision.targetTile = candidate;
                decision.dir = directionTo(pos, candidate);
                return decision;
            }
        }
    }

    // 1. 回復・補助灯技（HP50%未満、または状態異常の味方がいる場合）
    for (int slot = 0; slot < 2; ++slot)
    {
        const SKILL_ID skillId = _partner.getSkillSlot(slot);
        if (skillId == SKILL_NONE || !_partner.canUseSkillSlot(slot))
        {
            continue;
        }
        const SkillData& skill = SkillDatabase::Get(skillId);
        if (skill.shape == SkillShape::SELF && skill.effect == SkillEffect::HEAL_SELF)
        {
            if (_partner.getNowHP() * 2 < _partner.getMaxHP())
            {
                decision.action = PartnerAction::SKILL;
                decision.skillSlot = slot;
                decision.dir = _partner.getDir();
                return decision;
            }
        }
        else if (skill.shape == SkillShape::PARTY_HEAL && skill.effect == SkillEffect::HEAL_PARTY)
        {
            const bool leaderNeedsHelp =
                (_leader.getState() != DEAD) &&
                (_leader.getNowHP() * 2 < _leader.getMaxHP() || _leader.isPoisoned() || _leader.isSleeping() || _leader.isStunned());
            const bool selfNeedsHelp =
                (_partner.getNowHP() * 2 < _partner.getMaxHP() || _partner.isPoisoned());
            if (leaderNeedsHelp || selfNeedsHelp)
            {
                decision.action = PartnerAction::SKILL;
                decision.skillSlot = slot;
                decision.dir = _partner.getDir();
                return decision;
            }
        }
    }

    // 2. 射程内に敵がいる場合、確率で灯技を使用
    for (int slot = 0; slot < 2; ++slot)
    {
        const SKILL_ID skillId = _partner.getSkillSlot(slot);
        if (skillId == SKILL_NONE || !_partner.canUseSkillSlot(slot))
        {
            continue;
        }
        const SkillData& skill = SkillDatabase::Get(skillId);
        if (skill.shape == SkillShape::PARTY_HEAL)
        {
            continue;
        }

        bool inRange = false;
        DIRECTION skillDir = _partner.getDir();

        if (skill.shape == SkillShape::SELF)
        {
            if (skill.effect == SkillEffect::SPEED_UP && !_partner.isSpeedBoosted())
            {
                for (const auto& enemy : _enemies)
                {
                    if (enemy.getState() != DEAD && pos.manhattan(enemy.getDataPos()) <= 3)
                    {
                        inRange = true;
                        break;
                    }
                }
            }
        }
        else if (skill.shape == SkillShape::FRONT_TILE)
        {
            for (const auto& enemy : _enemies)
            {
                if (enemy.getState() != DEAD && pos.manhattan(enemy.getDataPos()) == 1)
                {
                    inRange = true;
                    skillDir = directionTo(pos, enemy.getDataPos());
                    break;
                }
            }
        }
        else if (skill.shape == SkillShape::ADJACENT_ALL || skill.shape == SkillShape::TWO_TILE_RADIUS)
        {
            const int radius = (skill.shape == SkillShape::TWO_TILE_RADIUS) ? 2 : 1;
            for (const auto& enemy : _enemies)
            {
                if (enemy.getState() == DEAD)
                {
                    continue;
                }
                const int dx = std::abs(enemy.getDataPos().x - pos.x);
                const int dy = std::abs(enemy.getDataPos().y - pos.y);
                if (dx <= radius && dy <= radius && (dx + dy) > 0)
                {
                    inRange = true;
                    skillDir = directionTo(pos, enemy.getDataPos());
                    break;
                }
            }
        }
        else if (skill.shape == SkillShape::LINE || skill.shape == SkillShape::LINE_PIERCE)
        {
            inRange = hasLineTarget(pos, skill.range, _enemies, _floor, skillDir);
        }

        if (inRange)
        {
            const int roll = (_forcedSkillRoll >= 0)
                ? _forcedSkillRoll
                : (random_num(random_engine) % 100);
            if (roll < PARTNER_SKILL_USE_CHANCE_PERCENT)
            {
                decision.action = PartnerAction::SKILL;
                decision.skillSlot = slot;
                decision.dir = skillDir;
                return decision;
            }
            break;
        }
    }

    // 3. 隣接する敵がいれば通常攻撃
    const Enemy* bestAdjacent = nullptr;
    for (const auto& enemy : _enemies)
    {
        if (enemy.getState() == DEAD)
        {
            continue;
        }
        if (pos.manhattan(enemy.getDataPos()) == 1)
        {
            if (bestAdjacent == nullptr || enemy.getNowHP() < bestAdjacent->getNowHP())
            {
                bestAdjacent = &enemy;
            }
        }
    }
    if (bestAdjacent != nullptr)
    {
        decision.action = PartnerAction::ATTACK;
        decision.targetTile = bestAdjacent->getDataPos();
        decision.dir = directionTo(pos, bestAdjacent->getDataPos());
        return decision;
    }

    // 4. 灯守を A* で追従（1〜2マス以内を維持）
    if (_leader.getState() != DEAD)
    {
        const Ivec2 leaderPos = _leader.getDataPos();
        const int dist = pos.manhattan(leaderPos);
        if (dist <= 1)
        {
            decision.action = PartnerAction::WAIT;
            decision.dir = directionTo(pos, leaderPos);
            return decision;
        }

        AStarFinder finder;
        const std::deque<Ivec2> path = finder.FindPath(_floor, pos, leaderPos);
        if (path.size() >= 2)
        {
            const Ivec2 nextStep = path[1];
            if (SkillSystem::IsWalkableTile(_floor, nextStep) && !isInChargeArea(nextStep, _enemies) &&
                !isTileOccupied(nextStep, _partner, _leader, _allPartners, _enemies))
            {
                decision.action = PartnerAction::MOVE;
                decision.targetTile = nextStep;
                decision.dir = directionTo(pos, nextStep);
                return decision;
            }
        }

        // A* の次マスが他メンバー等で塞がれている場合、2マスより遠ければ空き隣接マスで距離を詰める
        if (dist > PARTNER_FOLLOW_MAX_DIST)
        {
            const Ivec2 offsets[4] = {Ivec2(0, -1), Ivec2(0, 1), Ivec2(-1, 0), Ivec2(1, 0)};
            int bestDist = dist;
            Ivec2 bestStep = pos;
            bool foundStep = false;
            for (const Ivec2& off : offsets)
            {
                const Ivec2 candidate = pos + off;
                if (!SkillSystem::IsWalkableTile(_floor, candidate))
                {
                    continue;
                }
                if (isTileOccupied(candidate, _partner, _leader, _allPartners, _enemies))
                {
                    continue;
                }
                const int candDist = candidate.manhattan(leaderPos);
                if (candDist < bestDist)
                {
                    bestDist = candDist;
                    bestStep = candidate;
                    foundStep = true;
                }
            }
            if (foundStep)
            {
                decision.action = PartnerAction::MOVE;
                decision.targetTile = bestStep;
                decision.dir = directionTo(pos, bestStep);
                return decision;
            }
        }
    }

    decision.action = PartnerAction::WAIT;
    return decision;
}

void PartnerAIController::UpdatePartner(
    Partner& _partner,
    Player& _leader,
    std::vector<Partner>& _allPartners,
    std::vector<Enemy>& _enemies,
    const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
    EventBus* _eventBus)
{
    if (_partner.getState() == DEAD)
    {
        return;
    }

    if (_partner.wasSwappedThisTurn())
    {
        _partner.setSwappedThisTurn(false);
        _partner.isMoved = false;
        _partner.tickSpecialCooldown();
        return;
    }

    if (_partner.consumeSleep())
    {
        if (_eventBus)
        {
            _eventBus->Publish(LogMessageEvent{_partner.getName() + "は ねむっていて 動けない！"});
        }
        _partner.isMoved = false;
        _partner.tickSpecialCooldown();
        return;
    }

    if (_partner.consumeStun())
    {
        if (_eventBus)
        {
            _eventBus->Publish(LogMessageEvent{_partner.getName() + "は しびれて 動けない！"});
        }
        _partner.isMoved = false;
        _partner.tickSpecialCooldown();
        return;
    }

    const PartnerDecision decision = DecideAction(_partner, _leader, _allPartners, _enemies, _floor, -1);

    switch (decision.action)
    {
    case PartnerAction::SKILL:
        if (decision.dir != NO_DIRECTION)
        {
            _partner.setDir(decision.dir);
        }
        SkillSystem::ExecuteAllySkill(
            decision.skillSlot,
            _partner,
            _leader,
            &_allPartners,
            _enemies,
            _floor,
            _eventBus,
            true);
        break;

    case PartnerAction::ATTACK:
        if (decision.dir != NO_DIRECTION)
        {
            _partner.setDir(decision.dir);
        }
        if (Enemy* target = findAliveEnemyAt(decision.targetTile, _enemies))
        {
            CombatSystem::ExecuteAttack(_partner, *target, _eventBus);
            if (target->getState() != DEAD && _partner.isSpeedBoosted())
            {
                if (_eventBus)
                {
                    _eventBus->Publish(LogMessageEvent{_partner.getName() + "は 風のように 連続攻撃した！"});
                }
                CombatSystem::ExecuteAttack(_partner, *target, _eventBus);
            }
            else if (target->getState() != DEAD && AbilitySystem::RollQuickStepExtraAction(_partner))
            {
                if (_eventBus)
                {
                    _eventBus->Publish(AbilityTriggeredEvent{
                        _partner.getName(),
                        ABILITY_QUICK_STEP,
                        AbilitySystem::GetAbilityName(ABILITY_QUICK_STEP)
                    });
                    _eventBus->Publish(LogMessageEvent{_partner.getName() + "は 駆け足で 連続攻撃した！"});
                }
                CombatSystem::ExecuteAttack(_partner, *target, _eventBus);
            }
        }
        break;

    case PartnerAction::MOVE:
        if (decision.dir != NO_DIRECTION)
        {
            _partner.setDir(decision.dir);
        }
        // パートナーはワナを発動させず直接タイル移動する
        _partner.setDataPos(decision.targetTile);
        break;

    case PartnerAction::WAIT:
        if (decision.dir != NO_DIRECTION)
        {
            _partner.setDir(decision.dir);
        }
        break;

    case PartnerAction::NONE:
    default:
        break;
    }

    _partner.isMoved = false;
    _partner.tickSpecialCooldown();
    if (_partner.isSpeedBoosted() && decision.action != PartnerAction::SKILL)
    {
        _partner.tickSpeedBoost();
    }
}
