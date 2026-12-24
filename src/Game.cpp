#include "Game.h"
#include "Scene/1_Start.h"
#include "Scene/2_Home.h"
#include "Scene/3_DungeonMenu.h"
#include "Scene/4_Dungeon.h"
#include "Scene/5_Congratulations.h"
#include "Scene/6_GameOver.h"
#include "Meta/MetaSession.h"
#include "Core/AudioSystem.h"
#include "Render3D/Renderer3D.h"
#include "Render3D/Stages3D.h"
#include "UI/TextCache.h"

#include <algorithm>
#include <ctime>
#include <filesystem>

extern SDL_Window *gWindow;
extern SDL_Renderer *gRenderer;
extern TTF_Font *gFontN, *gFontB;
extern SCENE gNowScene;

namespace
{
constexpr float LEAVE_SECONDS = 0.42f;      // 通常の暗転
constexpr float DIVE_SECONDS = 0.95f;       // タイトルの門・出撃の階段へ飛び込む演出
constexpr float FADE_IN_SECONDS = 0.55f;
constexpr float NOTICE_SECONDS = 1.8f;

/// @brief カメラが光の中へ飛び込む演出で離れる画面か
bool isDive(SCENE _from, SCENE _to)
{
    return _from == START || (_from == DUNGEON_MENU && (_to == DUNGEON_AREA_DIVIDE || _to == DUNGEON_RRA));
}
} // namespace

Game::Game()
    : mIsRunning(true)
    , mIsShutdown(false)
{
}

Game::~Game()
{
    Shutdown();
}

bool Game::Init()
{
    // Initialize SDL
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0)
    {
        SDL_Log("Unable to initialize SDL: %s", SDL_GetError());
        return false;
    }

    // Initialize SDL_IMG
    if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG))
    {
        SDL_Log("Unable to initialize SDL_IMG: %s", IMG_GetError());
        return false;
    }

    // Initialize SDL_TTF
    if (TTF_Init() != 0)
    {
        SDL_Log("Unable to initialize SDL_TTF: %s", TTF_GetError());
        return false;
    }

    // Initialize SDL_Mix
    if (Mix_Init(MIX_INIT_MP3 | MIX_INIT_OGG) < 0)
    {
        SDL_Log("Unable to initialize SDL_Mix: %s", Mix_GetError());
        return false;
    }

    // 効果音が見た目から遅れないよう、溜める量を小さくする（1024 で約23ミリ秒）
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 1024) < 0)
    {
        SDL_Log("Unable to initialize SDL_mixer: %s", Mix_GetError());
        return false;
    }
    Mix_AllocateChannels(32);

    if (!createWindow())
    {
        return false;
    }
    gWindow = mWindow;
    gRenderer = mRenderer;
    if (SDL_Surface* icon = IMG_Load(resource_path("keeper_icon.png").c_str()))
    {
        SDL_SetWindowIcon(mWindow, icon);
        SDL_FreeSurface(icon);
    }

    // Initialize ResourceManager
    if (!mResourceManager.Init())
    {
        SDL_Log("Failed to initialize ResourceManager");
        return false;
    }

    // レガシー互換用の同期
    gFontN = mResourceManager.GetNormalFont();
    gFontB = mResourceManager.GetBoldFont();
    AudioSystem::Instance().SetResources(&mResourceManager);

    // Create GameContext
    mContext = std::make_unique<GameContext>(
        mWindow,
        mRenderer,
        mResourceManager,
        mEventBus,
        mSceneManager
    );

    // メタプロフィール読み込み
    MetaSession::Instance().load();

    // Register Scenes with SceneManager
    auto startScene = std::make_shared<Start>();
    auto homeScene = std::make_shared<Home>();
    auto dungeonMenuScene = std::make_shared<DungeonMenu>();
    auto dungeonScene = std::make_shared<Dungeon>();
    dungeonScene->SetResourceManager(&mResourceManager);
    auto congratsScene = std::make_shared<Congratulations>();
    auto gameOverScene = std::make_shared<GameOver>();

    mSceneManager.RegisterScene(START, startScene);
    mSceneManager.RegisterScene(HOME, homeScene);
    mSceneManager.RegisterScene(DUNGEON_MENU, dungeonMenuScene);
    mSceneManager.RegisterScene(DUNGEON_AREA_DIVIDE, dungeonScene);
    mSceneManager.RegisterScene(DUNGEON_RRA, dungeonScene);
    mSceneManager.RegisterScene(CONGRATULATIONS, congratsScene);
    mSceneManager.RegisterScene(GAME_OVER, gameOverScene);

    // シーンごとのBGM切替を設定してから初期シーンへ遷移
    mSceneManager.SetOnSceneChanged([this](SCENE nextScene)
    {
        AudioSystem::Instance().OnSceneChanged(nextScene);
        Stages3D::Instance().enter(nextScene);
        mLeave = 0.0f;
    });
    mSceneManager.ChangeScene(START);

    return true;
}

static const char* const WINDOW_TITLE = "ヨモシビ ― 灯守りたちと 底なしの夜 ―";

bool Game::createWindow()
{
    SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS, "permonitorv2");

    // 画面に収まる範囲で、UIの1.5倍の大きさを基本にする
    SDL_Rect usable = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
    SDL_GetDisplayUsableBounds(0, &usable);
    const float fit = std::min(usable.w * 0.94f / SCREEN_WIDTH, usable.h * 0.90f / SCREEN_HEIGHT);
    const float scale = std::max(0.6f, std::min(1.5f, fit));
    Renderer3D::SetWindowAttributes();
    mWindow = SDL_CreateWindow(
        WINDOW_TITLE,
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        static_cast<int>(SCREEN_WIDTH * scale),
        static_cast<int>(SCREEN_HEIGHT * scale),
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI
    );
    if (mWindow != nullptr && Renderer3D::Instance().init(mWindow))
    {
        SDL_SetWindowMinimumSize(mWindow, SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2);
        mUiSurface = SDL_CreateRGBSurfaceWithFormat(0, SCREEN_WIDTH, SCREEN_HEIGHT, 32, SDL_PIXELFORMAT_ARGB8888);
        mRenderer = mUiSurface != nullptr ? SDL_CreateSoftwareRenderer(mUiSurface) : nullptr;
        if (mRenderer != nullptr)
        {
            return true;
        }
        SDL_Log("Failed to create UI renderer: %s", SDL_GetError());
        Renderer3D::Instance().shutdown();
    }

    // OpenGL 3.3 が使えない環境では従来の2D表示で動かす
    if (mWindow != nullptr)
    {
        SDL_DestroyWindow(mWindow);
    }
    mWindow = SDL_CreateWindow(WINDOW_TITLE, SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, SCREEN_WIDTH, SCREEN_HEIGHT, 0);
    if (!mWindow)
    {
        SDL_Log("Failed to create window: %s", SDL_GetError());
        return false;
    }
    mRenderer = SDL_CreateRenderer(mWindow, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!mRenderer)
    {
        SDL_Log("Failed to create renderer: %s", SDL_GetError());
        return false;
    }
    return true;
}

void Game::RunLoop()
{
    // ロジックは従来どおり毎秒FPS回、3D表示の描画は画面の更新に合わせて行う
    constexpr double STEP = 1.0 / FPS;
    const double frequency = static_cast<double>(SDL_GetPerformanceFrequency());
    Uint64 last = SDL_GetPerformanceCounter();
    double accumulator = STEP;

    while (mIsRunning)
    {
        const Uint64 now = SDL_GetPerformanceCounter();
        const double dt = std::min(0.1, static_cast<double>(now - last) / frequency);
        last = now;
        accumulator += dt;

        Input();
        const bool stepped = accumulator >= STEP;
        while (accumulator >= STEP)
        {
            Update();
            accumulator -= STEP;
        }
        AudioSystem::Instance().Update(static_cast<float>(dt));

        const bool minimized = (SDL_GetWindowFlags(mWindow) & SDL_WINDOW_MINIMIZED) != 0;
        if (!minimized && (stepped || Renderer3D::Active()))
        {
            Output(static_cast<float>(dt));
        }
        const double spent = static_cast<double>(SDL_GetPerformanceCounter() - now) / frequency;
        if (minimized)
        {
            SDL_Delay(30);
        }
        else if (spent < 0.003)
        {
            SDL_Delay(3); // 垂直同期が効かない環境で空回りしない
        }

        if (mContext && mContext->IsQuitRequested())
        {
            mIsRunning = false;
        }
    }
}

bool Game::isLeaving() const
{
    return Renderer3D::Active() && gNowScene != mSceneManager.GetCurrentSceneType();
}

void Game::toggleFullscreen()
{
    const bool full = (SDL_GetWindowFlags(mWindow) & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0;
    SDL_SetWindowFullscreen(mWindow, full ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
}

void Game::requestScreenshot()
{
    std::error_code error;
    std::filesystem::create_directories("screenshots", error);
    char name[64];
    const std::time_t now = std::time(nullptr);
    std::strftime(name, sizeof(name), "screenshots/rogue_%Y%m%d_%H%M%S.png", std::localtime(&now));
    Renderer3D::Instance().requestScreenshot(name);
}

void Game::Input()
{
    while (SDL_PollEvent(&mEvent))
    {
        if (mEvent.type == SDL_QUIT)
        {
            mIsRunning = false;
        }

        Scene* scene = mSceneManager.GetCurrentScene();
        if (mEvent.type == SDL_MOUSEWHEEL && scene != nullptr)
        {
            scene->OnWheel(static_cast<float>(mEvent.wheel.y));
        }

        if (mEvent.type != SDL_KEYDOWN && mEvent.type != SDL_KEYUP)
        {
            continue;
        }

        // 画面全体の操作はシーンへ渡さない（未定義キーでもターンが進むため）
        const SDL_Keycode key = mEvent.key.keysym.sym;
        if (key == SDLK_F3 || key == SDLK_F11 || key == SDLK_F12)
        {
            if (mEvent.type == SDL_KEYDOWN && mEvent.key.repeat == 0 && Renderer3D::Instance().isReady())
            {
                if (key == SDLK_F3)
                {
                    Renderer3D::Instance().cycleStyle();
                    mNotice = std::string("画面スタイル: ") + Renderer3D::Instance().getStyleName();
                    mNoticeTimer = NOTICE_SECONDS;
                }
                else if (key == SDLK_F11)
                {
                    toggleFullscreen();
                }
                else
                {
                    requestScreenshot();
                }
            }
            continue;
        }
        if (key == SDLK_ESCAPE && (scene == nullptr || !scene->HandlesEscape()))
        {
            if (mEvent.type == SDL_KEYDOWN && mEvent.key.repeat == 0)
            {
                mIsRunning = false;
            }
            continue;
        }

        if (!isLeaving())
        {
            mSceneManager.HandleInput(mEvent);
        }
    }
}

void Game::Update()
{
    // 3D表示では、暗転しきってからシーンを切り替える
    if (isLeaving() && mLeave < 1.0f)
    {
        return;
    }
    mSceneManager.Update();
}

void Game::updateTransition(float _dt)
{
    const SCENE from = mSceneManager.GetCurrentSceneType();
    if (isLeaving())
    {
        const bool dive = isDive(from, gNowScene);
        mLeave = std::min(1.0f, mLeave + _dt / (dive ? DIVE_SECONDS : LEAVE_SECONDS));
        mFade = std::max(mFade, smoothstepf(dive ? 0.45f : 0.0f, 1.0f, mLeave));
        mFadeColor = dive ? Vec3(0.78f, 0.95f, 1.0f) : Vec3(0.01f, 0.012f, 0.03f);
    }
    else
    {
        mFade = std::max(0.0f, mFade - _dt / FADE_IN_SECONDS);
    }
    Stages3D::Instance().setLeaving(mLeave);
}

void Game::renderNotice()
{
    if (mNoticeTimer <= 0.0f)
    {
        return;
    }
    const Uint8 alpha = static_cast<Uint8>(255.0f * std::min(1.0f, mNoticeTimer / 0.4f));
    TextCache& text = TextCache::Instance();
    const int w = text.width(mNotice, 14) + 28;
    drawGlassPanel(mRenderer, {(SCREEN_WIDTH - w) / 2, 10, w, 28}, {120, 200, 255, alpha}, static_cast<Uint8>(alpha * 0.7f));
    text.draw(mRenderer, mNotice, SCREEN_WIDTH / 2, 16, {235, 245, 255, 255}, 14, false, TextCache::CENTER, alpha);
}

void Game::Output(float _dt)
{
    Renderer3D& renderer = Renderer3D::Instance();
    mNoticeTimer = std::max(0.0f, mNoticeTimer - _dt);
    if (!renderer.isReady())
    {
        SDL_SetRenderDrawColor(mRenderer, 50, 50, 50, 255);
        SDL_RenderClear(mRenderer);
        mSceneManager.Render();
        SDL_RenderPresent(mRenderer);
        return;
    }

    const float dt = std::min(_dt, 0.05f); // 読み込み直後に演出が飛ばないようにする
    mTime += dt;
    renderer.beginFrame(mTime, dt);
    if (Renderer3D::Active())
    {
        updateTransition(dt);
        Scene* scene = mSceneManager.GetCurrentScene();
        if (scene == nullptr || !scene->Frame3D(mTime, dt))
        {
            Stages3D::Instance().frame(mSceneManager.GetCurrentSceneType(), mTime, dt);
        }
        View3D view = renderer.getView();
        if (mFade > view.fade)
        {
            view.fade = mFade;
            view.fadeColor = mFadeColor;
        }
        renderer.setView(view);

        // UIは透明な下地に描き、3Dの上に重ねる
        SDL_FillRect(mUiSurface, nullptr, 0);
        mSceneManager.Render();
        if (view.fade > 0.0f)
        {
            SDL_RenderFlush(mRenderer); // 溜まっている描画命令を先に反映する
            const int keep = static_cast<int>(256.0f * (1.0f - clamp01(view.fade)));
            for (int y = 0; y < mUiSurface->h; ++y)
            {
                Uint32* row = reinterpret_cast<Uint32*>(static_cast<Uint8*>(mUiSurface->pixels) + y * mUiSurface->pitch);
                for (int x = 0; x < mUiSurface->w; ++x)
                {
                    const Uint32 rb = ((row[x] & 0x00FF00FFU) * keep >> 8) & 0x00FF00FFU;
                    const Uint32 ag = ((row[x] >> 8 & 0x00FF00FFU) * keep) & 0xFF00FF00U;
                    row[x] = rb | ag;
                }
            }
        }
    }
    else
    {
        SDL_FillRect(mUiSurface, nullptr, 0xFF323232);
        mSceneManager.Render();
    }
    renderNotice();
    SDL_RenderFlush(mRenderer);
    renderer.render(mUiSurface);
}

void Game::Shutdown()
{
    if (mIsShutdown)
    {
        return;
    }
    mIsShutdown = true;

    MetaSession::Instance().save();

    mSceneManager.Clear();
    TextCache::Instance().clear();
    Stages3D::Instance().release();
    Renderer3D::Instance().shutdown();

    AudioSystem::Instance().SetResources(nullptr);
    mResourceManager.Shutdown();
    gFontN = nullptr;
    gFontB = nullptr;

    Mix_CloseAudio();

    if (mRenderer)
    {
        SDL_DestroyRenderer(mRenderer);
        mRenderer = nullptr;
        gRenderer = nullptr;
    }
    if (mUiSurface)
    {
        SDL_FreeSurface(mUiSurface);
        mUiSurface = nullptr;
    }

    if (mWindow)
    {
        SDL_DestroyWindow(mWindow);
        mWindow = nullptr;
        gWindow = nullptr;
    }

    IMG_Quit();
    TTF_Quit();
    Mix_Quit();
    SDL_Quit();
}
