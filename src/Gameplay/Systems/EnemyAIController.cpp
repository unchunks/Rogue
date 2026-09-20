#include "EnemyAIController.h"
#include "CombatSystem.h"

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
        // 発見した場合は目標をプレイヤーにしてFOUNDの処理へ
        enemy.setGoal(floor, player.getDataPos());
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

    // プレイヤーと隣接している場合は攻撃
    if (enemy.adjacent(player) != NO_DIRECTION)
    {
        CombatSystem::ExecuteAttack(enemy, player, eventBus);
        return;
    }

    // タイル中央にいれば、プレイヤーへの追跡ルートを最新化
    if (enemy.onTileCenter())
    {
        enemy.setGoal(floor, player.getDataPos());
    }

    // 追跡移動
    enemy.walk(tiles, player, allEnemies);
}
