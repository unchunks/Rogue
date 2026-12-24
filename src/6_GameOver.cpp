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

namespace
{
void renderCenteredText(SDL_Renderer *_renderer, TTF_Font *_font, const std::string &_text, int _y, SDL_Color _color)
{
    if (!_renderer || !_font || _text.empty())
    {
        return;
    }

    SDL_Surface *surface = TTF_RenderUTF8_Blended(_font, _text.c_str(), _color);
    if (!surface)
    {
        return;
    }

    SDL_Texture *tex = SDL_CreateTextureFromSurface(_renderer, surface);
    if (tex)
    {
        SDL_Rect dest = {(SCREEN_WIDTH - surface->w) / 2, _y, surface->w, surface->h};
        SDL_RenderCopy(_renderer, tex, nullptr, &dest);
        SDL_DestroyTexture(tex);
    }
    SDL_FreeSurface(surface);
}
} // namespace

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
    mBgTexture.free();
    if (mDetailFont)
    {
        TTF_CloseFont(mDetailFont);
        mDetailFont = nullptr;
    }
    if (mTextTexture)
    {
        SDL_DestroyTexture(mTextTexture);
        mTextTexture = nullptr;
    }
}

void GameOver::OnEnter()
{
    to_home.release();
    to_dungeonmenu.release();
    mEnteredAt = SDL_GetTicks();
}

void GameOver::LoadData()
{
    mDetailFont = TTF_OpenFont(resource_path("JF-Dot-K14.ttf").c_str(), 22);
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
    if (Renderer3D::Active())
    {
        renderResultPanel(gRenderer, false, static_cast<float>(ticks - mEnteredAt) / 1000.0f);
        renderResultButtons(gRenderer, to_home.isPressed, to_dungeonmenu.isPressed);
        return;
    }

    if (mBgTexture.getTexture())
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

    SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(gRenderer, 60, 16, 22, 195);
    SDL_RenderFillRect(gRenderer, &over_back);
    SDL_SetRenderDrawColor(gRenderer, 225, 95, 95, 235);
    SDL_RenderDrawRect(gRenderer, &over_back);
    SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_NONE);

    if (mTextTexture)
    {
        SDL_RenderCopy(gRenderer, mTextTexture, nullptr, &over_text);
    }

    TTF_Font* font = mDetailFont ? mDetailFont : gFontN;
    const auto& meta = MetaSession::Instance();
    const MissionResult& res = meta.getLastResult();
    const Profile& profile = meta.getProfile();

    if (font && gRenderer)
    {
        SDL_Rect panel = {80, 166, SCREEN_WIDTH - 160, 360};
        SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(gRenderer, 36, 20, 24, 235);
        SDL_RenderFillRect(gRenderer, &panel);
        SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_NONE);
        SDL_SetRenderDrawColor(gRenderer, 220, 80, 80, 255);
        SDL_RenderDrawRect(gRenderer, &panel);

        const SDL_Color white = {255, 255, 255, 255};
        const SDL_Color red = {255, 130, 130, 255};
        const SDL_Color orange = {255, 185, 90, 255};
        const SDL_Color sub = {200, 210, 225, 255};

        if (res.valid)
        {
            int y = 190;
            const int step = 38;

            renderCenteredText(gRenderer, font,
                "【任務失敗】 " + res.missionName, y, red);
            y += step;

            const std::string reason = res.defeatReason.empty() ? gDefeatReason : res.defeatReason;
            renderCenteredText(gRenderer, font, "理由: " + reason, y, white);
            y += step;

            renderCenteredText(gRenderer, font,
                "到達フロア: " + std::to_string(res.floorReached) + "/" + std::to_string(res.totalFloors) + "F" +
                "   救助数: " + std::to_string(res.rescuedCount) + "/" + std::to_string(res.rescueTarget) +
                "   経過ターン: " + std::to_string(res.turnsUsed),
                y, sub);
            y += step + 10;

            renderCenteredText(gRenderer, font,
                "ペナルティ: 所持ポケの半分を失った... (-" + std::to_string(res.coinsLost) + " ポケ)",
                y, orange);
            y += step;

            renderCenteredText(gRenderer, font,
                "残り所持ポケ: " + std::to_string(profile.getCoins()) + " ポケ   (倉庫のアイテムは無事だった)",
                y, white);
        }
        else if (!gDefeatReason.empty())
        {
            renderCenteredText(gRenderer, font, "理由: " + gDefeatReason, 240, white);
        }
    }

    to_home.Draw();
    to_dungeonmenu.Draw();
}
