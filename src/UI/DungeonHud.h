#pragma once

#include <string>
#include <vector>

#include <SDL.h>

#include "Gameplay/Dungeon/Errand.h"
#include "Gameplay/Dungeon/GiftFlame.h"
#include "Gameplay/Dungeon/NightMood.h"
#include "Gameplay/Dungeon/WaySite.h"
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
        NIGHT_MOOD mood = MOOD_CALM;
        const GiftFlames& flames;
        const Errand& errand;
        const std::vector<WayLamp>& lamps;
    };

    /// @brief 階層に着いたときの見出しを出す
    void startBanner() { mBannerStart = SDL_GetTicks(); }
    void render(SDL_Renderer* _renderer, const State& _state, DungeonView3D& _view);
    /// @brief もらい火の一覧を、画面の右はしに並べる（2D表示とも共通）
    static void renderFlames(SDL_Renderer* _renderer, const GiftFlames& _flames, int _top);

private:
    void renderParty(SDL_Renderer* _renderer, const State& _state) const;
    void renderStatus(SDL_Renderer* _renderer, const State& _state, DungeonView3D& _view) const;
    void renderSkills(SDL_Renderer* _renderer, const Player& _player) const;
    void renderLog(SDL_Renderer* _renderer, const State& _state) const;
    void renderBanner(SDL_Renderer* _renderer, const State& _state, const DungeonView3D& _view) const;

    Uint32 mBannerStart = 0;
};
