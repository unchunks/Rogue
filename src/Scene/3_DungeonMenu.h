#pragma once

#include <iostream>
#include <SDL.h>
#include <SDL_ttf.h>
#include <SDL_mixer.h>

#include "../UI/Button.h"
#include "../Functions/Color.h"
#include "../Functions/Util.h"
#include "../GenerateDungeon/Const.h"
#include "../GenerateDungeon/Enum.h"
#include "../GenerateDungeon/LTexture.h"
#include "Scene.h"

class DungeonMenu : public Scene
{
public:
    DungeonMenu();
    ~DungeonMenu() override;

    void OnEnter() override;

    void Input(SDL_Event event) override;
    void Update() override;
    void Output() override;
    bool HandlesEscape() const override { return true; }

private:
    void LoadData();
    void PlayMusic();

    Button mAreaDivide;
    Button mRRA;
    LTexture mBgTexture;
    TTF_Font* mTitleFont = nullptr;
    TTF_Font* mSubFont = nullptr;
};
