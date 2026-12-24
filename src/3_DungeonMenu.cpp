#include "Scene/3_DungeonMenu.h"
#include "Meta/MetaSession.h"
#include "Render3D/Renderer3D.h"
#include "Render3D/Stages3D.h"
#include "UI/TextCache.h"

extern SDL_Renderer *gRenderer;
extern TTF_Font *gFontN;
extern TTF_Font *gFontB;
extern Mix_Chunk* gClickEffect;
extern SCENE gNowScene;

const int BUTTON_W = 280;
const int BUTTON_H = 66;

namespace
{
void renderCenteredMenuText(SDL_Renderer* _renderer, TTF_Font* _font, const std::string& _text, int _y, SDL_Color _color)
{
    if (!_renderer || !_font || _text.empty())
    {
        return;
    }

    SDL_Surface* shadow = TTF_RenderUTF8_Blended(_font, _text.c_str(), {8, 12, 20, 255});
    if (shadow)
    {
        SDL_Texture* tex = SDL_CreateTextureFromSurface(_renderer, shadow);
        if (tex)
        {
            SDL_Rect dst = {(SCREEN_WIDTH - shadow->w) / 2 + 2, _y + 2, shadow->w, shadow->h};
            SDL_RenderCopy(_renderer, tex, nullptr, &dst);
            SDL_DestroyTexture(tex);
        }
        SDL_FreeSurface(shadow);
    }

    SDL_Surface* surface = TTF_RenderUTF8_Blended(_font, _text.c_str(), _color);
    if (surface)
    {
        SDL_Texture* tex = SDL_CreateTextureFromSurface(_renderer, surface);
        if (tex)
        {
            SDL_Rect dst = {(SCREEN_WIDTH - surface->w) / 2, _y, surface->w, surface->h};
            SDL_RenderCopy(_renderer, tex, nullptr, &dst);
            SDL_DestroyTexture(tex);
        }
        SDL_FreeSurface(surface);
    }
}
} // namespace

DungeonMenu::DungeonMenu()
{
    LoadData();

    mAreaDivide.setCallback([]() {
        if (gClickEffect) Mix_PlayChannel(-1, gClickEffect, 0);
        gNowScene = SCENE::DUNGEON_AREA_DIVIDE;
    });

    mRRA.setCallback([]() {
        if (gClickEffect) Mix_PlayChannel(-1, gClickEffect, 0);
        gNowScene = SCENE::DUNGEON_RRA;
    });

    mAreaDivide.create(
        gRenderer,
        (SCREEN_WIDTH / 2 - BUTTON_W) / 2,
        360,
        BUTTON_W,
        BUTTON_H,
        "1 / Enter : 区域分割法",
        gFontN,
        Color::SDL_blue,
        Color::SDL_white);

    mRRA.create(
        gRenderer,
        (SCREEN_WIDTH * 1.5 - BUTTON_W) / 2,
        360,
        BUTTON_W,
        BUTTON_H,
        "2 : 迷宮ランダム(RRA)",
        gFontN,
        Color::SDL_blue,
        Color::SDL_white);
}

DungeonMenu::~DungeonMenu()
{
    mBgTexture.free();
    if (mTitleFont)
    {
        TTF_CloseFont(mTitleFont);
        mTitleFont = nullptr;
    }
    if (mSubFont)
    {
        TTF_CloseFont(mSubFont);
        mSubFont = nullptr;
    }
}

void DungeonMenu::OnEnter()
{
    mAreaDivide.release();
    mRRA.release();
    mSelected = 0;
}

void DungeonMenu::LoadData()
{
    mBgTexture.loadFromFile(resource_path("bg_dungeon_menu.png"));
    mTitleFont = TTF_OpenFont(resource_path("JF-Dot-K14B.ttf").c_str(), 28);
    mSubFont = TTF_OpenFont(resource_path("JF-Dot-K14.ttf").c_str(), 18);
}

void DungeonMenu::Input(SDL_Event event)
{
    if (Renderer3D::Active())
    {
        const SDL_Keycode key = event.key.keysym.sym;
        const int before = mSelected;
        if (event.type == SDL_KEYDOWN && (key == SDLK_LEFT || key == SDLK_a || key == SDLK_1))
        {
            mSelected = 0;
        }
        else if (event.type == SDL_KEYDOWN && (key == SDLK_RIGHT || key == SDLK_d || key == SDLK_2))
        {
            mSelected = 1;
        }
        else if (key == SDLK_RETURN && mSelected == 1)
        {
            event.key.keysym.sym = SDLK_2; // 選んでいる方で決定する
        }
        if (mSelected != before && gClickEffect)
        {
            Mix_PlayChannel(-1, gClickEffect, 0);
        }
        Stages3D::Instance().setSelection(mSelected);
    }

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
        case SDLK_ESCAPE:
            if (gClickEffect) Mix_PlayChannel(-1, gClickEffect, 0);
            gNowScene = SCENE::HOME;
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
        default:
            break;
        }
    }
}

void DungeonMenu::Update()
{
}

void DungeonMenu::renderOver3D() const
{
    TextCache& text = TextCache::Instance();
    const auto& offer = MetaSession::Instance().getSelectedOffer();
    const int center = SCREEN_WIDTH / 2;
    drawGlassPanel(gRenderer, {center - 270, 18, 540, 92}, {255, 214, 110, 225}, 165);
    text.draw(gRenderer, "出撃準備", center, 26, {150, 226, 255, 255}, 14, false, TextCache::CENTER);
    text.draw(gRenderer, offer.title, center, 44, {255, 232, 140, 255}, 28, true, TextCache::CENTER);
    text.draw(gRenderer,
        "救助 " + std::to_string(offer.mission.getRescueTarget()) + "匹   全" + std::to_string(offer.mission.getFloorCount()) +
        "フロア   制限 " + std::to_string(offer.mission.getTurnLimit()) + "ターン",
        center, 84, {235, 244, 255, 255}, 14, false, TextCache::CENTER);

    const char* names[2] = {"区域分割法", "迷宮ランダム"};
    const char* notes[2] = {"整った部屋と通路の 王道ダンジョン", "迷路のように 入り組んだ探索ダンジョン"};
    for (int i = 0; i < 2; ++i)
    {
        const bool chosen = i == mSelected;
        const bool pressed = (i == 0 ? mAreaDivide : mRRA).isPressed;
        const SDL_Rect card = {i == 0 ? 64 : SCREEN_WIDTH - 64 - 330, 516 + (pressed ? 3 : 0), 330, 84};
        drawGlassPanel(gRenderer, card, chosen ? SDL_Color{255, 222, 110, 250} : SDL_Color{96, 122, 170, 190}, chosen ? 195 : 130);
        const Uint8 alpha = chosen ? 255 : 165;
        text.draw(gRenderer, std::to_string(i + 1), card.x + 26, card.y + 15, chosen ? SDL_Color{255, 222, 110, 255} : SDL_Color{160, 180, 215, 255}, 28, true, TextCache::CENTER, alpha);
        text.draw(gRenderer, names[i], card.x + 50, card.y + 15, {255, 255, 255, 255}, 28, true, TextCache::LEFT, alpha);
        text.draw(gRenderer, notes[i], card.x + card.w / 2, card.y + 56, {206, 222, 246, 255}, 14, false, TextCache::CENTER, alpha);
    }
    text.draw(gRenderer, "[←][→]えらぶ   [Enter]突入   [Esc]基地へもどる", center, 626, {214, 228, 250, 255}, 14, false, TextCache::CENTER, 220);
}

void DungeonMenu::Output()
{
    if (Renderer3D::Active())
    {
        renderOver3D();
        return;
    }

    if (mBgTexture.getTexture())
    {
        SDL_Rect bgRect = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
        SDL_RenderCopy(gRenderer, mBgTexture.getTexture(), nullptr, &bgRect);
    }

    SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(gRenderer, 8, 12, 24, 95);
    SDL_Rect scrim = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
    SDL_RenderFillRect(gRenderer, &scrim);

    // ミッションブリーフィングパネル
    SDL_Rect panel = {110, 108, SCREEN_WIDTH - 220, 170};
    SDL_SetRenderDrawColor(gRenderer, 16, 24, 42, 215);
    SDL_RenderFillRect(gRenderer, &panel);
    SDL_SetRenderDrawColor(gRenderer, 120, 210, 255, 225);
    SDL_RenderDrawRect(gRenderer, &panel);
    SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_NONE);

    if (gRenderer)
    {
        TTF_Font* titleFont = mTitleFont ? mTitleFont : gFontB;
        TTF_Font* subFont = mSubFont ? mSubFont : gFontN;
        const auto& offer = MetaSession::Instance().getSelectedOffer();

        renderCenteredMenuText(gRenderer, titleFont, "【出撃準備】 " + offer.title, 128, {255, 225, 95, 255});

        const std::string detail =
            "救助目標: " + std::to_string(offer.mission.getRescueTarget()) + "匹" +
            "   全" + std::to_string(offer.mission.getFloorCount()) + "フロア" +
            "   制限: " + std::to_string(offer.mission.getTurnLimit()) + "ターン";
        renderCenteredMenuText(gRenderer, subFont, detail, 178, {235, 245, 255, 255});
        renderCenteredMenuText(gRenderer, subFont, "ダンジョンの生成方式を選んで突入してください  ([Esc]で基地へ戻る)", 224, {150, 225, 255, 255});

        // 各ボタンの補足説明
        const int leftCenter = SCREEN_WIDTH / 4;
        const int rightCenter = (SCREEN_WIDTH * 3) / 4;
        SDL_Surface* s1 = TTF_RenderUTF8_Blended(subFont, "整った部屋と通路の王道ダンジョン", {215, 230, 245, 255});
        if (s1)
        {
            SDL_Texture* t = SDL_CreateTextureFromSurface(gRenderer, s1);
            if (t)
            {
                SDL_Rect dst = {leftCenter - s1->w / 2, 444, s1->w, s1->h};
                SDL_RenderCopy(gRenderer, t, nullptr, &dst);
                SDL_DestroyTexture(t);
            }
            SDL_FreeSurface(s1);
        }
        SDL_Surface* s2 = TTF_RenderUTF8_Blended(subFont, "迷路のように入り組んだ探索ダンジョン", {215, 230, 245, 255});
        if (s2)
        {
            SDL_Texture* t = SDL_CreateTextureFromSurface(gRenderer, s2);
            if (t)
            {
                SDL_Rect dst = {rightCenter - s2->w / 2, 444, s2->w, s2->h};
                SDL_RenderCopy(gRenderer, t, nullptr, &dst);
                SDL_DestroyTexture(t);
            }
            SDL_FreeSurface(s2);
        }
    }

    mAreaDivide.Draw();
    mRRA.Draw();
}

void DungeonMenu::PlayMusic()
{
}
