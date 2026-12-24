#include "Scene/2_Home.h"
#include <algorithm>
#include "Gameplay/Skills/AbilitySystem.h"
#include "Gameplay/Skills/Skill.h"
#include "GenerateDungeon/Partner.h"
#include "Meta/MetaSession.h"
#include "Render3D/Renderer3D.h"
#include "UI/TextCache.h"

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
    mBgTexture.free();
    mEmblemTexture.free();
    mBornSleepTexture.free();
    mBornSleepSpriteClips.clear();
    mBornSleepSpriteClips.shrink_to_fit();
}

void Home::OnEnter()
{
    mFeedbackMessage.clear();
    mPartyMenuMessage.clear();
    mLoadoutMessage.clear();
    mPartyMenuOpen = false;
    mLoadoutMenuOpen = false;
    mDungeonButton.release();
}

void Home::LoadData()
{
    mSmallFont = TTF_OpenFont(resource_path("JF-Dot-K14.ttf").c_str(), 20);
    mBgTexture.loadFromFile(resource_path("bg_home.png"));
    mEmblemTexture.loadFromFile(resource_path("rescue_emblem.png"));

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

void Home::handlePartyMenuInput(const SDL_Event& _event)
{
    if (_event.type != SDL_KEYDOWN)
    {
        return;
    }

    auto& meta = MetaSession::Instance();
    auto& profile = meta.getProfile();
    const int rosterCount = static_cast<int>(profile.getRoster().size());
    constexpr int MAX_ROWS = 7;

    if (rosterCount > 0)
    {
        mPartyCursor = std::clamp(mPartyCursor, 0, rosterCount - 1);
    }
    else
    {
        mPartyCursor = 0;
    }

    switch (_event.key.keysym.sym)
    {
    case SDLK_UP:
    case SDLK_w:
        if (rosterCount > 0)
        {
            mPartyCursor = (mPartyCursor - 1 + rosterCount) % rosterCount;
            if (mPartyCursor < mPartyScroll)
            {
                mPartyScroll = mPartyCursor;
            }
            if (mPartyCursor >= mPartyScroll + MAX_ROWS)
            {
                mPartyScroll = mPartyCursor - MAX_ROWS + 1;
            }
            mPartyMenuMessage.clear();
            if (gClickEffect) Mix_PlayChannel(-1, gClickEffect, 0);
        }
        break;
    case SDLK_DOWN:
    case SDLK_s:
        if (rosterCount > 0)
        {
            mPartyCursor = (mPartyCursor + 1) % rosterCount;
            if (mPartyCursor < mPartyScroll)
            {
                mPartyScroll = mPartyCursor;
            }
            if (mPartyCursor >= mPartyScroll + MAX_ROWS)
            {
                mPartyScroll = mPartyCursor - MAX_ROWS + 1;
            }
            mPartyMenuMessage.clear();
            if (gClickEffect) Mix_PlayChannel(-1, gClickEffect, 0);
        }
        break;
    case SDLK_RETURN:
    case SDLK_SPACE:
    case SDLK_z:
        if (rosterCount > 0)
        {
            if (profile.toggleActivePartner(static_cast<size_t>(mPartyCursor)))
            {
                meta.save();
                const auto& member = profile.getRoster()[mPartyCursor];
                mPartyMenuMessage = profile.isActivePartner(static_cast<size_t>(mPartyCursor))
                    ? (member.name + "を 同行メンバーに 加えた！")
                    : (member.name + "を 待機にした。");
            }
            else
            {
                mPartyMenuMessage = "同行パートナーは 最大2体までです！（外してから選択）";
            }
            if (gClickEffect) Mix_PlayChannel(-1, gClickEffect, 0);
        }
        break;
    case SDLK_p:
    case SDLK_ESCAPE:
    case SDLK_x:
        mPartyMenuOpen = false;
        mPartyMenuMessage.clear();
        meta.save();
        if (gClickEffect) Mix_PlayChannel(-1, gClickEffect, 0);
        break;
    default:
        break;
    }
}

void Home::handleLoadoutMenuInput(const SDL_Event& _event)
{
    if (_event.type != SDL_KEYDOWN)
    {
        return;
    }

    auto& meta = MetaSession::Instance();
    auto& profile = meta.getProfile();
    constexpr int ROW_COUNT = 1 + SKILL_SLOT_COUNT; // 0: 特性, 1..4: わざスロット

    auto cycleSelection = [&](int _delta) {
        if (mLoadoutCursor == 0)
        {
            const int total = static_cast<int>(ABILITY_TYPE_NUMBER) - 1; // ABILITY_STURDY .. last
            int idx = static_cast<int>(profile.getPlayerAbility()) - 1;
            if (idx < 0 || idx >= total) idx = 0;
            idx = (idx + _delta + total) % total;
            const auto nextAbility = static_cast<ABILITY_TYPE>(idx + 1);
            profile.setPlayerAbility(nextAbility);
            meta.save();
            mLoadoutMessage = "リーダーの特性を「" + AbilitySystem::GetAbilityName(nextAbility) + "」に変更した！";
        }
        else
        {
            const int slot = mLoadoutCursor - 1;
            const int total = static_cast<int>(SKILL_ID_NUMBER) - 1; // SKILL_TACKLE .. last
            int idx = static_cast<int>(profile.getPlayerSkill(slot)) - 1;
            if (idx < 0 || idx >= total) idx = 0;
            idx = (idx + _delta + total) % total;
            const auto nextSkill = static_cast<SKILL_ID>(idx + 1);
            profile.setPlayerSkill(slot, nextSkill);
            meta.save();
            mLoadoutMessage = "スロット[" + std::to_string(slot + 1) + "]に「" + SkillDatabase::Get(nextSkill).name + "」をセットした！";
        }
        if (gClickEffect) Mix_PlayChannel(-1, gClickEffect, 0);
    };

    switch (_event.key.keysym.sym)
    {
    case SDLK_UP:
    case SDLK_w:
        mLoadoutCursor = (mLoadoutCursor - 1 + ROW_COUNT) % ROW_COUNT;
        mLoadoutMessage.clear();
        if (gClickEffect) Mix_PlayChannel(-1, gClickEffect, 0);
        break;
    case SDLK_DOWN:
    case SDLK_s:
        mLoadoutCursor = (mLoadoutCursor + 1) % ROW_COUNT;
        mLoadoutMessage.clear();
        if (gClickEffect) Mix_PlayChannel(-1, gClickEffect, 0);
        break;
    case SDLK_LEFT:
    case SDLK_a:
        cycleSelection(-1);
        break;
    case SDLK_RIGHT:
    case SDLK_d:
    case SDLK_RETURN:
    case SDLK_SPACE:
    case SDLK_z:
        cycleSelection(1);
        break;
    case SDLK_k:
    case SDLK_ESCAPE:
    case SDLK_x:
        mLoadoutMenuOpen = false;
        mLoadoutMessage.clear();
        meta.save();
        if (gClickEffect) Mix_PlayChannel(-1, gClickEffect, 0);
        break;
    default:
        break;
    }
}

void Home::Input(SDL_Event event)
{
    if (mPartyMenuOpen)
    {
        handlePartyMenuInput(event);
        return;
    }
    if (mLoadoutMenuOpen)
    {
        handleLoadoutMenuInput(event);
        return;
    }

    if (event.type == SDL_KEYDOWN)
    {
        switch (event.key.keysym.sym)
        {
        case SDLK_p:
            mPartyMenuOpen = true;
            mPartyMenuMessage.clear();
            mPartyCursor = 0;
            mPartyScroll = 0;
            if (gClickEffect) Mix_PlayChannel(-1, gClickEffect, 0);
            break;
        case SDLK_k:
            mLoadoutMenuOpen = true;
            mLoadoutMessage.clear();
            mLoadoutCursor = 0;
            if (gClickEffect) Mix_PlayChannel(-1, gClickEffect, 0);
            break;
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

void Home::renderOver3D()
{
    TextCache& text = TextCache::Instance();
    const SDL_Color gold = {255, 222, 105, 255}, white = {245, 248, 255, 255}, sub = {184, 202, 228, 255};
    const SDL_Color cyan = {140, 226, 255, 255}, green = {140, 250, 165, 255}, warn = {255, 128, 118, 255};
    const auto& meta = MetaSession::Instance();
    const Profile& profile = meta.getProfile();
    const auto& offers = meta.getOffers();
    const auto num = [](int _v) { return std::to_string(_v); };

    // 1. 救助隊の状態（上の帯）
    drawGlassPanel(gRenderer, {10, 10, SCREEN_WIDTH - 20, 62}, {120, 170, 235, 215}, 165);
    text.draw(gRenderer, "救助基地", 24, 24, gold, 28, true);
    text.draw(gRenderer, Profile::getRankName(profile.getRank()) + "ランク", 172, 19, cyan, 14, true);
    const int nextRank = std::max(1, profile.getNextRankThreshold());
    fillRect(gRenderer, 173, 43, 150, 8, {40, 46, 70, 255});
    fillRect(gRenderer, 173, 43, std::min(150, 150 * profile.getRankPoints() / nextRank), 8, {120, 220, 255, 255});
    text.draw(gRenderer, num(profile.getRankPoints()) + "/" + num(nextRank) + "pt", 330, 38, sub);
    text.draw(gRenderer, "リーダー Lv." + num(profile.getPlayerLevel()) + "  EXP " + num(profile.getPlayerExp()) + "/" + num(profile.getExpToNextLevel()), 430, 19, white);
    text.draw(gRenderer, "HP " + num(profile.getPlayerMaxHP()) + "  STR " + num(profile.getPlayerSTR()) + "  VIT " + num(profile.getPlayerVIT()), 430, 38, sub);
    int stored = 0;
    for (int i = 0; i < static_cast<int>(ITEM_TYPE_NUMBER); ++i)
    {
        stored += profile.getStorageCount(static_cast<ITEM_TYPE>(i));
    }
    text.draw(gRenderer, "倉庫 " + num(stored) + "個", 690, 19, green);
    text.draw(gRenderer, "クリア " + num(profile.getMissionsCleared()) + "回  失敗 " + num(profile.getMissionsFailed()) + "回", 690, 38, sub);
    text.draw(gRenderer, num(profile.getCoins()) + " ポケ", SCREEN_WIDTH - 24, 27, gold, 14, true, TextCache::RIGHT);

    // 2. 依頼ボード（右側）
    constexpr int BOARD_W = 420, CARD_H = 82;
    const int boardX = SCREEN_WIDTH - BOARD_W - 10, boardY = 82;
    drawGlassPanel(gRenderer, {boardX, boardY, BOARD_W, 40 + static_cast<int>(offers.size()) * (CARD_H + 6) + 6}, {214, 170, 104, 225}, 150);
    text.draw(gRenderer, "依頼ボード", boardX + 14, boardY + 12, gold, 14, true);
    text.draw(gRenderer, "[↑][↓]えらぶ", boardX + BOARD_W - 14, boardY + 12, sub, 14, false, TextCache::RIGHT);
    for (size_t i = 0; i < offers.size(); ++i)
    {
        const auto& offer = offers[i];
        const bool selected = i == meta.getSelectedIndex(), unlocked = meta.isMissionUnlocked(i);
        const int x = boardX + (selected ? 4 : 12), y = boardY + 38 + static_cast<int>(i) * (CARD_H + 6), w = BOARD_W - 20 - (selected ? 0 : 8);
        const SDL_Color border = selected ? (unlocked ? SDL_Color{255, 222, 110, 250} : SDL_Color{235, 110, 100, 240}) : SDL_Color{92, 116, 162, 170};
        drawGlassPanel(gRenderer, {x, y, w, CARD_H}, border, selected ? 215 : 135);
        const Uint8 alpha = unlocked ? 255 : 150;
        text.draw(gRenderer, num(static_cast<int>(i) + 1), x + 24, y + 14, selected ? gold : sub, 28, true, TextCache::CENTER, alpha);
        text.draw(gRenderer, offer.title, x + 48, y + 12, selected ? gold : white, 14, true, TextCache::LEFT, alpha);
        text.draw(gRenderer, offer.difficultyLabel, x + w - 14, y + 12, cyan, 14, false, TextCache::RIGHT, alpha);
        text.draw(gRenderer, "救助 " + num(offer.mission.getRescueTarget()) + "匹   全" + num(offer.mission.getFloorCount()) + "階   " + num(offer.mission.getTurnLimit()) + "ターン", x + 48, y + 34, sub, 14, false, TextCache::LEFT, alpha);
        text.draw(gRenderer, unlocked ? "報酬 " + num(offer.bonusMultiplierPercent) + "%" : "必要ランク: " + Profile::getRankName(offer.requiredRank), x + 48, y + 55, unlocked ? green : warn);
    }

    // 3. 同行する仲間
    const int partyY = boardY + 52 + static_cast<int>(offers.size()) * (CARD_H + 6);
    drawGlassPanel(gRenderer, {boardX, partyY, BOARD_W, 58}, {120, 190, 240, 200}, 150);
    const auto partners = profile.getActivePartners();
    text.draw(gRenderer, "同行 " + num(static_cast<int>(partners.size())) + "/" + num(MAX_PARTY_PARTNERS), boardX + 14, partyY + 9, cyan);
    text.draw(gRenderer, "なかま " + num(static_cast<int>(profile.getRoster().size())) + "体", boardX + BOARD_W - 14, partyY + 9, sub, 14, false, TextCache::RIGHT);
    std::string names;
    for (const auto& member : partners)
    {
        names += (names.empty() ? "" : "  /  ") + member.name + " Lv." + num(member.level);
    }
    text.draw(gRenderer, names.empty() ? "同行なし（リーダー単独）" : names, boardX + 14, partyY + 31, white);

    // 4. 操作の案内と出撃ボタン
    drawGlassPanel(gRenderer, {10, SCREEN_HEIGHT - 44, 520, 34}, {92, 116, 162, 170}, 150);
    text.draw(gRenderer, "[P]なかま編成  [K]わざ・特性  [Enter]出撃準備  [Esc]おわる", 24, SCREEN_HEIGHT - 36, sub);
    if (!mFeedbackMessage.empty())
    {
        text.draw(gRenderer, mFeedbackMessage, boardX + 14, SCREEN_HEIGHT - 52, warn, 14, true);
    }
    else
    {
        const int down = mDungeonButton.isPressed ? 3 : 0;
        const SDL_Rect button = {SCREEN_WIDTH - 270, SCREEN_HEIGHT - 66 + down, 260, 56};
        drawGlassPanel(gRenderer, button, gold, down > 0 ? 235 : 190);
        text.draw(gRenderer, "出撃準備へ", button.x + 104, button.y + 14, {255, 246, 214, 255}, 28, true, TextCache::CENTER);
        text.draw(gRenderer, "Enter", button.x + button.w - 14, button.y + 21, gold, 14, true, TextCache::RIGHT);
    }
}

void Home::Output()
{
    TTF_Font* bodyFont = mSmallFont ? mSmallFont : gFontN;
    TTF_Font* headFont = gFontB ? gFontB : gFontN;
    if (Renderer3D::Active())
    {
        renderOver3D();
        if (mPartyMenuOpen)
        {
            renderPartyMenu(bodyFont, headFont);
        }
        else if (mLoadoutMenuOpen)
        {
            renderLoadoutMenu(bodyFont, headFont);
        }
        return;
    }

    const auto& meta = MetaSession::Instance();
    const Profile& profile = meta.getProfile();
    const auto& offers = meta.getOffers();
    const size_t selectedIdx = meta.getSelectedIndex();

    if (gRenderer && mBgTexture.getTexture())
    {
        SDL_Rect bgRect = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
        SDL_RenderCopy(gRenderer, mBgTexture.getTexture(), nullptr, &bgRect);

        SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(gRenderer, 12, 16, 26, 65);
        SDL_RenderFillRect(gRenderer, &bgRect);
        SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_NONE);
    }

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
        SDL_SetRenderDrawColor(gRenderer, 20, 28, 44, 215);
        SDL_RenderFillRect(gRenderer, &statusBox);
        SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_NONE);
        SDL_SetRenderDrawColor(gRenderer, 115, 165, 230, 255);
        SDL_RenderDrawRect(gRenderer, &statusBox);

        int titleX = 36;
        if (mEmblemTexture.getTexture())
        {
            SDL_Rect embRect = {30, 20, 44, 44};
            SDL_RenderCopy(gRenderer, mEmblemTexture.getTexture(), nullptr, &embRect);
            titleX = 80;
        }
        renderText(gRenderer, headFont, "救助基地", titleX, 22, goldColor);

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

        renderText(gRenderer, bodyFont, "【操作ガイド】", 34, 160, goldColor);
        renderText(gRenderer, bodyFont, "↑ / ↓ : 依頼選択", 34, 192, whiteColor);
        renderText(gRenderer, bodyFont, "1 - 4 : 直接選択", 34, 220, whiteColor);
        renderText(gRenderer, bodyFont, "P     : なかま編成", 34, 248, cyanColor);
        renderText(gRenderer, bodyFont, "K     : わざ・特性", 34, 276, greenColor);
        renderText(gRenderer, bodyFont, "Enter : 任務開始", 34, 304, whiteColor);
        renderText(gRenderer, bodyFont, "Esc   : 終了(自動保存)", 34, 332, subColor);

        if (!mFeedbackMessage.empty())
        {
            renderText(gRenderer, bodyFont, mFeedbackMessage, 30, 364, warnColor);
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

        // 4. 出撃パーティー要約パネル（ボード下・ボタン左）
        SDL_Rect partyBox = {284, 584, 428, 64};
        SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(gRenderer, 22, 28, 42, 235);
        SDL_RenderFillRect(gRenderer, &partyBox);
        SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_NONE);
        SDL_SetRenderDrawColor(gRenderer, 90, 135, 200, 255);
        SDL_RenderDrawRect(gRenderer, &partyBox);

        const auto activePartners = profile.getActivePartners();
        const std::string partyHeader =
            "【同行パートナー " + std::to_string(activePartners.size()) + "/" + std::to_string(MAX_PARTY_PARTNERS) + "】" +
            "  ロスター:" + std::to_string(profile.getRoster().size()) + "体  ([P]編成)";
        renderText(gRenderer, bodyFont, partyHeader, partyBox.x + 12, partyBox.y + 6, cyanColor);

        std::string partnerNames = "同行なし（リーダー単独）";
        if (!activePartners.empty())
        {
            partnerNames.clear();
            for (size_t i = 0; i < activePartners.size(); ++i)
            {
                if (i > 0)
                {
                    partnerNames += "  /  ";
                }
                partnerNames += activePartners[i].name + "(Lv." + std::to_string(activePartners[i].level) + ")";
            }
        }
        renderText(gRenderer, bodyFont, partnerNames, partyBox.x + 12, partyBox.y + 34, whiteColor);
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

    if (mPartyMenuOpen)
    {
        renderPartyMenu(bodyFont, headFont);
    }
    else if (mLoadoutMenuOpen)
    {
        renderLoadoutMenu(bodyFont, headFont);
    }
}

void Home::renderLoadoutMenu(TTF_Font* _bodyFont, TTF_Font* _headFont) const
{
    if (!gRenderer || !_bodyFont)
    {
        return;
    }

    const Profile& profile = MetaSession::Instance().getProfile();

    SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(gRenderer, 0, 0, 0, 165);
    SDL_Rect dimRect = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
    SDL_RenderFillRect(gRenderer, &dimRect);

    SDL_Rect modal = {74, 62, SCREEN_WIDTH - 148, SCREEN_HEIGHT - 124};
    SDL_SetRenderDrawColor(gRenderer, 18, 26, 40, 246);
    SDL_RenderFillRect(gRenderer, &modal);
    SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(gRenderer, 120, 235, 165, 255);
    SDL_RenderDrawRect(gRenderer, &modal);

    const SDL_Color gold = {255, 215, 0, 255};
    const SDL_Color cyan = {130, 225, 255, 255};
    const SDL_Color white = {255, 255, 255, 255};
    const SDL_Color sub = {190, 205, 225, 255};
    const SDL_Color green = {120, 245, 155, 255};

    renderText(gRenderer, _headFont ? _headFont : _bodyFont,
        "【リーダー わざ・特性カスタム】 (全18わざ / 全12特性)", modal.x + 22, modal.y + 14, gold);

    // Row 0: 特性
    {
        const bool selected = (mLoadoutCursor == 0);
        const ABILITY_TYPE ab = profile.getPlayerAbility();
        SDL_Rect row = {modal.x + 22, modal.y + 62, modal.w - 44, 68};
        SDL_SetRenderDrawColor(gRenderer, selected ? 42 : 28, selected ? 74 : 36, selected ? 68 : 52, 255);
        SDL_RenderFillRect(gRenderer, &row);
        SDL_SetRenderDrawColor(gRenderer, selected ? 255 : 80, selected ? 215 : 115, selected ? 0 : 155, 255);
        SDL_RenderDrawRect(gRenderer, &row);

        const std::string header =
            std::string(selected ? "▶ " : "   ") +
            "特性 :  ◀ " + AbilitySystem::GetAbilityName(ab) + " ▶";
        renderText(gRenderer, _bodyFont, header, row.x + 14, row.y + 8, selected ? gold : green);
        renderText(gRenderer, _bodyFont, AbilitySystem::GetAbilityDescription(ab), row.x + 36, row.y + 38, sub);
    }

    // Rows 1..4: わざスロット 0..3
    for (int slot = 0; slot < SKILL_SLOT_COUNT; ++slot)
    {
        const bool selected = (mLoadoutCursor == slot + 1);
        const SKILL_ID sid = profile.getPlayerSkill(slot);
        const SkillData& data = SkillDatabase::Get(sid);

        SDL_Rect row = {modal.x + 22, modal.y + 142 + slot * 74, modal.w - 44, 66};
        SDL_SetRenderDrawColor(gRenderer, selected ? 42 : 28, selected ? 66 : 36, selected ? 108 : 52, 255);
        SDL_RenderFillRect(gRenderer, &row);
        SDL_SetRenderDrawColor(gRenderer, selected ? 255 : 80, selected ? 215 : 105, selected ? 0 : 145, 255);
        SDL_RenderDrawRect(gRenderer, &row);

        std::string powerStr = (data.powerMultiplier > 0.0)
            ? ("威力x" + std::to_string(static_cast<int>(data.powerMultiplier * 100)) + "%")
            : "補助・回復";
        const std::string title =
            std::string(selected ? "▶ " : "   ") +
            "わざ[" + std::to_string(slot + 1) + "] :  ◀ " + data.name + " ▶";
        const std::string metaStr =
            "[" + SkillDatabase::GetShapeLabel(data.shape, data.range) +
            " / " + powerStr + " / CD:" + std::to_string(data.cooldown) + "T]";

        renderText(gRenderer, _bodyFont, title, row.x + 14, row.y + 8, selected ? gold : white);
        renderText(gRenderer, _bodyFont, metaStr, row.x + 380, row.y + 8, cyan);
        renderText(gRenderer, _bodyFont, data.description, row.x + 36, row.y + 36, sub);
    }

    if (!mLoadoutMessage.empty())
    {
        renderText(gRenderer, _bodyFont, mLoadoutMessage, modal.x + 24, modal.y + modal.h - 62, gold);
    }
    renderText(gRenderer, _bodyFont,
        "[↑/↓]枠えらぶ   [←/→/Enter]わざ・特性変更   [K/Esc]保存して閉じる",
        modal.x + 24, modal.y + modal.h - 32, cyan);
}

void Home::renderPartyMenu(TTF_Font* _bodyFont, TTF_Font* _headFont) const
{
    if (!gRenderer || !_bodyFont)
    {
        return;
    }

    const Profile& profile = MetaSession::Instance().getProfile();
    const auto& roster = profile.getRoster();
    const auto activePartners = profile.getActivePartners();

    SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(gRenderer, 0, 0, 0, 160);
    SDL_Rect dimRect = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
    SDL_RenderFillRect(gRenderer, &dimRect);

    SDL_Rect modal = {90, 74, SCREEN_WIDTH - 180, SCREEN_HEIGHT - 148};
    SDL_SetRenderDrawColor(gRenderer, 18, 24, 38, 245);
    SDL_RenderFillRect(gRenderer, &modal);
    SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(gRenderer, 120, 185, 255, 255);
    SDL_RenderDrawRect(gRenderer, &modal);

    const SDL_Color gold = {255, 215, 0, 255};
    const SDL_Color cyan = {130, 225, 255, 255};
    const SDL_Color white = {255, 255, 255, 255};
    const SDL_Color sub = {185, 200, 220, 255};
    const SDL_Color green = {120, 240, 140, 255};

    renderText(gRenderer, _headFont ? _headFont : _bodyFont,
        "【仲間ロスター / パーティー編成】 (同行最大2体)", modal.x + 22, modal.y + 14, gold);

    std::string activeText = "現在の同行メンバー: ";
    if (activePartners.empty())
    {
        activeText += "なし";
    }
    else
    {
        for (size_t i = 0; i < activePartners.size(); ++i)
        {
            if (i > 0) activeText += " / ";
            activeText += activePartners[i].name + " Lv." + std::to_string(activePartners[i].level);
        }
    }
    renderText(gRenderer, _bodyFont, activeText, modal.x + 24, modal.y + 52, cyan);

    constexpr int MAX_ROWS = 7;
    const int total = static_cast<int>(roster.size());
    const int startIdx = std::clamp(mPartyScroll, 0, std::max(0, total - MAX_ROWS));
    const int endIdx = std::min(total, startIdx + MAX_ROWS);

    for (int i = startIdx; i < endIdx; ++i)
    {
        const int rowOffset = i - startIdx;
        const RosterMember& member = roster[i];
        const bool selected = (i == mPartyCursor);
        const bool isActive = profile.isActivePartner(static_cast<size_t>(i));

        SDL_Rect row = {modal.x + 22, modal.y + 88 + rowOffset * 52, modal.w - 44, 46};
        SDL_SetRenderDrawColor(gRenderer, selected ? 45 : 28, selected ? 68 : 35, selected ? 108 : 50, 255);
        SDL_RenderFillRect(gRenderer, &row);
        SDL_SetRenderDrawColor(gRenderer, selected ? 255 : 75, selected ? 215 : 100, selected ? 0 : 140, 255);
        SDL_RenderDrawRect(gRenderer, &row);

        const std::string badge = isActive ? "[同行]" : "[待機]";
        const SDL_Color badgeColor = isActive ? green : sub;
        renderText(gRenderer, _bodyFont, badge, row.x + 10, row.y + 12, badgeColor);

        const int hp = Partner::ComputeMaxHP(member.species, member.level);
        const int str = Partner::ComputeSTR(member.species, member.level);
        const int vit = Partner::ComputeVIT(member.species, member.level);
        const std::string infoLine =
            member.name + "  Lv." + std::to_string(member.level) +
            "  HP:" + std::to_string(hp) + " STR:" + std::to_string(str) + " VIT:" + std::to_string(vit);
        renderText(gRenderer, _bodyFont, infoLine, row.x + 88, row.y + 4, white);

        const std::string skillLine =
            "特性:" + AbilitySystem::GetAbilityName(member.ability) +
            "   わざ:" + SkillDatabase::Get(member.skill1).name +
            " / " + SkillDatabase::Get(member.skill2).name;
        renderText(gRenderer, _bodyFont, skillLine, row.x + 88, row.y + 24, sub);
    }

    if (!mPartyMenuMessage.empty())
    {
        renderText(gRenderer, _bodyFont, mPartyMenuMessage, modal.x + 24, modal.y + modal.h - 56, gold);
    }
    renderText(gRenderer, _bodyFont,
        "[↑/↓]選択   [Enter/Space]同行・待機切替   [P/Esc]保存して閉じる",
        modal.x + 24, modal.y + modal.h - 30, cyan);
}

void Home::PlayMusic()
{
}
