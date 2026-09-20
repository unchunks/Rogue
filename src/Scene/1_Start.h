#pragma once

#include <iostream>
#include <SDL.h>
#include <SDL_ttf.h>
#include <SDL_mixer.h>

#include "../UI/Button.h"
#include "../Functions/Color.h"
#include "../GenerateDungeon/Const.h"
#include "../GenerateDungeon/Enum.h"
#include "Scene.h"

class Start : public Scene
{
public:
    Start();
    ~Start();

    void Input(SDL_Event event) override;
    void Update() override;
    void Output() override;

private:
    void LoadData();
    void PlayMusic();

    Button mStartButton;
};
