#pragma once

#include <memory>
#include <string>
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <SDL_mixer.h>

#include "Functions/Util.h"
#include "GenerateDungeon/Enum.h"
#include "Core/EventBus.h"
#include "Core/ResourceManager.h"
#include "Core/GameContext.h"
#include "Render3D/Math3D.h"
#include "Scene/SceneManager.h"
#include "UI/UiCanvas.h"

class Game
{
public:
    Game();
    ~Game();

    bool Init();
    void RunLoop();
    void Shutdown();

private:
    void Input();
    void Update();
    void Output(float _dt);

    bool createWindow();
    void toggleFullscreen();
    void requestScreenshot();
    /// @brief 画面の切り替え待ち（暗転中）か
    bool isLeaving() const;
    void updateTransition(float _dt);
    void renderNotice();

    SDL_Window* mWindow = nullptr;
    SDL_Renderer* mRenderer = nullptr;
    UiCanvas mUi; // OpenGLを使うときの、2D描画の描き先
    SDL_Event mEvent{};

    bool mIsRunning = true;
    bool mIsShutdown = false;

    EventBus mEventBus;
    ResourceManager mResourceManager;
    SceneManager mSceneManager;
    std::unique_ptr<GameContext> mContext;

    float mTime = 0.0f;
    float mLeave = 0.0f;       // 画面を離れる演出の進み具合
    float mFade = 1.0f;        // 暗転の濃さ
    Vec3 mFadeColor;
    std::string mNotice;       // 画面スタイルの切り替えなどの短い通知
    float mNoticeTimer = 0.0f;
};
