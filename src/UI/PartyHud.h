#pragma once

#include <string>
#include <vector>

#include <SDL.h>
#include <SDL_ttf.h>

#include "GenerateDungeon/Partner.h"
#include "GenerateDungeon/Player.h"

/// @brief ダンジョン画面左上（メインHUDバー直下）にパーティー各メンバーのHP・レベルを描画するUI
class PartyHud
{
public:
    PartyHud();
    ~PartyHud();

    void render(SDL_Renderer* _renderer, const Player& _leader, const std::vector<Partner>& _partners);

private:
    void ensureFontLoaded();
    void drawText(SDL_Renderer* _renderer, const std::string& _text, int _x, int _y, SDL_Color _color);
    void drawMemberRow(
        SDL_Renderer* _renderer,
        int _x,
        int _y,
        const std::string& _name,
        int _level,
        int _nowHp,
        int _maxHp,
        bool _isDead,
        SDL_Color _badgeColor
    );

    TTF_Font* mFont = nullptr;
    bool mTriedLoadFont = false;
};
