#pragma once

#include <SDL.h>
#include <SDL_ttf.h>

#include "GenerateDungeon/Player.h"

/// @brief ダンジョン画面下部にわざスロット（4枠）とクールダウンを表示するコンパクトHUD
class SkillHud
{
public:
    SkillHud();
    ~SkillHud();

    SkillHud(const SkillHud&) = delete;
    SkillHud& operator=(const SkillHud&) = delete;

    /// @brief わざスロットバーとプレイヤー特性を描画する
    void render(SDL_Renderer* _renderer, const Player& _player);

private:
    void ensureFontLoaded();
    void drawText(SDL_Renderer* _renderer, const std::string& _text, int _x, int _y, SDL_Color _color);

    TTF_Font* mFont = nullptr;
    bool mTriedLoadFont = false;
};
