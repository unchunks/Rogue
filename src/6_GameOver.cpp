#include "Scene/6_GameOver.h"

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
        Mix_PlayChannel(-1, gClickEffect, 0);
        gNowScene = SCENE::HOME;
    });

    to_dungeonmenu.setCallback([]() {
        Mix_PlayChannel(-1, gClickEffect, 0);
        gNowScene = SCENE::DUNGEON_MENU;
    });

    to_home.create(
        gRenderer,
        (SCREEN_WIDTH / 2 - BUTTON_W) / 2,
        (SCREEN_HEIGHT - BUTTON_H + 200) / 2,
        BUTTON_W,
        BUTTON_H,
        "1 :　　 ホーム画面へ　　",
        gFontN,
        Color::SDL_blue,
        Color::SDL_white);

    to_dungeonmenu.create(
        gRenderer,
        (SCREEN_WIDTH * 1.5 - BUTTON_W) / 2,
        (SCREEN_HEIGHT - BUTTON_H + 200) / 2,
        BUTTON_W,
        BUTTON_H,
        "2 : ダンジョンメニューへ",
        gFontN,
        Color::SDL_blue,
        Color::SDL_white);

    if (gRenderer && gFontB)
    {
        SDL_Surface *surface = TTF_RenderUTF8_Blended(gFontB, "GameOver", {255, 255, 255, 255});
        if (surface)
        {
            mTextTexture = SDL_CreateTextureFromSurface(gRenderer, surface);
            SDL_FreeSurface(surface);
        }
    }
}

GameOver::~GameOver()
{
    if (mTextTexture)
    {
        SDL_DestroyTexture(mTextTexture);
        mTextTexture = nullptr;
    }
}

void GameOver::LoadData()
{
}

void GameOver::Input(SDL_Event event)
{
    if (event.type == SDL_KEYDOWN)
    {
        switch (event.key.keysym.sym)
        {
        case SDLK_1: to_home.press(); break;
        case SDLK_2: to_dungeonmenu.press(); break;
        }
        return;
    }

    switch (event.key.keysym.sym)
    {
    case SDLK_1:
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
    }
}

void GameOver::Update()
{
}

void GameOver::Output()
{
    SDL_SetRenderDrawColor(gRenderer, 255, 45, 45, 255);
    SDL_RenderFillRect(gRenderer, &over_back);

    if (mTextTexture)
    {
        SDL_RenderCopy(gRenderer, mTextTexture, NULL, &over_text);
    }

    if (!gDefeatReason.empty() && gFontN && gRenderer)
    {
        SDL_Color textColor = {255, 255, 255, 255};
        std::string reasonText = "理由: " + gDefeatReason;
        SDL_Surface *surface = TTF_RenderUTF8_Blended(gFontN, reasonText.c_str(), textColor);
        if (surface)
        {
            SDL_Texture *tex = SDL_CreateTextureFromSurface(gRenderer, surface);
            if (tex)
            {
                SDL_Rect dest = {(SCREEN_WIDTH - surface->w) / 2, 230, surface->w, surface->h};
                SDL_RenderCopy(gRenderer, tex, NULL, &dest);
                SDL_DestroyTexture(tex);
            }
            SDL_FreeSurface(surface);
        }
    }

    to_home.Draw();
    to_dungeonmenu.Draw();
}
