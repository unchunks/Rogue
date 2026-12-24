#pragma once

#include <string>
#include <vector>

#include <SDL.h>

#include "GenerateDungeon/Mission.h"
#include "GenerateDungeon/Partner.h"
#include "GenerateDungeon/Player.h"
#include "Render3D/DungeonView3D.h"

/// @brief 3D表示のときのダンジョンHUD（パーティー・ミニマップ・灯技・ログ・階層の見出し）
class DungeonHud
{
public:
    struct State
    {
        const Player& player;
        const std::vector<Partner>& partners;
        const Mission& mission;
        const std::vector<std::string>& log;
        int floor = 1;
        int coins = 0;
        int bagUsed = 0;
        int bagMax = 0;
        bool mapOpen = false;
    };

    /// @brief 階層に着いたときの見出しを出す
    void startBanner() { mBannerStart = SDL_GetTicks(); }
    void render(SDL_Renderer* _renderer, const State& _state, DungeonView3D& _view);

private:
    void renderParty(SDL_Renderer* _renderer, const State& _state) const;
    void renderStatus(SDL_Renderer* _renderer, const State& _state, DungeonView3D& _view) const;
    void renderSkills(SDL_Renderer* _renderer, const Player& _player) const;
    void renderLog(SDL_Renderer* _renderer, const State& _state) const;
    void renderBanner(SDL_Renderer* _renderer, const State& _state, const DungeonView3D& _view) const;

    Uint32 mBannerStart = 0;
};
