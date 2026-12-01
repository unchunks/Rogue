#include "EnemyAIController.h"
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

    // P3-3 / P4 / P8: 状態異常（ねむり・しびれ・かなしばり）ならこのターン行動不能
    if (enemy.onTileCenter() && enemy.consumeSleep())
    {
        if (eventBus)
        {
            eventBus->Publish(LogMessageEvent{enemy.getName() + "は ぐっすり ねむっている！"});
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
                msg = enemy.getName() + "は かなしばりで うごけない！";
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

    // 最も近い味方（リーダーまたはパートナー）を発見したか確認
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

    // P3-3: わざ射程内なら確率でわざを使用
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
                eventBus->Publish(LogMessageEvent{enemy.getName() + "は ばいそくで 連続攻撃した！"});
            }
            CombatSystem::ExecuteAttack(enemy, *target, eventBus);
            enemy.tickSpeedBoost();
        }
        else if (target->getState() != DEAD && AbilitySystem::RollSwiftExtraAction(enemy))
        {
            if (eventBus)
            {
                eventBus->Publish(AbilityTriggeredEvent{
                    enemy.getName(),
                    ABILITY_SWIFT,
                    AbilitySystem::GetAbilityName(ABILITY_SWIFT)
                });
                eventBus->Publish(LogMessageEvent{enemy.getName() + "は すばやいで 連続攻撃した！"});
            }
            CombatSystem::ExecuteAttack(enemy, *target, eventBus);
        }
        return;
    }

    // 仕様: 通常敵は追跡せずランダム徘徊。追跡可能（GURI, TATSU）のみA*追跡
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
