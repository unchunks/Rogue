#pragma once

#include <vector>
#include <functional>
#include "GenerateDungeon/Enum.h"
#include "GenerateDungeon/Const.h"
#include "GenerateDungeon/Player.h"
#include "GenerateDungeon/Partner.h"
#include "GenerateDungeon/Enemy.h"
#include "GenerateDungeon/Tile.h"
#include "Core/EventBus.h"

enum class TurnPhase
{
    PLAYER_INPUT,
    PLAYER_ACTING,
    ENEMY_ACTING,
    FLOOR_CLEARED,
    GAME_OVER
};

class TurnSystem
{
public:
    using RespawnFunc = std::function<Enemy(int id)>;
    using RandomGoalFunc = std::function<Ivec2()>;

    TurnSystem();

    TurnPhase GetPhase() const { return mPhase; }
    void StartPlayerTurn();
    void OnPlayerActionStarted();

    void Update(
        Player& player,
        std::vector<Enemy>& enemies,
        const std::vector<Tile>& tileSet,
        CELL_TYPE floor[FLOOR_H][FLOOR_W],
        RandomGoalFunc getRandomGoal,
        RespawnFunc respawnEnemy,
        EventBus* eventBus = nullptr,
        std::vector<Partner>* partners = nullptr
    );

    int GetTurnCount() const { return mTurnCount; }
    void Reset();

private:
    TurnPhase mPhase = TurnPhase::PLAYER_INPUT;
    int mTurnCount = 0;
    bool mSwiftBonusUsed = false;
};
