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

    if (gRenderer && gFontB)
    {
        SDL_Surface *surface = TTF_RenderUTF8_Blended(gFontB, "Congratulations!", {255, 255, 255, 255});
        if (surface)
        {
            mTextTexture = SDL_CreateTextureFromSurface(gRenderer, surface);
            SDL_FreeSurface(surface);
        }
    }
}

Congratulations::~Congratulations()
{
    mBgTexture.free();
    mEmblemTexture.free();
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

void Congratulations::OnEnter()
{
    to_home.release();
    to_dungeonmenu.release();
    mEnteredAt = SDL_GetTicks();
}

void Congratulations::LoadData()
{
    mDetailFont = TTF_OpenFont(resource_path("JF-Dot-K14.ttf").c_str(), 22);
    mBgTexture.loadFromFile(resource_path("bg_victory.png"));
    mEmblemTexture.loadFromFile(resource_path("rescue_emblem.png"));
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
    if (Renderer3D::Active())
    {
        renderResultPanel(gRenderer, true, static_cast<float>(ticks - mEnteredAt) / 1000.0f);
        renderResultButtons(gRenderer, to_home.isPressed, to_dungeonmenu.isPressed);
        return;
    }

    if (mBgTexture.getTexture())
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

    SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(gRenderer, 28, 34, 54, 190);
    SDL_RenderFillRect(gRenderer, &cong_back);
    SDL_SetRenderDrawColor(gRenderer, 255, 215, 80, 240);
    SDL_RenderDrawRect(gRenderer, &cong_back);
    SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_NONE);

    if (mTextTexture)
    {
        SDL_RenderCopy(gRenderer, mTextTexture, nullptr, &cong_text);
    }

    if (mEmblemTexture.getTexture())
    {
        SDL_Rect leftEmb = {28, 28, 100, 100};
        SDL_Rect rightEmb = {SCREEN_WIDTH - 128, 28, 100, 100};
        SDL_RenderCopy(gRenderer, mEmblemTexture.getTexture(), nullptr, &leftEmb);
        SDL_RenderCopy(gRenderer, mEmblemTexture.getTexture(), nullptr, &rightEmb);
    }

    TTF_Font* font = mDetailFont ? mDetailFont : gFontN;
    const auto& meta = MetaSession::Instance();
    const MissionResult& res = meta.getLastResult();
    const Profile& profile = meta.getProfile();

    if (font && gRenderer)
    {
        SDL_Rect panel = {80, 166, SCREEN_WIDTH - 160, 380};
        SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(gRenderer, 20, 28, 44, 235);
        SDL_RenderFillRect(gRenderer, &panel);
        SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_NONE);
        SDL_SetRenderDrawColor(gRenderer, 255, 215, 0, 255);
        SDL_RenderDrawRect(gRenderer, &panel);

        const SDL_Color white = {255, 255, 255, 255};
        const SDL_Color gold = {255, 215, 0, 255};
        const SDL_Color cyan = {130, 225, 255, 255};
        const SDL_Color green = {130, 255, 160, 255};

        if (res.valid)
        {
            int y = 186;
            const int step = 34;

            renderCenteredText(gRenderer, font,
                "【任務達成】 " + res.missionName, y, gold);
            y += step;

            renderCenteredText(gRenderer, font,
                "救助: " + std::to_string(res.rescuedCount) + "/" + std::to_string(res.rescueTarget) + "匹" +
                "   使用ターン: " + std::to_string(res.turnsUsed) + "/" + std::to_string(res.turnLimit) +
                "   踏破: " + std::to_string(res.floorReached) + "/" + std::to_string(res.totalFloors) + "F",
                y, white);
            y += step + 8;

            std::string coinsText =
                "獲得ポケ: +" + std::to_string(res.coinsEarned) + " ポケ";
            if (res.dungeonCoinsFound > 0)
            {
                coinsText += " (うち拾得: " + std::to_string(res.dungeonCoinsFound) + ")";
            }
            coinsText += "   (合計: " + std::to_string(profile.getCoins()) + " ポケ)";
            renderCenteredText(gRenderer, font, coinsText, y, gold);
            y += step;

            renderCenteredText(gRenderer, font,
                "救助隊ポイント: +" + std::to_string(res.rankPointsEarned) + " pt   (現在: " +
                Profile::getRankName(profile.getRank()) + " " + std::to_string(profile.getRankPoints()) + " pt)",
                y, cyan);
            y += step;

            renderCenteredText(gRenderer, font,
                "獲得EXP: +" + std::to_string(res.expEarned) + "   (リーダー Lv." +
                std::to_string(profile.getPlayerLevel()) + "  EXP " +
                std::to_string(profile.getPlayerExp()) + "/" + std::to_string(profile.getExpToNextLevel()) + ")",
                y, green);
            y += step + 10;

            if (res.rankedUp)
            {
                renderCenteredText(gRenderer, font,
                    "★ ランクアップ！ " + Profile::getRankName(res.oldRank) + " → " + Profile::getRankName(res.newRank) + " ★",
                    y, gold);
                y += step;
            }

            if (res.leveledUp)
            {
                renderCenteredText(gRenderer, font,
                    "★ レベルアップ！ Lv." + std::to_string(res.oldLevel) + " → Lv." + std::to_string(res.newLevel) +
                    " (HP/STR/VIT が上がった！) ★",
                    y, cyan);
                y += step;
            }

            if (!res.partnerLevelUps.empty())
            {
                std::string pLvText = "★ 仲間レベルアップ: ";
                for (size_t i = 0; i < res.partnerLevelUps.size(); ++i)
                {
                    if (i > 0) pLvText += " / ";
                    pLvText += res.partnerLevelUps[i].name + " Lv." +
                               std::to_string(res.partnerLevelUps[i].oldLevel) + "→" +
                               std::to_string(res.partnerLevelUps[i].newLevel);
                }
                renderCenteredText(gRenderer, font, pLvText, y, green);
                y += step;
            }

            if (!res.recruitedNames.empty())
            {
                std::string recText = "★ 新たな仲間が救助隊に加わった: ";
                for (size_t i = 0; i < res.recruitedNames.size(); ++i)
                {
                    if (i > 0) recText += "・";
                    recText += res.recruitedNames[i];
                }
                renderCenteredText(gRenderer, font, recText + " ★", y, gold);
            }
        }
        else if (!gLastResult.empty())
        {
            renderCenteredText(gRenderer, font, gLastResult, 240, white);
        }
    }

    to_home.Draw();
    to_dungeonmenu.Draw();
}
