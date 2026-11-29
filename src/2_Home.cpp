#include "Scene/2_Home.h"

extern SDL_Renderer *gRenderer;
extern TTF_Font *gFontN;
extern Mix_Chunk* gClickEffect;
extern SCENE gNowScene;

const int TOP_BUTTON_W = 120;
const int TOP_BUTTON_H = 60;
const int SIDE_BUTTON_W = 250;
const int SIDE_BUTTON_H = 60;

const int SLEEP_NUM = 15;
const int SLEEP_SPEED = 3;
const int SLEEP_W = 256;
const int SLEEP_H = 256;

namespace
{
void renderText(SDL_Renderer *renderer, TTF_Font *font, const std::string &text, int x, int y, SDL_Color color)
{
    if (!renderer || !font) return;
    SDL_Surface *surface = TTF_RenderUTF8_Blended(font, text.c_str(), color);
    if (surface == nullptr)
        return;

    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_Rect dest = {x, y, surface->w, surface->h};
    SDL_RenderCopy(renderer, texture, nullptr, &dest);
    SDL_DestroyTexture(texture);
    SDL_FreeSurface(surface);
}
}

Home::Home()
    : mAnimFrame(0)
{
    LoadData();

    mDungeonButton.setCallback([]() {
        Mix_PlayChannel(-1, gClickEffect, 0);
        gNowScene = SCENE::DUNGEON_MENU;
    });

    mDungeonButton.create(
        gRenderer,
        SCREEN_WIDTH - SIDE_BUTTON_W - PADDING,
        (SIDE_BUTTON_H + 10) * 3 + PADDING,
        SIDE_BUTTON_W,
        SIDE_BUTTON_H,
        "Enter:任務開始",
        gFontN,
        Color::SDL_blue,
        Color::SDL_white);
}

Home::~Home()
{
    mBornSleepTexture.free();
    mBornSleepSpriteClips.clear();
    mBornSleepSpriteClips.shrink_to_fit();
}

void Home::LoadData()
{
    mBornSleepSpriteClips.resize(SLEEP_NUM, {0, 0, 0, 0});
    if (!mBornSleepTexture.loadFromFile(resource_path("bone_sleeping.png")))
    {
        SDL_Log("Failed to load walking animation texture!\n");
        return;
    }
    for (int sprite_num = 0; sprite_num < SLEEP_NUM; sprite_num++)
    {
        mBornSleepSpriteClips.at(sprite_num).x = SPRITE_CHAR_WIDTH * sprite_num;
        mBornSleepSpriteClips.at(sprite_num).y = SPRITE_CHAR_HEIGHT * 0;
        mBornSleepSpriteClips.at(sprite_num).w = SPRITE_CHAR_WIDTH;
        mBornSleepSpriteClips.at(sprite_num).h = SPRITE_CHAR_HEIGHT;
    }
    mBornSleepBox = {10, SCREEN_HEIGHT - SLEEP_H, SLEEP_W, SLEEP_H};
}

void Home::Input(SDL_Event event)
{
    if (event.type == SDL_KEYDOWN)
    {
        if (event.key.keysym.sym == SDLK_RETURN)
        {
            mDungeonButton.press();
        }
        return;
    }

    if (event.key.keysym.sym == SDLK_RETURN && mDungeonButton.isPressed)
    {
        mDungeonButton.release();
        mDungeonButton.trigger();
    }
}

void Home::Update()
{
}

void Home::Output()
{
    mDungeonButton.Draw();

    // ミッション情報パネル（P1-5）
    if (gRenderer && gFontN)
    {
        SDL_Rect missionBox = {50, 40, 560, 110};
        SDL_SetRenderDrawColor(gRenderer, 30, 35, 50, 220);
        SDL_RenderFillRect(gRenderer, &missionBox);
        SDL_SetRenderDrawColor(gRenderer, 80, 120, 180, 255);
        SDL_RenderDrawRect(gRenderer, &missionBox);

        const SDL_Color titleColor = {255, 215, 0, 255};
        const SDL_Color textColor = {255, 255, 255, 255};
        const SDL_Color subColor = {180, 200, 220, 255};

        renderText(gRenderer, gFontN, "【受託任務】救助隊ミッション", 70, 52, titleColor);
        renderText(gRenderer, gFontN, "3 Pokemon to rescue, 200 turn limit, 5 floors", 70, 80, textColor);
        renderText(gRenderer, gFontN, "救助目標: 3匹  /  制限: 200ターン  /  全5階", 70, 108, subColor);
    }

    mAnimFrame++;
    if (mAnimFrame >= SLEEP_NUM * FPS / SLEEP_SPEED)
    {
        mAnimFrame = 0;
    }
    int c_sprite_num = (mAnimFrame * SLEEP_SPEED / FPS);

    SDL_Rect renderQuad = { mBornSleepBox.x, mBornSleepBox.y, SLEEP_W, SLEEP_H };
    SDL_RenderCopy(gRenderer, mBornSleepTexture.getTexture(), &mBornSleepSpriteClips[c_sprite_num], &renderQuad);
}

void Home::PlayMusic()
{
}
