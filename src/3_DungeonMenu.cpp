#include "Scene/3_DungeonMenu.h"
#include "Meta/MetaSession.h"

extern SDL_Renderer *gRenderer;
extern TTF_Font *gFontN;
extern Mix_Chunk* gClickEffect;
extern SCENE gNowScene;

const int BUTTON_W = 250;
const int BUTTON_H = 60;

DungeonMenu::DungeonMenu()
{
    LoadData();

    mAreaDivide.setCallback([]() {
        Mix_PlayChannel(-1, gClickEffect, 0);
        gNowScene = SCENE::DUNGEON_AREA_DIVIDE;
    });

    mRRA.setCallback([]() {
        Mix_PlayChannel(-1, gClickEffect, 0);
        gNowScene = SCENE::DUNGEON_RRA;
    });

    mAreaDivide.create(
        gRenderer,
        (SCREEN_WIDTH / 2 - BUTTON_W) / 2,
        (SCREEN_HEIGHT - BUTTON_H) / 2,
        BUTTON_W,
        BUTTON_H,
        "1 : 区域分割法",
        gFontN,
        Color::SDL_blue,
        Color::SDL_white);

    mRRA.create(
        gRenderer,
        (SCREEN_WIDTH * 1.5 - BUTTON_W) / 2,
        (SCREEN_HEIGHT - BUTTON_H) / 2,
        BUTTON_W,
        BUTTON_H,
        "2 : 　 RRA 　",
        gFontN,
        Color::SDL_blue,
        Color::SDL_white);
}

DungeonMenu::~DungeonMenu()
{
}

void DungeonMenu::LoadData()
{
}

void DungeonMenu::Input(SDL_Event event)
{
    if (event.type == SDL_KEYDOWN)
    {
        switch (event.key.keysym.sym)
        {
        case SDLK_1:
        case SDLK_RETURN:
            mAreaDivide.press();
            break;
        case SDLK_2:
            mRRA.press();
            break;
        }
        return;
    }

    switch (event.key.keysym.sym)
    {
    case SDLK_1:
    case SDLK_RETURN:
        if (mAreaDivide.isPressed)
        {
            mAreaDivide.release();
            mAreaDivide.trigger();
        }
        break;
    case SDLK_2:
        if (mRRA.isPressed)
        {
            mRRA.release();
            mRRA.trigger();
        }
        break;
    }
}

void DungeonMenu::Update()
{
}

void DungeonMenu::Output()
{
    if (gRenderer && gFontN)
    {
        const auto& offer = MetaSession::Instance().getSelectedOffer();
        const std::string text =
            "出撃ミッション: " + offer.title +
            " (救助" + std::to_string(offer.mission.getRescueTarget()) +
            "匹 / " + std::to_string(offer.mission.getFloorCount()) + "F)";
        SDL_Surface* surface = TTF_RenderUTF8_Blended(gFontN, text.c_str(), {255, 215, 0, 255});
        if (surface)
        {
            SDL_Texture* tex = SDL_CreateTextureFromSurface(gRenderer, surface);
            if (tex)
            {
                SDL_Rect dst = {(SCREEN_WIDTH - surface->w) / 2, 160, surface->w, surface->h};
                SDL_RenderCopy(gRenderer, tex, nullptr, &dst);
                SDL_DestroyTexture(tex);
            }
            SDL_FreeSurface(surface);
        }
    }

    mAreaDivide.Draw();
    mRRA.Draw();
}

void DungeonMenu::PlayMusic()
{
}
