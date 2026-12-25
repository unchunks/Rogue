#include "EnemyAIController.h"

#include <algorithm>
#include <cstdlib>

#include "CombatSystem.h"
#include "Gameplay/Skills/AbilitySystem.h"
#include "Gameplay/Skills/SkillSystem.h"

Character* EnemyAIController::SelectNearestTarget(
    const Enemy& enemy,
    Player& player,
    std::vector<Partner>* partners)
{
    Character* best = nullptr;
    int bestDist = 0;
    const Ivec2 enemyPos = enemy.getDataPos();

    if (player.getState() != DEAD)
    {
        best = &player;
        bestDist = enemyPos.manhattan(player.getDataPos());
    }

    if (partners != nullptr)
    {
        for (auto& partner : *partners)
        {
            if (partner.getState() == DEAD)
            {
                continue;
            }
            const int dist = enemyPos.manhattan(partner.getDataPos());
            if (best == nullptr || dist < bestDist)
            {
                best = &partner;
                bestDist = dist;
            }
        }
    }

    return best;
}

void EnemyAIController::UpdateEnemy(
    Enemy& enemy,
    Player& player,
    const std::vector<Enemy>& allEnemies,
    const std::vector<Tile>& tiles,
    CELL_TYPE floor[FLOOR_H][FLOOR_W],
    RandomGoalFunc getRandomGoal,
    EventBus* eventBus,
    std::vector<Partner>* partners)
{
    if (!enemy.isMoved || enemy.getState() == DEAD)
    {
        return;
    }

    // 状態異常（ねむり・しびれ・かなしばり）ならこのターン行動不能
    if (enemy.onTileCenter() && enemy.consumeSleep())
    {
        if (eventBus && !enemy.isDeepAsleep())
        {
            eventBus->Publish(LogMessageEvent{enemy.getName() + "は ねむっている…"});
        }
        enemy.isMoved = false;
        return;
    }

    if (enemy.onTileCenter() && enemy.isStunned())
    {
        const STATUS_AILMENT ailment = enemy.getAilment();
        enemy.consumeStun();
        if (eventBus)
        {
            std::string msg = enemy.getName() + "は しびれて 動けない！";
            if (ailment == STATUS_AILMENT::PETRIFIED)
            {
                msg = enemy.getName() + "は 鈴の音に しばられて 動けない！";
            }
            eventBus->Publish(LogMessageEvent{msg});
        }
        enemy.isMoved = false;
        return;
    }

    switch (enemy.getState())
    {
    case SEARCH:
        HandleSearchState(enemy, player, partners, allEnemies, tiles, floor, getRandomGoal, eventBus);
        break;

    case FOUND:
        HandleFoundState(enemy, player, partners, allEnemies, tiles, floor, getRandomGoal, eventBus);
        break;

    case ESCAPE:
    case DEAD:
    default:
        break;
    }
}

bool EnemyAIController::UpdateBossCharge(Enemy& boss, Player& player, std::vector<Partner>* partners, EventBus* eventBus)
{
    if (!boss.onTileCenter())
    {
        return false;
    }

    const EnemySpec& spec = Enemy::GetSpec(boss.getEnemyType());
    const Ivec2 center = boss.getDataPos();
    const auto isNear = [&center](const Character& _target) {
        const Ivec2 diff = _target.getDataPos() - center;
        return _target.getState() != DEAD && std::max(std::abs(diff.x), std::abs(diff.y)) <= BOSS_CHARGE_RANGE;
    };
    const auto isHit = [&boss](const Character& _target) {
        return _target.getState() != DEAD && boss.chargeHits(_target.getDataPos());
    };

    if (!boss.isCharging())
    {
        boss.tickChargeTimer();
        if (boss.getChargeTimer() < BOSS_CHARGE_INTERVAL || !isNear(player))
        {
            return false;
        }
        boss.setCharging(true);
        boss.isMoved = false;
        if (eventBus)
        {
            eventBus->Publish(BossChargeEvent{boss.getName(), spec.chargeName, center.x, center.y, BOSS_CHARGE_RANGE});
            eventBus->Publish(LogMessageEvent{boss.getName() + "が 力を ためている… 光るマスから 離れろ！"});
        }
        return true;
    }

    // 溜めた次のターンに放つ。光るマスの外へ逃げていれば当たらない
    boss.setCharging(false);
    boss.isMoved = false;
    if (eventBus)
    {
        eventBus->Publish(SkillUsedEvent{
            boss.getName(), spec.chargeName, -1, spec.chargeSkill, center.x, center.y, boss.getDir(), BOSS_CHARGE_RANGE
        });
        eventBus->Publish(LogMessageEvent{boss.getName() + "の " + spec.chargeName + "！"});
    }
    bool hit = false;
    if (isHit(player))
    {
        hit = true;
        CombatSystem::ApplyDamageWithAbilities(boss, player, BOSS_CHARGE_MULTIPLIER, false, eventBus);
    }
    if (partners != nullptr)
    {
        for (auto& partner : *partners)
        {
            if (isHit(partner))
            {
                hit = true;
                CombatSystem::ApplyDamageWithAbilities(boss, partner, BOSS_CHARGE_MULTIPLIER, false, eventBus);
            }
        }
    }
    if (!hit && eventBus)
    {
        eventBus->Publish(LogMessageEvent{"しかし だれにも 当たらなかった！"});
    }
    return true;
}

void EnemyAIController::HandleSearchState(
    Enemy& enemy,
    Player& player,
    std::vector<Partner>* partners,
    const std::vector<Enemy>& allEnemies,
    const std::vector<Tile>& tiles,
    CELL_TYPE floor[FLOOR_H][FLOOR_W],
    RandomGoalFunc getRandomGoal,
    EventBus* eventBus)
{
    Character* target = SelectNearestTarget(enemy, player, partners);

    // 最も近い味方（灯守またはパートナー）を発見したか確認
    if (target != nullptr && enemy.changeState(*target))
    {
        // 追跡可能な敵のみターゲットを目的地にする
        if (enemy.canPursue())
        {
            enemy.setGoal(floor, target->getDataPos());
        }
        HandleFoundState(enemy, player, partners, allEnemies, tiles, floor, getRandomGoal, eventBus);
        return;
    }

    // ルートが切れているか、更新周期が過ぎた場合
    while (enemy.mustUpdateRoute())
    {
        Ivec2 goal = getRandomGoal();
        enemy.setGoal(floor, goal);
    }

    // 巡回移動
    enemy.walk(tiles, player, allEnemies, partners);
}

void EnemyAIController::HandleFoundState(
    Enemy& enemy,
    Player& player,
    std::vector<Partner>* partners,
    const std::vector<Enemy>& allEnemies,
    const std::vector<Tile>& tiles,
    CELL_TYPE floor[FLOOR_H][FLOOR_W],
    RandomGoalFunc getRandomGoal,
    EventBus* eventBus)
{
    Character* target = SelectNearestTarget(enemy, player, partners);
    if (target == nullptr)
    {
        return;
    }

    // 移動前の発見確認（見失ったか）
    if (enemy.changeState(*target))
    {
        // 見失った場合はSEARCHへ戻る
        Ivec2 goal = getRandomGoal();
        enemy.setGoal(floor, goal);
        HandleSearchState(enemy, player, partners, allEnemies, tiles, floor, getRandomGoal, eventBus);
        return;
    }

    if (enemy.isBoss() && UpdateBossCharge(enemy, player, partners, eventBus))
    {
        return;
    }

    // 灯技射程内なら確率で灯技を使用
    if (SkillSystem::TryExecuteEnemySkill(enemy, *target, allEnemies, floor, eventBus))
    {
        return;
    }

    // 最も近い味方と隣接している場合は攻撃
    if (enemy.adjacent(*target) != NO_DIRECTION)
    {
        CombatSystem::ExecuteAttack(enemy, *target, eventBus);
        if (target->getState() != DEAD && enemy.isSpeedBoosted())
        {
            if (eventBus)
            {
                eventBus->Publish(LogMessageEvent{enemy.getName() + "は 風のように 連続攻撃した！"});
            }
            CombatSystem::ExecuteAttack(enemy, *target, eventBus);
            enemy.tickSpeedBoost();
        }
        else if (target->getState() != DEAD && AbilitySystem::RollQuickStepExtraAction(enemy))
        {
            if (eventBus)
            {
                eventBus->Publish(AbilityTriggeredEvent{
                    enemy.getName(),
                    ABILITY_QUICK_STEP,
                    AbilitySystem::GetAbilityName(ABILITY_QUICK_STEP)
                });
                eventBus->Publish(LogMessageEvent{enemy.getName() + "は 駆け足で 連続攻撃した！"});
            }
            CombatSystem::ExecuteAttack(enemy, *target, eventBus);
        }
        return;
    }

    // 追いかける種別とボスだけが A* で追跡し、ほかはランダムに徘徊する
    if (enemy.canPursue())
    {
        // タイル中央にいれば、最も近い味方への追跡ルートを最新化
        if (enemy.onTileCenter())
        {
            enemy.setGoal(floor, target->getDataPos());
        }

        // 追跡移動
        enemy.walk(tiles, player, allEnemies, partners);
    }
    else
    {
        // ルートが切れているか、更新周期が過ぎた場合
        while (enemy.mustUpdateRoute())
        {
            Ivec2 goal = getRandomGoal();
            enemy.setGoal(floor, goal);
        }

        // ランダム徘徊を継続（追跡しない）
        enemy.walk(tiles, player, allEnemies, partners);
    }
}
