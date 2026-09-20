#pragma once

#include <iostream>
#include <vector>
#include <SDL.h>
#include <SDL_ttf.h>
#include <SDL_mixer.h>

#include "../UI/Button.h"
#include "../Functions/Color.h"
#include "../Functions/Util.h"
#include "../GenerateDungeon/Const.h"
#include "../GenerateDungeon/LTexture.h"
#include "../GenerateDungeon/Enum.h"
#include "Scene.h"

class Home : public Scene
{
public:
    Home();
    ~Home();

    void Input(SDL_Event event) override;
    void Update() override;
    void Output() override;

private:
    void LoadData();
    void PlayMusic();

    Button mDungeonButton;

    int mAnimFrame;
    SDL_Rect mBornSleepBox;
    LTexture mBornSleepTexture;
    std::vector<SDL_Rect> mBornSleepSpriteClips;
};
