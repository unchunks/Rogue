#pragma once

#include <vector>
#include "Ivec2.h"
#include "GenerateDungeon/Enum.h"
#include "GenerateDungeon/Const.h"
#include "GenerateDungeon/Tile.h"
#include "GenerateDungeon/Player.h"
#include "GenerateDungeon/Partner.h"
#include "GenerateDungeon/Enemy.h"
#include "Core/EventBus.h"

struct DungeonContext
{
    Player& player;
    std::vector<Enemy>& enemies;
    const std::vector<Tile>& tileSet;
    const CELL_TYPE (*floor)[FLOOR_W];
    EventBus* eventBus = nullptr;
    int& turnCounter;
    std::vector<Partner>* partners = nullptr;

    Enemy* FindEnemyAt(Ivec2 dataPos)
    {
        for (auto& enemy : enemies)
        {
            if (enemy.getDataPos() == dataPos && enemy.getState() != DEAD)
            {
                return &enemy;
            }
        }
        return nullptr;
    }

    Partner* FindPartnerAt(Ivec2 dataPos)
    {
        if (partners == nullptr)
        {
            return nullptr;
        }
        for (auto& partner : *partners)
        {
            if (partner.getDataPos() == dataPos && partner.getState() != DEAD)
            {
                return &partner;
            }
        }
        return nullptr;
    }
};

class ICommand
{
public:
    virtual ~ICommand() = default;

    /// @brief コマンドを実行する
    /// @return ターンを消費した場合は true
    virtual bool Execute(DungeonContext& context) = 0;
};
