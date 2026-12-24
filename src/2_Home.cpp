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
    mEmblemTexture.loadFromFile(resource_path("keeper_emblem.png"));

    mBornSleepSpriteClips.resize(SLEEP_NUM, {0, 0, 0, 0});
    if (!mBornSleepTexture.loadFromFile(resource_path("keeper_sleeping.png")))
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
        mFeedbackMessage = "まだ 受けられない（" + Profile::getRankName(offer.requiredRank) + "の位から）";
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
                mPartyMenuMessage = "同行できる仲間は " + std::to_string(MAX_PARTY_PARTNERS) + "体までです！（だれかを待機にしてから選ぶ）";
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
    constexpr int ROW_COUNT = 1 + SKILL_SLOT_COUNT; // 0: 気質, 1..4: 灯技スロット

    auto cycleSelection = [&](int _delta) {
        if (mLoadoutCursor == 0)
        {
            const int total = static_cast<int>(ABILITY_TYPE_NUMBER) - 1; // ABILITY_EMBER_HEART .. last
            int idx = static_cast<int>(profile.getPlayerAbility()) - 1;
            if (idx < 0 || idx >= total) idx = 0;
            idx = (idx + _delta + total) % total;
            const auto nextAbility = static_cast<ABILITY_TYPE>(idx + 1);
            profile.setPlayerAbility(nextAbility);
            meta.save();
            mLoadoutMessage = "灯守の気質を「" + AbilitySystem::GetAbilityName(nextAbility) + "」に変更した！";
        }
        else
        {
            const int slot = mLoadoutCursor - 1;
            const int total = static_cast<int>(SKILL_ID_NUMBER) - 1; // SKILL_LANTERN_BASH .. last
            int idx = static_cast<int>(profile.getPlayerSkill(slot)) - 1;
            if (idx < 0 || idx >= total) idx = 0;
            // 位が足りずまだ覚えていない灯技は飛ばす
            do
            {
                idx = (idx + _delta + total) % total;
            } while (SkillDatabase::Get(static_cast<SKILL_ID>(idx + 1)).requiredRank > profile.getRank());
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
    if (mPanels.isOpen())
    {
        if (event.type == SDL_KEYDOWN)
        {
            mPanels.handleKey(event.key.keysym.sym);
        }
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
        case SDLK_b:
            mPanels.open(InnPanels::Page::SHOP);
            break;
        case SDLK_u:
            mPanels.open(InnPanels::Page::WORKSHOP);
            break;
        case SDLK_j:
            mPanels.open(InnPanels::Page::JOURNAL);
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
        case SDLK_5:
        case SDLK_6:
        case SDLK_7:
        case SDLK_8:
        case SDLK_9:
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

void Home::renderOverlay()
{
    TextCache& text = TextCache::Instance();
    const SDL_Color gold = {255, 222, 105, 255}, white = {245, 248, 255, 255}, sub = {184, 202, 228, 255};
    const SDL_Color cyan = {140, 226, 255, 255}, green = {140, 250, 165, 255}, warn = {255, 128, 118, 255};
    const auto& meta = MetaSession::Instance();
    const Profile& profile = meta.getProfile();
    const auto& offers = meta.getOffers();
    const auto num = [](int _v) { return std::to_string(_v); };

    // 1. 灯守隊の状態（上の帯）
    drawGlassPanel(gRenderer, {10, 10, SCREEN_WIDTH - 20, 62}, {120, 170, 235, 215}, 165);
    text.draw(gRenderer, "灯守の宿", 24, 24, gold, 28, true);
    text.draw(gRenderer, Profile::getRankName(profile.getRank()) + "の位", 172, 19, cyan, 14, true);
    const int nextRank = std::max(1, profile.getNextRankThreshold());
    fillRect(gRenderer, 173, 43, 150, 8, {40, 46, 70, 255});
    fillRect(gRenderer, 173, 43, std::min(150, 150 * profile.getRankPoints() / nextRank), 8, {120, 220, 255, 255});
    text.draw(gRenderer, num(profile.getRankPoints()) + "/" + num(nextRank) + "pt", 330, 38, sub);
    text.draw(gRenderer, "灯守 Lv." + num(profile.getPlayerLevel()) + "  EXP " + num(profile.getPlayerExp()) + "/" + num(profile.getExpToNextLevel()), 430, 19, white);
    text.draw(gRenderer, "HP " + num(profile.getPlayerMaxHP()) + "  STR " + num(profile.getPlayerSTR()) + "  VIT " + num(profile.getPlayerVIT()), 430, 38, sub);
    int stored = 0;
    for (int i = 0; i < static_cast<int>(ITEM_TYPE_NUMBER); ++i)
    {
        stored += profile.getStorageCount(static_cast<ITEM_TYPE>(i));
    }
    text.draw(gRenderer, "倉庫 " + num(stored) + "個", 690, 19, green);
    text.draw(gRenderer, "果たした依頼 " + num(profile.getMissionsCleared()) + "  失敗 " + num(profile.getMissionsFailed()), 690, 38, sub);
    text.draw(gRenderer, num(profile.getCoins()) + " ルク", SCREEN_WIDTH - 24, 27, gold, 14, true, TextCache::RIGHT);

    // 2. 依頼ボード（右側）
    constexpr int BOARD_W = 440, ROW_H = 30, VISIBLE = 7, BOARD_H = 36 + VISIBLE * ROW_H + 8;
    const int boardX = SCREEN_WIDTH - BOARD_W - 10, boardY = 82;
    const int total = static_cast<int>(offers.size()), selectedIndex = static_cast<int>(meta.getSelectedIndex());
    const int first = std::clamp(selectedIndex - VISIBLE / 2, 0, std::max(0, total - VISIBLE));
    drawGlassPanel(gRenderer, {boardX, boardY, BOARD_W, BOARD_H}, {214, 170, 104, 225}, 165);
    text.draw(gRenderer, "依頼ボード", boardX + 14, boardY + 11, gold, 14, true);
    text.draw(gRenderer, "[↑][↓]えらぶ  " + num(selectedIndex + 1) + "/" + num(total), boardX + BOARD_W - 14, boardY + 11, sub, 14, false, TextCache::RIGHT);
    for (int i = first; i < std::min(total, first + VISIBLE); ++i)
    {
        const auto& offer = offers[i];
        const bool selected = i == selectedIndex, unlocked = meta.isMissionUnlocked(static_cast<size_t>(i));
        const int y = boardY + 34 + (i - first) * ROW_H;
        if (selected)
        {
            drawGlassPanel(gRenderer, {boardX + 6, y, BOARD_W - 18, ROW_H - 2}, unlocked ? SDL_Color{255, 222, 110, 250} : SDL_Color{235, 110, 100, 240}, 205);
        }
        const Uint8 alpha = unlocked ? 255 : 140;
        text.draw(gRenderer, num(i + 1), boardX + 36, y + 7, selected ? gold : sub, 14, true, TextCache::RIGHT, alpha);
        text.draw(gRenderer, offer.title, boardX + 48, y + 7, selected ? gold : white, 14, selected, TextCache::LEFT, alpha);
        if (profile.getMissionClearCount(static_cast<size_t>(i)) > 0)
        {
            text.draw(gRenderer, "済", boardX + BOARD_W - 116, y + 7, green, 14, false, TextCache::RIGHT);
        }
        text.draw(gRenderer, unlocked ? offer.difficultyLabel : Profile::getRankName(offer.requiredRank) + "の位〜", boardX + BOARD_W - 22, y + 7, unlocked ? cyan : warn, 14, false, TextCache::RIGHT);
    }
    if (total > VISIBLE)
    {
        const int track = VISIBLE * ROW_H - 4, bar = track * VISIBLE / total;
        fillRect(gRenderer, boardX + BOARD_W - 9, boardY + 34, 3, track, {40, 50, 80, 200});
        fillRect(gRenderer, boardX + BOARD_W - 9, boardY + 34 + (track - bar) * first / (total - VISIBLE), 3, bar, {230, 190, 120, 240});
    }

    // 3. えらんだ依頼の手紙と条件
    const auto& offer = meta.getSelectedOffer();
    const int letterY = boardY + BOARD_H + 6, letterH = 180;
    drawGlassPanel(gRenderer, {boardX, letterY, BOARD_W, letterH}, {214, 170, 104, 200}, 165);
    text.draw(gRenderer, offer.client + "より", boardX + 14, letterY + 11, cyan, 14, true);
    text.drawWrapped(gRenderer, offer.story, boardX + 14, letterY + 34, white, 14, BOARD_W - 28, 21);
    const auto& traits = offer.mission.getTraits();
    const std::string goal = traits.endless
        ? "行けるところまで   最深記録 " + num(profile.getBestDepth()) + "階"
        : "迷い子 " + num(offer.mission.getRescueTarget()) + "人   全" + num(offer.mission.getFloorCount()) + "階   " + num(offer.mission.getTurnLimit()) + "ターン";
    text.draw(gRenderer, goal, boardX + 14, letterY + letterH - 48, sub);
    text.draw(gRenderer, "報酬 " + num(offer.bonusMultiplierPercent) + "%", boardX + 14, letterY + letterH - 25, green);
    text.draw(gRenderer, traits.bossRush ? "主が つづけて現れる" : traits.boss != ENEMY_TYPE_NUMBER ? "主の気配がある" : "", boardX + BOARD_W - 14, letterY + letterH - 25, warn, 14, false, TextCache::RIGHT);

    // 4. 同行する仲間
    const int partyY = letterY + letterH + 6;
    drawGlassPanel(gRenderer, {boardX, partyY, BOARD_W, 56}, {120, 190, 240, 200}, 165);
    const auto partners = profile.getActivePartners();
    text.draw(gRenderer, "同行 " + num(static_cast<int>(partners.size())) + "/" + num(MAX_PARTY_PARTNERS), boardX + 14, partyY + 9, cyan);
    text.draw(gRenderer, "なかま " + num(static_cast<int>(profile.getRoster().size())) + "体", boardX + BOARD_W - 14, partyY + 9, sub, 14, false, TextCache::RIGHT);
    std::string names;
    for (const auto& member : partners)
    {
        names += (names.empty() ? "" : "  ") + member.name + " Lv." + num(member.level);
    }
    text.draw(gRenderer, names.empty() ? "同行なし（ひとり旅）" : names, boardX + 14, partyY + 31, white);

    // 5. 操作の案内と出撃ボタン
    drawGlassPanel(gRenderer, {10, SCREEN_HEIGHT - 64, 500, 54}, {92, 116, 162, 170}, 165);
    text.draw(gRenderer, "[P]なかま編成  [K]灯技・気質  [Esc]おわる", 24, SCREEN_HEIGHT - 57, sub);
    text.draw(gRenderer, "[B]よろず屋  [U]灯火の工房  [J]灯守の手帳", 24, SCREEN_HEIGHT - 34, gold);
    if (!mFeedbackMessage.empty())
    {
        text.draw(gRenderer, mFeedbackMessage, boardX + 14, SCREEN_HEIGHT - 46, warn, 14, true);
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

void Home::renderMenus()
{
    TTF_Font* bodyFont = mSmallFont ? mSmallFont : gFontN;
    TTF_Font* headFont = gFontB ? gFontB : gFontN;
    if (mPartyMenuOpen)
    {
        renderPartyMenu(bodyFont, headFont);
    }
    else if (mLoadoutMenuOpen)
    {
        renderLoadoutMenu(bodyFont, headFont);
    }
    else
    {
        mPanels.render(gRenderer);
    }
}

void Home::Output()
{
    // 3D表示のときは、景色はすでに描かれている
    if (!Renderer3D::Active() && gRenderer)
    {
        if (mBgTexture.getTexture())
        {
            const SDL_Rect bgRect = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
            SDL_RenderCopy(gRenderer, mBgTexture.getTexture(), nullptr, &bgRect);
            fillRect(gRenderer, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {12, 16, 26, 65});
        }

        mAnimFrame++;
        if (mAnimFrame >= SLEEP_NUM * FPS / SLEEP_SPEED)
        {
            mAnimFrame = 0;
        }
        const int spriteIndex = mAnimFrame * SLEEP_SPEED / FPS;
        if (mBornSleepTexture.getTexture() && !mBornSleepSpriteClips.empty())
        {
            const SDL_Rect renderQuad = {mBornSleepBox.x, mBornSleepBox.y - 60, SLEEP_W, SLEEP_H};
            SDL_RenderCopy(gRenderer, mBornSleepTexture.getTexture(), &mBornSleepSpriteClips[spriteIndex], &renderQuad);
        }
        if (mEmblemTexture.getTexture())
        {
            const SDL_Rect emblemRect = {24, 84, 72, 72};
            SDL_RenderCopy(gRenderer, mEmblemTexture.getTexture(), nullptr, &emblemRect);
        }
    }

    renderOverlay();
    renderMenus();
}

void Home::renderLoadoutMenu(TTF_Font* _bodyFont, TTF_Font* _headFont) const
{
    if (!gRenderer || !_bodyFont)
    {
        return;
    }

    const Profile& profile = MetaSession::Instance().getProfile();
    int learned = 0;
    for (int i = 1; i < static_cast<int>(SKILL_ID_NUMBER); ++i)
    {
        learned += SkillDatabase::Get(static_cast<SKILL_ID>(i)).requiredRank <= profile.getRank() ? 1 : 0;
    }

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
        "【灯技と気質】  覚えた灯技 " + std::to_string(learned) + " / " + std::to_string(static_cast<int>(SKILL_ID_NUMBER) - 1), modal.x + 22, modal.y + 14, gold);

    // Row 0: 気質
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
            "気質 :  ◀ " + AbilitySystem::GetAbilityName(ab) + " ▶";
        renderText(gRenderer, _bodyFont, header, row.x + 14, row.y + 8, selected ? gold : green);
        renderText(gRenderer, _bodyFont, AbilitySystem::GetAbilityDescription(ab), row.x + 36, row.y + 38, sub);
    }

    // Rows 1..4: 灯技スロット 0..3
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
            "灯技[" + std::to_string(slot + 1) + "] :  ◀ " + data.name + " ▶";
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
        "[↑/↓]枠えらぶ   [←/→/Enter]灯技・気質変更   [K/Esc]保存して閉じる",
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
        "【仲間の編成】  同行は " + std::to_string(MAX_PARTY_PARTNERS) + "体まで", modal.x + 22, modal.y + 14, gold);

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
            "気質:" + AbilitySystem::GetAbilityName(member.ability) +
            "   灯技:" + SkillDatabase::Get(member.skill1).name +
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
