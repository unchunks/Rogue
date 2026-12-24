#include "Scene/6_GameOver.h"
#include "Functions/Util.h"
#include "Meta/MetaSession.h"
#include "Render3D/Renderer3D.h"
#include "UI/ResultPanel.h"

extern SDL_Renderer *gRenderer;
extern TTF_Font *gFontN, *gFontB;
extern Mix_Chunk* gClickEffect;
extern SCENE gNowScene;
extern std::string gDefeatReason;

const int BUTTON_W = 250;
const int BUTTON_H = 60;

GameOver::GameOver()
{
    LoadData();

    to_home.setCallback([]() {
        if (gClickEffect) Mix_PlayChannel(-1, gClickEffect, 0);
        gNowScene = SCENE::HOME;
    });

    to_dungeonmenu.setCallback([]() {
        if (gClickEffect) Mix_PlayChannel(-1, gClickEffect, 0);
        gNowScene = SCENE::DUNGEON_MENU;
    });

    to_home.create(
        gRenderer,
        (SCREEN_WIDTH / 2 - BUTTON_W) / 2,
        SCREEN_HEIGHT - BUTTON_H - 32,
        BUTTON_W,
        BUTTON_H,
        "1 :　　 ホーム画面へ　　",
        gFontN,
        Color::SDL_blue,
        Color::SDL_white);

    to_dungeonmenu.create(
        gRenderer,
        (SCREEN_WIDTH * 1.5 - BUTTON_W) / 2,
        SCREEN_HEIGHT - BUTTON_H - 32,
        BUTTON_W,
        BUTTON_H,
        "2 : ダンジョンメニューへ",
        gFontN,
        Color::SDL_blue,
        Color::SDL_white);

}

GameOver::~GameOver()
{
    mBgTexture.free();
}

void GameOver::OnEnter()
{
    to_home.release();
    to_dungeonmenu.release();
    mEnteredAt = SDL_GetTicks();
}

void GameOver::LoadData()
{
    mBgTexture.loadFromFile(resource_path("bg_gameover.png"));
}

void GameOver::Input(SDL_Event event)
{
    if (event.type == SDL_KEYDOWN)
    {
        switch (event.key.keysym.sym)
        {
        case SDLK_1:
        case SDLK_RETURN:
            to_home.press();
            break;
        case SDLK_2:
            to_dungeonmenu.press();
            break;
        default:
            break;
        }
        return;
    }

    if (event.type == SDL_KEYUP)
    {
        switch (event.key.keysym.sym)
        {
        case SDLK_1:
        case SDLK_RETURN:
            if (to_home.isPressed)
            {
                to_home.release();
                to_home.trigger();
            }
            break;
        case SDLK_2:
            if (to_dungeonmenu.isPressed)
            {
                to_dungeonmenu.release();
                to_dungeonmenu.trigger();
            }
            break;
        default:
            break;
        }
    }
}

void GameOver::Update()
{
}

void GameOver::Output()
{
    const Uint32 ticks = SDL_GetTicks();
    // 3D表示のときは、景色はすでに描かれている
    if (!Renderer3D::Active() && mBgTexture.getTexture())
    {
        SDL_Rect bgRect = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
        SDL_RenderCopy(gRenderer, mBgTexture.getTexture(), nullptr, &bgRect);

        // 静かに舞い落ちる蒼い光粒と霧
        SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_ADD);
        for (int i = 0; i < 20; ++i)
        {
            const int px = (i * 61 + static_cast<int>(ticks * 0.01)) % SCREEN_WIDTH;
            const int py = (i * 47 + static_cast<int>(ticks * (0.025 + (i % 4) * 0.008))) % SCREEN_HEIGHT;
            SDL_SetRenderDrawColor(gRenderer, 140, 165, 255, 95);
            SDL_Rect drop = {px, py, 3, 6};
            SDL_RenderFillRect(gRenderer, &drop);
        }
        SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_NONE);
    }

    renderResultPanel(gRenderer, false, static_cast<float>(ticks - mEnteredAt) / 1000.0f);
    renderResultButtons(gRenderer, to_home.isPressed, to_dungeonmenu.isPressed);
}
