#pragma once

#include <iostream>
#include <SDL.h>
#include <SDL_ttf.h>
#include <SDL_mixer.h>

#include "../UI/Button.h"
#include "../Functions/Color.h"
#include "../GenerateDungeon/Const.h"
#include "../GenerateDungeon/Enum.h"
#include "../GenerateDungeon/LTexture.h"
#include "Scene.h"

class Congratulations : public Scene
{
public:
    Congratulations();
    ~Congratulations() override;

    void OnEnter() override;

    void Input(SDL_Event event) override;
    void Update() override;
    void Output() override;

private:
    void LoadData();

    SDL_Rect cong_back = {10, 10, SCREEN_WIDTH - 20, 140};
    SDL_Rect cong_text = {15, 15, SCREEN_WIDTH - 30, 130};
    Button to_home, to_dungeonmenu;
    SDL_Texture* mTextTexture = nullptr;
    TTF_Font* mDetailFont = nullptr;
    LTexture mBgTexture;
    LTexture mEmblemTexture;
    Uint32 mEnteredAt = 0;
};
