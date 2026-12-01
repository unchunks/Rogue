#include "EnemyAIController.h"
#include "CombatSystem.h"
#include "Gameplay/Skills/AbilitySystem.h"
#include "Gameplay/Skills/SkillSystem.h"

void EnemyAIController::UpdateEnemy(
    Enemy& enemy,
    Player& player,
    const std::vector<Enemy>& allEnemies,
    const std::vector<Tile>& tiles,
    CELL_TYPE floor[FLOOR_H][FLOOR_W],
    RandomGoalFunc getRandomGoal,
    EventBus* eventBus)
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
        HandleSearchState(enemy, player, allEnemies, tiles, floor, getRandomGoal, eventBus);
        break;

    case FOUND:
        HandleFoundState(enemy, player, allEnemies, tiles, floor, getRandomGoal, eventBus);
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
    const std::vector<Enemy>& allEnemies,
    const std::vector<Tile>& tiles,
    CELL_TYPE floor[FLOOR_H][FLOOR_W],
    RandomGoalFunc getRandomGoal,
    EventBus* eventBus)
{
    // プレイヤーを発見したか確認
    if (enemy.changeState(player))
    {
        // 追跡可能な敵のみプレイヤーを目的地にする
        if (enemy.canPursue())
        {
            enemy.setGoal(floor, player.getDataPos());
        }
        HandleFoundState(enemy, player, allEnemies, tiles, floor, getRandomGoal, eventBus);
        return;
    }

    // ルートが切れているか、更新周期が過ぎた場合
    while (enemy.mustUpdateRoute())
    {
        Ivec2 goal = getRandomGoal();
        enemy.setGoal(floor, goal);
    }

    // 巡回移動
    enemy.walk(tiles, player, allEnemies);
}

void EnemyAIController::HandleFoundState(
    Enemy& enemy,
    Player& player,
    const std::vector<Enemy>& allEnemies,
    const std::vector<Tile>& tiles,
    CELL_TYPE floor[FLOOR_H][FLOOR_W],
    RandomGoalFunc getRandomGoal,
    EventBus* eventBus)
{
    // 移動前の発見確認（見失ったか）
    if (enemy.changeState(player))
    {
        // 見失った場合はSEARCHへ戻る
        Ivec2 goal = getRandomGoal();
        enemy.setGoal(floor, goal);
        HandleSearchState(enemy, player, allEnemies, tiles, floor, getRandomGoal, eventBus);
        return;
    }

    // P3-3: わざ射程内なら確率でわざを使用
    if (SkillSystem::TryExecuteEnemySkill(enemy, player, allEnemies, floor, eventBus))
    {
        return;
    }

    // プレイヤーと隣接している場合は攻撃
    if (enemy.adjacent(player) != NO_DIRECTION)
    {
        CombatSystem::ExecuteAttack(enemy, player, eventBus);
        if (player.getState() != DEAD && AbilitySystem::RollSwiftExtraAction(enemy))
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
            CombatSystem::ExecuteAttack(enemy, player, eventBus);
        }
        return;
    }

    // 仕様: 通常敵は追跡せずランダム徘徊。追跡可能（GURI, TATSU）のみA*追跡
    if (enemy.canPursue())
    {
        // タイル中央にいれば、プレイヤーへの追跡ルートを最新化
        if (enemy.onTileCenter())
        {
            enemy.setGoal(floor, player.getDataPos());
        }

        // 追跡移動
        enemy.walk(tiles, player, allEnemies);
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
        enemy.walk(tiles, player, allEnemies);
    }
}
