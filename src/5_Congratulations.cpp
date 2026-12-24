#include "Scene/5_Congratulations.h"
#include <cmath>
#include "Functions/Util.h"
#include "Meta/MetaSession.h"
#include "Render3D/Renderer3D.h"
#include "UI/ResultPanel.h"

extern SDL_Renderer *gRenderer;
extern TTF_Font *gFontN, *gFontB;
extern Mix_Chunk* gClickEffect;
extern SCENE gNowScene;
extern std::string gLastResult;

const int BUTTON_W = 250;
const int BUTTON_H = 60;

Congratulations::Congratulations()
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

Congratulations::~Congratulations()
{
    mBgTexture.free();
    mEmblemTexture.free();
}

void Congratulations::OnEnter()
{
    to_home.release();
    to_dungeonmenu.release();
    mEnteredAt = SDL_GetTicks();
}

void Congratulations::LoadData()
{
    mBgTexture.loadFromFile(resource_path("bg_victory.png"));
    mEmblemTexture.loadFromFile(resource_path("keeper_emblem.png"));
}

void Congratulations::Input(SDL_Event event)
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

void Congratulations::Update()
{
}

void Congratulations::Output()
{
    const Uint32 ticks = SDL_GetTicks();
    // 3D表示のときは、景色はすでに描かれている
    if (!Renderer3D::Active() && mBgTexture.getTexture())
    {
        SDL_Rect bgRect = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
        SDL_RenderCopy(gRenderer, mBgTexture.getTexture(), nullptr, &bgRect);

        // 祝福のキラキラ黄金スパークル＆花びらパーティクル
        SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_ADD);
        for (int i = 0; i < 24; ++i)
        {
            const int px = (i * 53 + static_cast<int>(ticks * (0.015 + (i % 3) * 0.006))) % SCREEN_WIDTH;
            const int py = SCREEN_HEIGHT - ((i * 41 + static_cast<int>(ticks * (0.02 + (i % 4) * 0.007))) % (SCREEN_HEIGHT + 30));
            const double pulse = 0.5 + 0.5 * std::sin(ticks * 0.004 + i);
            const Uint8 a = static_cast<Uint8>(165.0 * pulse);
            if (i % 3 == 0)
            {
                SDL_SetRenderDrawColor(gRenderer, 255, 195, 220, a);
            }
            else
            {
                SDL_SetRenderDrawColor(gRenderer, 255, 235, 115, a);
            }
            SDL_Rect sp = {px, py, (i % 2 == 0) ? 5 : 3, (i % 2 == 0) ? 5 : 3};
            SDL_RenderFillRect(gRenderer, &sp);
        }
        SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_NONE);
    }
    if (!Renderer3D::Active() && mEmblemTexture.getTexture())
    {
        const SDL_Rect emblemRect = {28, 28, 100, 100};
        SDL_RenderCopy(gRenderer, mEmblemTexture.getTexture(), nullptr, &emblemRect);
    }

    renderResultPanel(gRenderer, true, static_cast<float>(ticks - mEnteredAt) / 1000.0f);
    renderResultButtons(gRenderer, to_home.isPressed, to_dungeonmenu.isPressed);
}
