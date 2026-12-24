#include "UI/InnPanels.h"

#include <algorithm>

#include "Core/AudioSystem.h"
#include "Gameplay/Skills/AbilitySystem.h"
#include "Gameplay/Skills/Skill.h"
#include "GenerateDungeon/Const.h"
#include "GenerateDungeon/Enemy.h"
#include "GenerateDungeon/Item.h"
#include "GenerateDungeon/Partner.h"
#include "Meta/MetaSession.h"
#include "UI/TextCache.h"

namespace
{
constexpr SDL_Rect PANEL = {70, 56, SCREEN_WIDTH - 140, SCREEN_HEIGHT - 112};
constexpr int LIST_X = PANEL.x + 18;
constexpr int LIST_W = 420;
constexpr int LIST_Y = PANEL.y + 84;
constexpr int DETAIL_X = LIST_X + LIST_W + 14;
constexpr int DETAIL_W = PANEL.x + PANEL.w - 18 - DETAIL_X;
constexpr int ROW_H = 38;
constexpr int VISIBLE_ROWS = 10;
constexpr int BODY_H = ROW_H * VISIBLE_ROWS;

constexpr SDL_Color GOLD = {255, 222, 105, 255};
constexpr SDL_Color WHITE = {245, 248, 255, 255};
constexpr SDL_Color SUB = {184, 202, 228, 255};
constexpr SDL_Color DIM = {120, 132, 160, 255};
constexpr SDL_Color CYAN = {140, 226, 255, 255};
constexpr SDL_Color GREEN = {140, 250, 165, 255};
constexpr SDL_Color WARN = {255, 128, 118, 255};

void playSound(const char* _name)
{
    AudioSystem::Instance().Play(_name);
}

std::string num(int _value)
{
    return std::to_string(_value);
}

void drawFrame(SDL_Renderer* _renderer, const std::string& _title, SDL_Color _accent)
{
    fillRect(_renderer, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {4, 6, 14, 150});
    drawGlassPanel(_renderer, PANEL, _accent, 240);
    TextCache::Instance().draw(_renderer, _title, PANEL.x + 20, PANEL.y + 14, GOLD, 28, true);
}

/// @brief 一覧の1行の下地を描き、文字を置く高さを返す
int drawRow(SDL_Renderer* _renderer, int _offset, bool _selected)
{
    const int y = LIST_Y + _offset * ROW_H;
    drawGlassPanel(_renderer, {LIST_X, y, LIST_W, ROW_H - 4}, _selected ? SDL_Color{255, 222, 110, 250} : SDL_Color{84, 106, 150, 150}, _selected ? 225 : 120);
    if (_selected)
    {
        fillRect(_renderer, LIST_X + 6, y + 8, 4, ROW_H - 20, GOLD);
    }
    return y + 9;
}

void drawScrollBar(SDL_Renderer* _renderer, int _scroll, int _total)
{
    if (_total <= VISIBLE_ROWS)
    {
        return;
    }
    const int bar = std::max(18, BODY_H * VISIBLE_ROWS / _total);
    fillRect(_renderer, LIST_X + LIST_W + 4, LIST_Y, 4, BODY_H - 4, {40, 50, 80, 200});
    fillRect(_renderer, LIST_X + LIST_W + 4, LIST_Y + (BODY_H - 4 - bar) * _scroll / (_total - VISIBLE_ROWS), 4, bar, {140, 180, 240, 230});
}

/// @brief 右側の説明欄の下地
void drawDetail(SDL_Renderer* _renderer)
{
    drawGlassPanel(_renderer, {DETAIL_X, LIST_Y, DETAIL_W, BODY_H - 4}, {110, 140, 196, 190}, 150);
}
} // namespace

void InnPanels::open(Page _page)
{
    mPage = _page;
    mCursor = 0;
    mScroll = 0;
    mCount = 1;
    mMessage.clear();
    playSound("ui_open");
}

void InnPanels::close()
{
    mPage = Page::NONE;
    playSound("ui_cancel");
}

int InnPanels::rowCount() const
{
    switch (mPage)
    {
    case Page::SHOP:
        return static_cast<int>(Profile::getShopItems(MetaSession::Instance().getProfile().getRank()).size());
    case Page::WORKSHOP:
        return static_cast<int>(UPGRADE_TYPE_NUMBER);
    case Page::JOURNAL:
        switch (mTab)
        {
        case TAB_SHADOW: return static_cast<int>(ENEMY_TYPE_NUMBER);
        case TAB_PARTNER: return static_cast<int>(PARTNER_SPECIES_COUNT);
        case TAB_SKILL: return static_cast<int>(SKILL_ID_NUMBER) - 1;
        default: return static_cast<int>(MetaSession::Instance().getOffers().size());
        }
    default:
        return 0;
    }
}

void InnPanels::moveCursor(int _delta)
{
    const int total = rowCount();
    if (total <= 0)
    {
        return;
    }
    mCursor = (mCursor + _delta + total) % total;
    mScroll = std::clamp(mScroll, mCursor - VISIBLE_ROWS + 1, mCursor);
    mScroll = std::clamp(mScroll, 0, std::max(0, total - VISIBLE_ROWS));
    mCount = 1;
    mMessage.clear();
    playSound("ui_cursor");
}

void InnPanels::buySelectedItem()
{
    MetaSession& meta = MetaSession::Instance();
    Profile& profile = meta.getProfile();
    const std::vector<ITEM_TYPE> goods = Profile::getShopItems(profile.getRank());
    if (mCursor >= static_cast<int>(goods.size()))
    {
        return;
    }
    const ITEM_TYPE type = goods[mCursor];
    mMessageGood = profile.buyItem(type, mCount);
    if (mMessageGood)
    {
        meta.save();
        mMessage = Item::getNameForType(type) + "を " + num(mCount) + "個 買って、倉庫に入れた。";
    }
    else
    {
        mMessage = "ルクが 足りない……";
    }
    playSound(mMessageGood ? "ui_buy" : "ui_denied");
}

void InnPanels::buySelectedUpgrade()
{
    MetaSession& meta = MetaSession::Instance();
    Profile& profile = meta.getProfile();
    const UPGRADE_TYPE type = static_cast<UPGRADE_TYPE>(mCursor);
    const bool maxed = profile.getUpgradeLevel(type) >= Profile::getUpgradeMaxLevel(type);
    mMessageGood = !maxed && profile.buyUpgrade(type);
    if (mMessageGood)
    {
        meta.save();
        mMessage = Profile::getUpgradeName(type) + "が " + num(profile.getUpgradeLevel(type)) + "段目になった！";
    }
    else
    {
        mMessage = maxed ? "これ以上は 鍛えられない。" : "ルクが 足りない……";
    }
    playSound(mMessageGood ? "ui_upgrade" : "ui_denied");
}

void InnPanels::handleKey(SDL_Keycode _key)
{
    switch (_key)
    {
    case SDLK_UP:
    case SDLK_w:
        moveCursor(-1);
        break;
    case SDLK_DOWN:
    case SDLK_s:
        moveCursor(1);
        break;
    case SDLK_LEFT:
    case SDLK_a:
    case SDLK_RIGHT:
    case SDLK_d:
    {
        const int delta = (_key == SDLK_LEFT || _key == SDLK_a) ? -1 : 1;
        if (mPage == Page::SHOP)
        {
            mCount = (mCount - 1 + delta + 9) % 9 + 1;
            playSound("ui_cursor");
        }
        else if (mPage == Page::JOURNAL)
        {
            mTab = (mTab + delta + TAB_NUMBER) % TAB_NUMBER;
            mCursor = 0;
            mScroll = 0;
            playSound("ui_cursor");
        }
        break;
    }
    case SDLK_RETURN:
    case SDLK_SPACE:
    case SDLK_z:
        if (mPage == Page::SHOP)
        {
            buySelectedItem();
        }
        else if (mPage == Page::WORKSHOP)
        {
            buySelectedUpgrade();
        }
        break;
    case SDLK_ESCAPE:
    case SDLK_x:
        close();
        break;
    case SDLK_b:
        mPage == Page::SHOP ? close() : open(Page::SHOP);
        break;
    case SDLK_u:
        mPage == Page::WORKSHOP ? close() : open(Page::WORKSHOP);
        break;
    case SDLK_j:
        mPage == Page::JOURNAL ? close() : open(Page::JOURNAL);
        break;
    default:
        break;
    }
}

void InnPanels::render(SDL_Renderer* _renderer) const
{
    if (_renderer == nullptr)
    {
        return;
    }
    switch (mPage)
    {
    case Page::SHOP: renderShop(_renderer); break;
    case Page::WORKSHOP: renderWorkshop(_renderer); break;
    case Page::JOURNAL: renderJournal(_renderer); break;
    default: break;
    }
}

void InnPanels::renderFooter(SDL_Renderer* _renderer, const std::string& _help) const
{
    TextCache& text = TextCache::Instance();
    const int y = PANEL.y + PANEL.h - 66;
    if (!mMessage.empty())
    {
        text.draw(_renderer, mMessage, PANEL.x + 22, y, mMessageGood ? GREEN : WARN, 14, true);
    }
    text.draw(_renderer, _help, PANEL.x + 22, y + 30, SUB);
    if (mPage != Page::JOURNAL)
    {
        text.draw(_renderer, num(MetaSession::Instance().getProfile().getCoins()) + " ルク", PANEL.x + PANEL.w - 22, PANEL.y + 24, GOLD, 14, true, TextCache::RIGHT);
    }
}

void InnPanels::renderShop(SDL_Renderer* _renderer) const
{
    TextCache& text = TextCache::Instance();
    const Profile& profile = MetaSession::Instance().getProfile();
    const std::vector<ITEM_TYPE> goods = Profile::getShopItems(profile.getRank());
    drawFrame(_renderer, "よろず屋", {232, 176, 104, 235});
    text.draw(_renderer, "「いらっしゃい。位が上がったら、棚の奥のものも 出してあげよう」", LIST_X + 2, PANEL.y + 56, SUB);

    const int total = static_cast<int>(goods.size());
    for (int i = mScroll; i < std::min(total, mScroll + VISIBLE_ROWS); ++i)
    {
        const ITEM_TYPE type = goods[i];
        const int price = Item::getPriceForType(type);
        const int y = drawRow(_renderer, i - mScroll, i == mCursor);
        fillRect(_renderer, LIST_X + 18, y + 1, 12, 12, Item::getColorForType(type));
        text.draw(_renderer, Item::getNameForType(type), LIST_X + 40, y, i == mCursor ? GOLD : WHITE, 14, i == mCursor);
        text.draw(_renderer, "倉庫 " + num(profile.getStorageCount(type)), LIST_X + 296, y, SUB, 14, false, TextCache::RIGHT);
        text.draw(_renderer, num(price) + " ルク", LIST_X + LIST_W - 14, y, price <= profile.getCoins() ? GOLD : WARN, 14, false, TextCache::RIGHT);
    }
    drawScrollBar(_renderer, mScroll, total);

    drawDetail(_renderer);
    if (mCursor < total)
    {
        const ITEM_TYPE type = goods[mCursor];
        const int cost = Item::getPriceForType(type) * mCount;
        fillRect(_renderer, DETAIL_X + 18, LIST_Y + 22, 24, 24, Item::getColorForType(type));
        text.draw(_renderer, Item::getNameForType(type), DETAIL_X + 56, LIST_Y + 18, WHITE, 28, true);
        text.drawWrapped(_renderer, Item::getDescriptionForType(type), DETAIL_X + 18, LIST_Y + 70, SUB, 14, DETAIL_W - 36, 24);
        text.draw(_renderer, "買う数", DETAIL_X + 18, LIST_Y + 226, SUB);
        text.draw(_renderer, "◀ " + num(mCount) + " ▶", DETAIL_X + DETAIL_W - 18, LIST_Y + 220, CYAN, 28, true, TextCache::RIGHT);
        text.draw(_renderer, "お代", DETAIL_X + 18, LIST_Y + 272, SUB);
        text.draw(_renderer, num(cost) + " ルク", DETAIL_X + DETAIL_W - 18, LIST_Y + 266, cost <= profile.getCoins() ? GOLD : WARN, 28, true, TextCache::RIGHT);
    }
    renderFooter(_renderer, "[↑][↓]えらぶ  [←][→]数  [Enter]買う  [B][Esc]店を出る");
}

void InnPanels::renderWorkshop(SDL_Renderer* _renderer) const
{
    TextCache& text = TextCache::Instance();
    const Profile& profile = MetaSession::Instance().getProfile();
    drawFrame(_renderer, "灯火の工房", {240, 132, 92, 235});
    text.draw(_renderer, "「旅の道具は 命綱だ。ルクさえあれば、いくらでも打ち直してやる」", LIST_X + 2, PANEL.y + 56, SUB);

    for (int i = 0; i < static_cast<int>(UPGRADE_TYPE_NUMBER); ++i)
    {
        const UPGRADE_TYPE type = static_cast<UPGRADE_TYPE>(i);
        const int level = profile.getUpgradeLevel(type), maxLevel = Profile::getUpgradeMaxLevel(type);
        const int y = drawRow(_renderer, i, i == mCursor);
        text.draw(_renderer, Profile::getUpgradeName(type), LIST_X + 22, y, i == mCursor ? GOLD : WHITE, 14, i == mCursor);
        for (int k = 0; k < maxLevel; ++k)
        {
            fillRect(_renderer, LIST_X + 176 + k * 13, y + 2, 9, 10, k < level ? SDL_Color{255, 176, 72, 255} : SDL_Color{52, 60, 92, 255});
        }
        const int cost = profile.getUpgradeCost(type);
        text.draw(_renderer, level >= maxLevel ? "仕上がり" : num(cost) + " ルク", LIST_X + LIST_W - 14, y,
            level >= maxLevel ? GREEN : cost <= profile.getCoins() ? GOLD : WARN, 14, false, TextCache::RIGHT);
    }

    drawDetail(_renderer);
    const UPGRADE_TYPE type = static_cast<UPGRADE_TYPE>(mCursor);
    text.draw(_renderer, Profile::getUpgradeName(type), DETAIL_X + 18, LIST_Y + 18, WHITE, 28, true);
    text.draw(_renderer, num(profile.getUpgradeLevel(type)) + " / " + num(Profile::getUpgradeMaxLevel(type)) + " 段", DETAIL_X + 18, LIST_Y + 58, CYAN);
    text.drawWrapped(_renderer, Profile::getUpgradeDescription(type), DETAIL_X + 18, LIST_Y + 88, SUB, 14, DETAIL_W - 36, 24);
    const std::pair<const char*, std::string> now[] = {
        {"最大HP", num(profile.getPlayerMaxHP())}, {"攻撃 STR", num(profile.getPlayerSTR())}, {"守り VIT", num(profile.getPlayerVIT())},
        {"ランタンの油", num(profile.getMaxOil())}, {"かばん", num(profile.getBagCapacity()) + "個"}, {"仲間の力", "+" + num(profile.getBondPercent()) + "%"}};
    for (int i = 0; i < 6; ++i)
    {
        const int y = LIST_Y + 200 + i * 26;
        text.draw(_renderer, now[i].first, DETAIL_X + 18, y, i == mCursor ? GOLD : SUB);
        text.draw(_renderer, now[i].second, DETAIL_X + DETAIL_W - 18, y, i == mCursor ? GOLD : WHITE, 14, false, TextCache::RIGHT);
    }
    renderFooter(_renderer, "[↑][↓]えらぶ  [Enter]打ち直す  [U][Esc]工房を出る");
}

void InnPanels::renderJournal(SDL_Renderer* _renderer) const
{
    TextCache& text = TextCache::Instance();
    const MetaSession& meta = MetaSession::Instance();
    const Profile& profile = meta.getProfile();
    drawFrame(_renderer, "灯守の手帳", {150, 176, 250, 235});
    static const char* TABS[TAB_NUMBER] = {"影", "仲間", "灯技", "手紙"};
    for (int i = 0; i < TAB_NUMBER; ++i)
    {
        const bool on = i == mTab;
        drawGlassPanel(_renderer, {LIST_X + i * 92, PANEL.y + 48, 86, 28}, on ? GOLD : SDL_Color{84, 106, 150, 170}, on ? 230 : 120);
        text.draw(_renderer, TABS[i], LIST_X + i * 92 + 43, PANEL.y + 54, on ? GOLD : SUB, 14, on, TextCache::CENTER);
    }

    const auto inRoster = [&](PARTNER_SPECIES _species) { return meta.isSpeciesOnRoster(_species); };
    const auto& offers = meta.getOffers();
    const int total = rowCount();
    int known = 0;
    for (int i = 0; i < total; ++i)
    {
        std::string name, right;
        bool open = false;
        SDL_Color rightColor = SUB;
        if (mTab == TAB_SHADOW)
        {
            const EnemySpec& spec = Enemy::GetSpec(static_cast<ENEMY_TYPE>(i));
            const int count = profile.getEnemyDefeatCount(spec.type);
            open = count > 0;
            name = spec.name;
            right = open ? "鎮めた数 " + num(count) : "";
            if (Enemy::IsBossType(spec.type)) { rightColor = WARN; }
        }
        else if (mTab == TAB_PARTNER)
        {
            const PartnerSpeciesInfo& info = Partner::GetSpeciesInfo(static_cast<PARTNER_SPECIES>(i));
            open = inRoster(info.species);
            name = info.kind + "の " + info.name;
            right = open ? "宿にいる" : "";
            rightColor = GREEN;
        }
        else if (mTab == TAB_SKILL)
        {
            const SkillData& skill = SkillDatabase::Get(static_cast<SKILL_ID>(i + 1));
            open = profile.getRank() >= skill.requiredRank;
            name = skill.name;
            right = open ? "" : Profile::getRankName(skill.requiredRank) + "の位で 覚える";
            rightColor = DIM;
        }
        else
        {
            const int cleared = profile.getMissionClearCount(static_cast<size_t>(i));
            open = cleared > 0 || (offers[i].mission.isEndless() && profile.getBestDepth() > 0);
            name = offers[i].title;
            right = offers[i].mission.isEndless() ? (open ? "最深 " + num(profile.getBestDepth()) + "階" : "") : (open ? "果たした数 " + num(cleared) : "");
        }
        known += open ? 1 : 0;
        if (i < mScroll || i >= mScroll + VISIBLE_ROWS)
        {
            continue;
        }
        const bool selected = i == mCursor;
        const int y = drawRow(_renderer, i - mScroll, selected);
        text.draw(_renderer, num(i + 1), LIST_X + 34, y, DIM, 14, false, TextCache::RIGHT);
        text.draw(_renderer, open || mTab == TAB_SKILL ? name : "？？？？", LIST_X + 48, y, !open ? DIM : selected ? GOLD : WHITE, 14, selected);
        text.draw(_renderer, right, LIST_X + LIST_W - 14, y, rightColor, 14, false, TextCache::RIGHT);
    }
    drawScrollBar(_renderer, mScroll, total);
    text.draw(_renderer, num(known) + " / " + num(total), PANEL.x + PANEL.w - 22, PANEL.y + 54, CYAN, 14, true, TextCache::RIGHT);

    drawDetail(_renderer);
    const int x = DETAIL_X + 18, w = DETAIL_W - 36, right = DETAIL_X + DETAIL_W - 18;
    const auto unknown = [&](const std::string& _hint) {
        text.draw(_renderer, "？？？？", x, LIST_Y + 18, DIM, 28, true);
        text.drawWrapped(_renderer, _hint, x, LIST_Y + 66, SUB, 14, w, 24);
    };
    const auto line = [&](int _row, const std::string& _label, const std::string& _value) {
        text.draw(_renderer, _label, x, LIST_Y + 218 + _row * 26, SUB);
        text.draw(_renderer, _value, right, LIST_Y + 218 + _row * 26, WHITE, 14, false, TextCache::RIGHT);
    };
    const auto skillPair = [](SKILL_ID _a, SKILL_ID _b) {
        std::string s = _a != SKILL_NONE ? SkillDatabase::Get(_a).name : "なし";
        return _b != SKILL_NONE ? s + " / " + SkillDatabase::Get(_b).name : s;
    };
    if (mTab == TAB_SHADOW)
    {
        const EnemySpec& spec = Enemy::GetSpec(static_cast<ENEMY_TYPE>(mCursor));
        if (profile.getEnemyDefeatCount(spec.type) <= 0)
        {
            unknown(Enemy::IsBossType(spec.type) ? "土地の いちばん深くに ひそむという、大きな影。鎮めると、その姿が ここに記される。" : "まだ 出会っていない影。鎮めると、その姿が ここに記される。");
        }
        else
        {
            text.draw(_renderer, spec.name, x, LIST_Y + 18, Enemy::IsBossType(spec.type) ? WARN : WHITE, 28, true);
            text.drawWrapped(_renderer, spec.note, x, LIST_Y + 66, SUB, 14, w, 24);
            line(0, "HP", num(spec.hp));
            line(1, "攻撃 / 守り", num(spec.str) + " / " + num(spec.vit));
            line(2, "気質", spec.ability != ABILITY_NONE ? AbilitySystem::GetAbilityName(spec.ability) : "なし");
            line(3, "灯技", skillPair(spec.skill1, spec.skill2));
            if (!spec.chargeName.empty()) { line(4, "大技", spec.chargeName); }
        }
    }
    else if (mTab == TAB_PARTNER)
    {
        const PartnerSpeciesInfo& info = Partner::GetSpeciesInfo(static_cast<PARTNER_SPECIES>(mCursor));
        if (!inRoster(info.species))
        {
            unknown("まだ 宿に来ていない仲間。迷い子として 助けるか、影を鎮めたときに 縁が結ばれることがある。");
        }
        else
        {
            text.draw(_renderer, info.name, x, LIST_Y + 18, WHITE, 28, true);
            text.draw(_renderer, info.kind, right, LIST_Y + 28, CYAN, 14, false, TextCache::RIGHT);
            text.drawWrapped(_renderer, info.note, x, LIST_Y + 66, SUB, 14, w, 24);
            line(0, "HP", num(info.baseHP));
            line(1, "攻撃 / 守り", num(info.baseSTR) + " / " + num(info.baseVIT));
            line(2, "気質", AbilitySystem::GetAbilityName(info.ability));
            line(3, "灯技", skillPair(info.skill1, info.skill2));
        }
    }
    else if (mTab == TAB_SKILL)
    {
        const SkillData& skill = SkillDatabase::Get(static_cast<SKILL_ID>(mCursor + 1));
        text.draw(_renderer, skill.name, x, LIST_Y + 18, profile.getRank() >= skill.requiredRank ? WHITE : DIM, 28, true);
        text.drawWrapped(_renderer, skill.description, x, LIST_Y + 66, SUB, 14, w, 24);
        line(0, "届くところ", SkillDatabase::GetShapeLabel(skill.shape, skill.range));
        line(1, "威力", skill.powerMultiplier > 0.0 ? num(static_cast<int>(skill.powerMultiplier * 100.0 + 0.5)) + "%" : "補助・回復");
        line(2, "使ったあとの間", num(skill.cooldown) + "ターン");
        line(3, "覚える位", Profile::getRankName(skill.requiredRank));
    }
    else
    {
        const MissionOffer& offer = offers[mCursor];
        const bool done = profile.getMissionClearCount(static_cast<size_t>(mCursor)) > 0;
        text.draw(_renderer, offer.client + "より", x, LIST_Y + 20, CYAN, 14, true);
        const int lines = text.drawWrapped(_renderer, offer.story, x, LIST_Y + 50, WHITE, 14, w, 24);
        const int y = LIST_Y + 50 + lines * 24 + 14;
        fillRect(_renderer, x, y, w, 1, {120, 150, 210, 160});
        text.drawWrapped(_renderer, done || (offer.mission.isEndless() && profile.getBestDepth() > 0) ? offer.clearText : "（依頼を果たすと、返事が届く）", x, y + 14, done ? GREEN : DIM, 14, w, 24);
    }
    renderFooter(_renderer, "[↑][↓]えらぶ  [←][→]章をめくる  [J][Esc]手帳を閉じる");
}
