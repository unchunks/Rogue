#include "Scene/2_Home.h"
#include "Meta/MetaSession.h"

extern SDL_Renderer *gRenderer;
extern TTF_Font *gFontN;
extern TTF_Font *gFontB;
extern Mix_Chunk* gClickEffect;
extern SCENE gNowScene;

const int SIDE_BUTTON_W = 250;
const int SIDE_BUTTON_H = 56;

const int SLEEP_NUM = 15;
const int SLEEP_SPEED = 3;
const int SLEEP_W = 256;
const int SLEEP_H = 256;

namespace
{
void renderText(SDL_Renderer *_renderer, TTF_Font *_font, const std::string &_text, int _x, int _y, SDL_Color _color)
{
    if (!_renderer || !_font || _text.empty())
    {
        return;
    }

    SDL_Surface *surface = TTF_RenderUTF8_Blended(_font, _text.c_str(), _color);
    if (surface == nullptr)
    {
        return;
    }

    SDL_Texture *texture = SDL_CreateTextureFromSurface(_renderer, surface);
    if (texture != nullptr)
    {
        SDL_Rect dest = {_x, _y, surface->w, surface->h};
        SDL_RenderCopy(_renderer, texture, nullptr, &dest);
        SDL_DestroyTexture(texture);
    }
    SDL_FreeSurface(surface);
}
} // namespace

Home::Home()
    : mAnimFrame(0)
{
    LoadData();

    mDungeonButton.setCallback([this]() {
        tryStartSelectedMission();
    });

    mDungeonButton.create(
        gRenderer,
        SCREEN_WIDTH - SIDE_BUTTON_W - 20,
        SCREEN_HEIGHT - SIDE_BUTTON_H - 18,
        SIDE_BUTTON_W,
        SIDE_BUTTON_H,
        "Enter:任務開始",
        gFontN,
        Color::SDL_blue,
        Color::SDL_white);
}

Home::~Home()
{
    if (mSmallFont)
    {
        TTF_CloseFont(mSmallFont);
        mSmallFont = nullptr;
    }
    mBornSleepTexture.free();
    mBornSleepSpriteClips.clear();
    mBornSleepSpriteClips.shrink_to_fit();
}

void Home::OnEnter()
{
    mFeedbackMessage.clear();
    mDungeonButton.release();
}

void Home::LoadData()
{
    mSmallFont = TTF_OpenFont(resource_path("JF-Dot-K14.ttf").c_str(), 20);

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

void Home::tryStartSelectedMission()
{
    auto& meta = MetaSession::Instance();
    if (!meta.isSelectedMissionUnlocked())
    {
        const auto& offer = meta.getSelectedOffer();
        mFeedbackMessage = "ランク不足！必要ランク: " + Profile::getRankName(offer.requiredRank);
        if (gClickEffect)
        {
            Mix_PlayChannel(-1, gClickEffect, 0);
        }
        return;
    }

    mFeedbackMessage.clear();
    if (gClickEffect)
    {
        Mix_PlayChannel(-1, gClickEffect, 0);
    }
    gNowScene = SCENE::DUNGEON_MENU;
}

void Home::Input(SDL_Event event)
{
    if (event.type == SDL_KEYDOWN)
    {
        switch (event.key.keysym.sym)
        {
        case SDLK_UP:
        case SDLK_w:
            MetaSession::Instance().selectPrev();
            mFeedbackMessage.clear();
            if (gClickEffect) Mix_PlayChannel(-1, gClickEffect, 0);
            break;
        case SDLK_DOWN:
        case SDLK_s:
            MetaSession::Instance().selectNext();
            mFeedbackMessage.clear();
            if (gClickEffect) Mix_PlayChannel(-1, gClickEffect, 0);
            break;
        case SDLK_1:
        case SDLK_2:
        case SDLK_3:
        case SDLK_4:
        {
            const size_t idx = static_cast<size_t>(event.key.keysym.sym - SDLK_1);
            if (MetaSession::Instance().selectIndex(idx))
            {
                mFeedbackMessage.clear();
                if (gClickEffect) Mix_PlayChannel(-1, gClickEffect, 0);
            }
            break;
        }
        case SDLK_RETURN:
            mDungeonButton.press();
            break;
        default:
            break;
        }
        return;
    }

    if (event.type == SDL_KEYUP && event.key.keysym.sym == SDLK_RETURN && mDungeonButton.isPressed)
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
    TTF_Font* bodyFont = mSmallFont ? mSmallFont : gFontN;
    TTF_Font* headFont = gFontB ? gFontB : gFontN;

    const auto& meta = MetaSession::Instance();
    const Profile& profile = meta.getProfile();
    const auto& offers = meta.getOffers();
    const size_t selectedIdx = meta.getSelectedIndex();

    if (gRenderer && bodyFont)
    {
        const SDL_Color goldColor = {255, 215, 0, 255};
        const SDL_Color whiteColor = {255, 255, 255, 255};
        const SDL_Color cyanColor = {130, 220, 255, 255};
        const SDL_Color subColor = {185, 200, 220, 255};
        const SDL_Color greenColor = {120, 240, 140, 255};
        const SDL_Color lockColor = {160, 130, 130, 255};
        const SDL_Color warnColor = {255, 110, 110, 255};

        // 1. 救助隊ステータス・ヘッダーパネル
        SDL_Rect statusBox = {20, 14, SCREEN_WIDTH - 40, 122};
        SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(gRenderer, 25, 32, 48, 235);
        SDL_RenderFillRect(gRenderer, &statusBox);
        SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_NONE);
        SDL_SetRenderDrawColor(gRenderer, 90, 135, 200, 255);
        SDL_RenderDrawRect(gRenderer, &statusBox);

        renderText(gRenderer, headFont, "救助基地", 36, 22, goldColor);

        const std::string rankLine =
            "ランク: " + Profile::getRankName(profile.getRank()) +
            "  (" + std::to_string(profile.getRankPoints()) +
            "/" + std::to_string(profile.getNextRankThreshold()) + " pt)";
        renderText(gRenderer, bodyFont, rankLine, 210, 26, cyanColor);

        const std::string coinsLine = "所持ポケ: " + std::to_string(profile.getCoins()) + " ポケ";
        renderText(gRenderer, bodyFont, coinsLine, 660, 26, goldColor);

        const std::string statsLine =
            "リーダー Lv." + std::to_string(profile.getPlayerLevel()) +
            " (EXP " + std::to_string(profile.getPlayerExp()) + "/" + std::to_string(profile.getExpToNextLevel()) + ")" +
            "   HP:" + std::to_string(profile.getPlayerMaxHP()) +
            "  STR:" + std::to_string(profile.getPlayerSTR()) +
            "  VIT:" + std::to_string(profile.getPlayerVIT());
        renderText(gRenderer, bodyFont, statsLine, 36, 66, whiteColor);

        const std::string recordLine =
            "クリア: " + std::to_string(profile.getMissionsCleared()) + "回" +
            "   失敗: " + std::to_string(profile.getMissionsFailed()) + "回";
        renderText(gRenderer, bodyFont, recordLine, 660, 66, subColor);

        int totalStored = 0;
        int otherStored = 0;
        for (int i = 0; i < static_cast<int>(ITEM_TYPE_NUMBER); ++i)
        {
            const ITEM_TYPE t = static_cast<ITEM_TYPE>(i);
            const int cnt = profile.getStorageCount(t);
            totalStored += cnt;
            if (t != ITEM_HEAL_SMALL && t != ITEM_HEAL_MEDIUM && t != ITEM_HEAL_LARGE)
            {
                otherStored += cnt;
            }
        }
        std::string storageLine =
            "倉庫アイテム(計" + std::to_string(totalStored) + "個):  小ポーション x" + std::to_string(profile.getStorageCount(ITEM_HEAL_SMALL)) +
            "   中ポーション x" + std::to_string(profile.getStorageCount(ITEM_HEAL_MEDIUM)) +
            "   大ポーション x" + std::to_string(profile.getStorageCount(ITEM_HEAL_LARGE));
        if (otherStored > 0)
        {
            storageLine += "   ほか道具 x" + std::to_string(otherStored);
        }
        renderText(gRenderer, bodyFont, storageLine, 36, 100, greenColor);

        // 2. 左側操作ガイドパネル（寝ているキャラの上）
        SDL_Rect guideBox = {20, 150, 248, 244};
        SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(gRenderer, 25, 32, 48, 225);
        SDL_RenderFillRect(gRenderer, &guideBox);
        SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_NONE);
        SDL_SetRenderDrawColor(gRenderer, 80, 115, 170, 255);
        SDL_RenderDrawRect(gRenderer, &guideBox);

        renderText(gRenderer, bodyFont, "【操作ガイド】", 34, 164, goldColor);
        renderText(gRenderer, bodyFont, "↑ / ↓ : 依頼選択", 34, 202, whiteColor);
        renderText(gRenderer, bodyFont, "1 - 4 : 直接選択", 34, 234, whiteColor);
        renderText(gRenderer, bodyFont, "Enter : 任務開始", 34, 266, whiteColor);
        renderText(gRenderer, bodyFont, "Esc   : 終了(自動保存)", 34, 298, subColor);

        if (!mFeedbackMessage.empty())
        {
            renderText(gRenderer, bodyFont, mFeedbackMessage, 30, 344, warnColor);
        }

        // 3. ミッション依頼ボード（右側）
        SDL_Rect boardBox = {284, 150, SCREEN_WIDTH - 304, 424};
        SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(gRenderer, 22, 28, 42, 235);
        SDL_RenderFillRect(gRenderer, &boardBox);
        SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_NONE);
        SDL_SetRenderDrawColor(gRenderer, 90, 135, 200, 255);
        SDL_RenderDrawRect(gRenderer, &boardBox);

        renderText(gRenderer, bodyFont, "【依頼ボード】 挑戦する救助ミッションを選択してください", 302, 164, goldColor);

        for (size_t i = 0; i < offers.size(); ++i)
        {
            const auto& offer = offers[i];
            const bool isSelected = (i == selectedIdx);
            const bool unlocked = meta.isMissionUnlocked(i);

            SDL_Rect card = {302, 200 + static_cast<int>(i) * 88, SCREEN_WIDTH - 340, 78};

            if (isSelected)
            {
                SDL_SetRenderDrawColor(gRenderer, unlocked ? 45 : 60, unlocked ? 68 : 40, unlocked ? 110 : 48, 255);
            }
            else
            {
                SDL_SetRenderDrawColor(gRenderer, 30, 36, 52, 255);
            }
            SDL_RenderFillRect(gRenderer, &card);

            if (isSelected)
            {
                SDL_SetRenderDrawColor(gRenderer, unlocked ? 255 : 220, unlocked ? 215 : 100, unlocked ? 0 : 100, 255);
            }
            else
            {
                SDL_SetRenderDrawColor(gRenderer, 70, 95, 135, 255);
            }
            SDL_RenderDrawRect(gRenderer, &card);

            const std::string prefix = isSelected ? "▶ " : "   ";
            const std::string titleText =
                prefix + std::to_string(i + 1) + ". " + offer.title + "  [" + offer.difficultyLabel + "]";
            const SDL_Color titleColor = !unlocked ? lockColor : (isSelected ? goldColor : whiteColor);
            renderText(gRenderer, bodyFont, titleText, card.x + 14, card.y + 10, titleColor);

            const std::string statusTag = unlocked
                ? ("報酬倍率: " + std::to_string(offer.bonusMultiplierPercent) + "%")
                : ("必要ランク: " + Profile::getRankName(offer.requiredRank));
            const SDL_Color tagColor = unlocked ? greenColor : warnColor;
            renderText(gRenderer, bodyFont, statusTag, card.x + 445, card.y + 10, tagColor);

            const std::string detailText =
                "救助目標: " + std::to_string(offer.mission.getRescueTarget()) + "匹" +
                "   制限ターン: " + std::to_string(offer.mission.getTurnLimit()) +
                "   フロア数: 全" + std::to_string(offer.mission.getFloorCount()) + "階";
            renderText(gRenderer, bodyFont, detailText, card.x + 28, card.y + 42, unlocked ? subColor : lockColor);
        }
    }

    mDungeonButton.Draw();

    mAnimFrame++;
    if (mAnimFrame >= SLEEP_NUM * FPS / SLEEP_SPEED)
    {
        mAnimFrame = 0;
    }
    int c_sprite_num = (mAnimFrame * SLEEP_SPEED / FPS);

    if (mBornSleepTexture.getTexture() && !mBornSleepSpriteClips.empty())
    {
        SDL_Rect renderQuad = { mBornSleepBox.x, mBornSleepBox.y, SLEEP_W, SLEEP_H };
        SDL_RenderCopy(gRenderer, mBornSleepTexture.getTexture(), &mBornSleepSpriteClips[c_sprite_num], &renderQuad);
    }
}

void Home::PlayMusic()
{
}
