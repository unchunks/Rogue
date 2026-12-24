#include "Game.h"
#include "Scene/1_Start.h"
#include "Scene/2_Home.h"
#include "Scene/3_DungeonMenu.h"
#include "Scene/4_Dungeon.h"
#include "Scene/5_Congratulations.h"
#include "Scene/6_GameOver.h"
#include "Meta/MetaSession.h"
#include "Core/AudioSystem.h"

extern SDL_Window *gWindow;
extern SDL_Renderer *gRenderer;
extern TTF_Font *gFontN, *gFontB;
extern Mix_Chunk* gClickEffect;
extern SCENE gNowScene;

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

    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 4096) < 0)
    {
        SDL_Log("Unable to initialize SDL_mixer: %s", Mix_GetError());
        return false;
    }

    // Create SDL Window
    mWindow = SDL_CreateWindow(
        "Rogue",
        SDL_WINDOWPOS_UNDEFINED,
        SDL_WINDOWPOS_UNDEFINED,
        SCREEN_WIDTH,
        SCREEN_HEIGHT,
        0
    );
    if (!mWindow)
    {
        SDL_Log("Failed to create window: %s", SDL_GetError());
        return false;
    }
    gWindow = mWindow;

    // Create SDL Renderer
    mRenderer = SDL_CreateRenderer(
        mWindow,
        -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );
    if (!mRenderer)
    {
        SDL_Log("Failed to create renderer: %s", SDL_GetError());
        return false;
    }
    gRenderer = mRenderer;

    // Initialize ResourceManager
    if (!mResourceManager.Init())
    {
        SDL_Log("Failed to initialize ResourceManager");
        return false;
    }

    // レガシー互換用の同期
    gFontN = mResourceManager.GetNormalFont();
    gFontB = mResourceManager.GetBoldFont();
    gClickEffect = mResourceManager.GetClickSound();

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
        AudioSystem::OnSceneChanged(mResourceManager, nextScene);
    });
    mSceneManager.ChangeScene(START);

    return true;
}

void Game::RunLoop()
{
    int beforeTime = SDL_GetTicks();
    int afterTime = SDL_GetTicks();
    int elapsedTime = 0;

    while (mIsRunning)
    {
        beforeTime = SDL_GetTicks();

        Input();
        Update();
        Output();

        if (mContext && mContext->IsQuitRequested())
        {
            mIsRunning = false;
        }

        // FPS調整
        afterTime = SDL_GetTicks();
        elapsedTime = afterTime - beforeTime;
        if (SPF > elapsedTime)
        {
            SDL_Delay(SPF - elapsedTime);
        }
    }
}

void Game::Input()
{
    while (SDL_PollEvent(&mEvent))
    {
        if (mEvent.type == SDL_QUIT)
        {
            mIsRunning = false;
        }

        if (mEvent.type != SDL_KEYDOWN && mEvent.type != SDL_KEYUP)
        {
            continue;
        }

        const Scene* scene = mSceneManager.GetCurrentScene();
        if (mEvent.key.keysym.sym == SDLK_ESCAPE && (scene == nullptr || !scene->HandlesEscape()))
        {
            if (mEvent.type == SDL_KEYDOWN && mEvent.key.repeat == 0)
            {
                mIsRunning = false;
            }
            continue;
        }

        mSceneManager.HandleInput(mEvent);
    }
}

void Game::Update()
{
    mSceneManager.Update();
}

void Game::Output()
{
    SDL_SetRenderDrawColor(mRenderer, 50, 50, 50, 255);
    SDL_RenderClear(mRenderer);

    mSceneManager.Render();

    SDL_RenderPresent(mRenderer);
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

    mResourceManager.Shutdown();
    gClickEffect = nullptr;
    gFontN = nullptr;
    gFontB = nullptr;

    Mix_CloseAudio();

    if (mRenderer)
    {
        SDL_DestroyRenderer(mRenderer);
        mRenderer = nullptr;
        gRenderer = nullptr;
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
