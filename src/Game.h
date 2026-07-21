#pragma once

#include <array>
#include <memory>

#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <SDL_mixer.h>

#include "Functions/Util.h"
#include "GenerateDungeon/Enum.h"
#include "Scene/Scene.h"
#include "Scene/1_Start.h"
#include "Scene/2_Home.h"
#include "Scene/3_DungeonMenu.h"
#include "Scene/4_Dungeon.h"
#include "Scene/5_Congratulations.h"
#include "Scene/6_GameOver.h"

class Game
{
public:
    Game();
    ~Game();

    bool Init();
    void RunLoop();
    void Shutdown();

private:
    Scene* CurrentScene() const;
    void Input();
    void Update();
    void Output();

    SDL_Event event{};
    Mix_Music* mMusic = nullptr;
    bool mIsRunning;
    bool mIsShutdown = false;

    std::unique_ptr<Start> mStart;
    std::unique_ptr<Home> mHome;
    std::unique_ptr<DungeonMenu> mDungeonMenu;
    std::unique_ptr<Dungeon> mDungeon;
    std::unique_ptr<Congratulations> mCongratulations;
    std::unique_ptr<GameOver> mGameOver;

    std::array<Scene*, SCENE_COUNT> mSceneTable{};
};
