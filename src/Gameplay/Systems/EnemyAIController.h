#pragma once

#include <vector>
#include <functional>
#include "Ivec2.h"
#include "GenerateDungeon/Enum.h"
#include "GenerateDungeon/Const.h"
#include "GenerateDungeon/Tile.h"
#include "GenerateDungeon/Player.h"
#include "GenerateDungeon/Partner.h"
#include "GenerateDungeon/Enemy.h"
#include "Core/EventBus.h"

class EnemyAIController
{
public:
    using RandomGoalFunc = std::function<Ivec2()>;

    /// @brief 生存している全味方（灯守＋パートナー）から最も近いターゲットを返す
    static Character* SelectNearestTarget(
        const Enemy& enemy,
        Player& player,
        std::vector<Partner>* partners
    );

    static void UpdateEnemy(
        Enemy& enemy,
        Player& player,
        const std::vector<Enemy>& allEnemies,
        const std::vector<Tile>& tiles,
        CELL_TYPE floor[FLOOR_H][FLOOR_W],
        RandomGoalFunc getRandomGoal,
        EventBus* eventBus = nullptr,
        std::vector<Partner>* partners = nullptr
    );

    /// @brief ボスの大技（1ターン溜めて周囲を攻撃）を進める
    /// @return この敵の行動が終わった場合は true
    static bool UpdateBossCharge(Enemy& boss, Player& player, std::vector<Partner>* partners, EventBus* eventBus);

private:
    static void HandleSearchState(
        Enemy& enemy,
        Player& player,
        std::vector<Partner>* partners,
        const std::vector<Enemy>& allEnemies,
        const std::vector<Tile>& tiles,
        CELL_TYPE floor[FLOOR_H][FLOOR_W],
        RandomGoalFunc getRandomGoal,
        EventBus* eventBus
    );

    static void HandleFoundState(
        Enemy& enemy,
        Player& player,
        std::vector<Partner>* partners,
        const std::vector<Enemy>& allEnemies,
        const std::vector<Tile>& tiles,
        CELL_TYPE floor[FLOOR_H][FLOOR_W],
        RandomGoalFunc getRandomGoal,
        EventBus* eventBus
    );
};
