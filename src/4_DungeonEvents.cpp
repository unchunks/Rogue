// ダンジョンの、階ごとに変わるできごと。
// 夜模様・もらい火・寄り道の場所・名うての影・ことづてを扱う Dungeon の処理をまとめる。
#include "Scene/4_Dungeon.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "Core/AudioSystem.h"
#include "Gameplay/Skills/SkillSystem.h"
#include "Gameplay/Systems/CombatSystem.h"
#include "Meta/MetaSession.h"
#include "UI/TextCache.h"

extern SDL_Renderer *gRenderer;
extern SCENE gNowScene;

extern std::mt19937 random_engine;
extern std::uniform_int_distribution<int> random_num;

namespace
{
int roll100()
{
    return random_num(random_engine) % 100;
}

/// @brief _min 以上 _max 以下の整数
int between(int _min, int _max)
{
    return _min + random_num(random_engine) % (_max - _min + 1);
}

int tileDistance(Ivec2 _a, Ivec2 _b)
{
    return std::max(std::abs(_a.x - _b.x), std::abs(_a.y - _b.y));
}

SDL_Color colorOf(unsigned _rgb)
{
    return {static_cast<Uint8>(_rgb >> 16 & 0xFF), static_cast<Uint8>(_rgb >> 8 & 0xFF), static_cast<Uint8>(_rgb & 0xFF), 255};
}

const char* siteIcon(WAY_SITE _type)
{
    switch (_type)
    {
    case SITE_PEDDLER:    return "商";
    case SITE_SEALED_BOX: return "箱";
    case SITE_SHRINE:     return "祠";
    case SITE_SPRING:     return "泉";
    default:              return "賽";
    }
}
} // namespace

// ===== 夜模様 =====

void Dungeon::beginNight()
{
    mMood = NightMoods::Choose(mMission, floor_num, mMood, random_num(random_engine));
    mWaySites.clear();
    mWayLamps.clear();
    mLeapFrom.clear();
    mSettledShadows.clear();
    mPendingSite = -1;
    mKnowStairs = mMood == MOOD_HASTE || mMood == MOOD_REST || mFlames.level(FLAME_GUIDE) > 0;
    mKnowLost = mMood == MOOD_VOICES || mFlames.level(FLAME_CALL) > 0;
}

FLOOR_LAYOUT Dungeon::floorLayout() const
{
    const bool cave = gNowScene == DUNGEON_RRA;
    switch (mMood)
    {
    case MOOD_REST:    return FLOOR_LAYOUT::HOLLOW;
    case MOOD_SLUMBER: return FLOOR_LAYOUT::HALL;
    case MOOD_TWISTED: return cave ? FLOOR_LAYOUT::PATHS : FLOOR_LAYOUT::CAVE;
    default:           return cave ? FLOOR_LAYOUT::CAVE : FLOOR_LAYOUT::PATHS;
    }
}

void Dungeon::settleNight()
{
    refreshOilDrain();
    if (mMood == MOOD_SLUMBER)
    {
        for (Enemy& enemy : enemies)
        {
            enemy.applySleep(MOOD_SLUMBER_TURNS);
        }
    }
    if (mFlames.level(FLAME_REVEAL) > 0)
    {
        mTrapSystem.RevealAll();
        mHiddenItemSystem.RevealAll([this](ITEM_TYPE _type, Ivec2 _pos) {
            mItems.push_back(Item(_type, _pos, ItemSystem::RollItemAmount(_type)));
        });
    }
    const int hearth = mFlames.level(FLAME_HEARTH) * FLAME_HEARTH_PERCENT;
    if (floor_num > 1 && hearth > 0)
    {
        player.healed(player.getMaxHP() * hearth / 100);
        for (Partner& partner : mPartners)
        {
            if (partner.getState() != DEAD)
            {
                partner.healed(partner.getMaxHP() * hearth / 100);
            }
        }
        log.addText("宿り火が みんなを あたためた");
    }
}

void Dungeon::refreshOilDrain()
{
    const int base = mMood == MOOD_HASTE ? MOOD_HASTE_DRAIN_PERCENT : 100;
    mLampOilSystem.SetDrainPercent(base * (100 - mFlames.level(FLAME_THRIFT) * FLAME_THRIFT_PERCENT) / 100);
}

void Dungeon::tickNight()
{
    if (mMood == MOOD_STARFALL)
    {
        const auto hurry = [](Character& _ally) {
            for (int slot = 0; slot < SKILL_SLOT_COUNT; ++slot)
            {
                _ally.setSkillCooldown(slot, std::max(0, _ally.getSkillCooldown(slot) - 1));
            }
        };
        hurry(player);
        for (Partner& partner : mPartners)
        {
            hurry(partner);
        }
    }
    for (Enemy& enemy : enemies)
    {
        if (enemy.getState() != DEAD && enemy.isDeepAsleep()
            && tileDistance(enemy.getDataPos(), player.getDataPos()) <= MOOD_SLUMBER_WAKE_RANGE && roll100() < MOOD_SLUMBER_WAKE_PERCENT)
        {
            enemy.wakeUp();
            log.addText(enemy.getName() + "が 目を さました！");
        }
    }
    leapFlames();
}

bool Dungeon::isHiddenByFog(const Enemy& _enemy) const
{
    return mMood == MOOD_FOG && !_enemy.isBoss() && tileDistance(_enemy.getDataPos(), player.getDataPos()) > MOOD_FOG_SIGHT;
}

// ===== 場所の手がかり =====

bool Dungeon::findStairs(Ivec2& _pos) const
{
    for (int y = 0; y < FLOOR_H; ++y)
    {
        for (int x = 0; x < FLOOR_W; ++x)
        {
            if (floor[y][x] == STEP)
            {
                _pos = Ivec2(x, y);
                return true;
            }
        }
    }
    return false;
}

void Dungeon::markKnownPlaces()
{
    Ivec2 stairs;
    if (mKnowStairs && findStairs(stairs))
    {
        mView.markKnown(stairs);
    }
    if (mKnowLost)
    {
        for (const RescueTarget& target : mRescueTargets)
        {
            mView.markKnown(target.getPos());
        }
    }
}

std::string Dungeon::compassTo(Ivec2 _to) const
{
    const Ivec2 diff = _to - player.getDataPos();
    const int dx = std::abs(diff.x), dy = std::abs(diff.y);
    std::string way;
    if (dy * 2 > dx) { way += diff.y < 0 ? "北" : "南"; }
    if (dx * 2 > dy) { way += diff.x < 0 ? "西" : "東"; }
    return way + std::to_string(dx + dy);
}

std::string Dungeon::compassText() const
{
    std::string text;
    Ivec2 stairs;
    if (mKnowStairs && findStairs(stairs))
    {
        text += "階段:" + compassTo(stairs) + "  ";
    }
    if (mKnowLost)
    {
        const RescueTarget* nearest = nullptr;
        for (const RescueTarget& target : mRescueTargets)
        {
            if (!target.isRescued() && (nearest == nullptr || target.getPos().manhattan(player.getDataPos()) < nearest->getPos().manhattan(player.getDataPos())))
            {
                nearest = &target;
            }
        }
        if (nearest != nullptr)
        {
            text += "迷い子:" + compassTo(nearest->getPos());
        }
    }
    return text;
}

// ===== 名うての影 =====

void Dungeon::promoteShadow()
{
    if (floor_num <= 1 || mMission.getBossForFloor(floor_num) != ENEMY_TYPE_NUMBER || enemies.empty())
    {
        return;
    }
    int chance = std::min(ELITE_MAX_PERCENT, ELITE_BASE_PERCENT + (floor_num - 2) * ELITE_FLOOR_STEP_PERCENT);
    if (mErrand.getType() == ERRAND_NAMED && !mEliteSeen && floor_num * 2 >= mMission.getFloorCount())
    {
        chance = 100; // 頼まれているのに、一度も出会えないことがないようにする
    }
    if (roll100() >= chance)
    {
        return;
    }
    Enemy& chosen = enemies[static_cast<size_t>(random_num(random_engine)) % enemies.size()];
    chosen.promote(static_cast<ELITE_TRAIT>(between(1, static_cast<int>(ELITE_TRAIT::COUNT) - 1)));
    mEliteSeen = true;
    log.addText("名うての影「" + chosen.getName() + "」が いるようだ");
}

void Dungeon::onShadowDefeated(const EnemyDefeatedEvent& _evt)
{
    // 罠の爆風で倒れた影は、罠とターンの終わりの両方から知らされる
    if (std::find(mSettledShadows.begin(), mSettledShadows.end(), _evt.enemyId) != mSettledShadows.end())
    {
        return;
    }
    mSettledShadows.push_back(_evt.enemyId);
    mErrand.note(ERRAND_SHADOWS);

    const Ivec2 pos(_evt.tileX, _evt.tileY);
    if (player.getState() != DEAD && mFlames.level(FLAME_MEND) > 0)
    {
        CombatSystem::ProcessHeal(player, player.getMaxHP() * FLAME_MEND_PERCENT * mFlames.level(FLAME_MEND) / 100, &mEventBus);
    }
    for (int slot = 0; slot < SKILL_SLOT_COUNT && mFlames.level(FLAME_RELAY) > 0; ++slot)
    {
        player.setSkillCooldown(slot, std::max(0, player.getSkillCooldown(slot) - mFlames.level(FLAME_RELAY)));
    }
    if (mFlames.level(FLAME_LEAP) > 0)
    {
        mLeapFrom.push_back(pos);
    }

    const auto shadow = std::find_if(enemies.begin(), enemies.end(), [&](const Enemy& _enemy) { return _enemy.ID == _evt.enemyId; });
    if (shadow == enemies.end() || !shadow->isElite())
    {
        return;
    }
    mErrand.note(ERRAND_NAMED);
    ++mPendingGifts;
    log.addText("名うての影「" + _evt.enemyName + "」を しずめた！");
    AudioSystem::Instance().Play("boss_down", mView.cue());
    giveItem(ItemSystem::RollFloorItemType(floor_num + 4, roll100()), 1, pos);
    gainCoins(ELITE_COIN + floor_num * 5);
}

void Dungeon::leapFlames()
{
    if (mLeapFrom.empty())
    {
        return;
    }
    const std::vector<Ivec2> from = std::move(mLeapFrom);
    mLeapFrom.clear();
    const int damage = player.getSTR() * mFlames.level(FLAME_LEAP);
    for (Enemy& enemy : enemies)
    {
        const Ivec2 at = enemy.getDataPos();
        const bool reached = std::any_of(from.begin(), from.end(), [&](Ivec2 _pos) { return tileDistance(_pos, at) <= 1; });
        if (!reached || enemy.getState() == DEAD)
        {
            continue;
        }
        const int dealt = enemy.applyDirectDamage(damage, true);
        mEventBus.Publish(CombatEvent{"飛び火", enemy.getName(), dealt, enemy.getState() == DEAD, false, false, at.x, at.y});
        mEventBus.Publish(LogMessageEvent{"飛び火が " + enemy.getName() + "に 燃えうつった！ " + std::to_string(dealt) + "の ダメージ！"});
    }
}

// ===== もらい火 =====

void Dungeon::openPendingChoice()
{
    if (mPendingGifts <= 0 && mPendingSite < 0)
    {
        return;
    }
    if (mChoice.isOpen() || mItemMenu.isOpen() || mSkillGuide.isOpen() || go_next_floor || mOutcomeTimer >= 0.0f
        || mTurnSystem.GetPhase() != TurnPhase::PLAYER_INPUT || !player.onTileCenter() || player.getState() == DEAD
        || checkVictory() || mView.isBusy())
    {
        return;
    }
    // 歩いてきた勢いのまま選んだり、閉じたとたんに歩き出したりしないようにする
    mHeldKey = SDLK_UNKNOWN;
    mHasBufferedInput = false;
    mMapOpen = false;
    if (mPendingGifts > 0)
    {
        openGiftChoice();
    }
    else
    {
        openSiteChoice();
    }
}

void Dungeon::openGiftChoice()
{
    const bool hasPartners = std::any_of(mPartners.begin(), mPartners.end(), [](const Partner& _partner) { return _partner.getState() != DEAD; });
    mOfferedFlames = mFlames.offer(GIFT_CHOICES, hasPartners);
    if (mOfferedFlames.empty())
    {
        mPendingGifts = 0; // もう重ねられる火がない
        return;
    }
    std::vector<ChoiceMenu::Option> options;
    for (GIFT_FLAME id : mOfferedFlames)
    {
        const GiftFlameInfo& info = GiftFlames::Get(id);
        const int level = mFlames.level(id);
        options.push_back({info.name, info.effect,
            level > 0 ? std::to_string(level) + "段 → " + std::to_string(level + 1) + "段" : "はじめて",
            colorOf(info.color), true});
    }
    mChoiceKind = ChoiceKind::GIFT;
    mChoice.open(ChoiceMenu::Style::CARDS, "もらい火", "灯を ひとつ 分けてもらえる。この冒険のあいだ 力になる", std::move(options), false);
    AudioSystem::Instance().Play("skill_warm_light");
}

void Dungeon::takeFlame(GIFT_FLAME _id)
{
    if (!mFlames.add(_id))
    {
        return;
    }
    switch (_id)
    {
    case FLAME_VIGOR:
        player.raiseMaxHP(player.getMaxHP() * FLAME_VIGOR_PERCENT / 100);
        break;
    case FLAME_COMPANION:
        for (Partner& partner : mPartners)
        {
            if (partner.getState() != DEAD)
            {
                partner.applyBond(FLAME_COMPANION_PERCENT);
            }
        }
        break;
    case FLAME_THRIFT:
        refreshOilDrain();
        break;
    case FLAME_GUIDE:
        mKnowStairs = true;
        break;
    case FLAME_CALL:
        mKnowLost = true;
        break;
    case FLAME_REVEAL:
        mTrapSystem.RevealAll();
        mHiddenItemSystem.RevealAll([this](ITEM_TYPE _type, Ivec2 _pos) {
            mItems.push_back(Item(_type, _pos, ItemSystem::RollItemAmount(_type)));
        });
        break;
    default:
        break;
    }
    player.setFlameBoost(mFlames.boost());
    markKnownPlaces();
    const GiftFlameInfo& info = GiftFlames::Get(_id);
    log.addText("「" + info.name + "」を もらった！ " + info.effect);
    AudioSystem::Instance().Play("ui_upgrade");
}

// ===== 寄り道の場所 =====

void Dungeon::placeWaySites(const Ivec2& _playerStartPos)
{
    std::vector<WAY_SITE> kinds;
    if (mMood == MOOD_REST)
    {
        kinds = {SITE_PEDDLER, SITE_SPRING, roll100() < 50 ? SITE_SHRINE : SITE_OFFERING};
    }
    else if (roll100() < WAY_SITE_FIRST_PERCENT)
    {
        const int first = between(0, WAY_SITE_COUNT - 1);
        kinds.push_back(static_cast<WAY_SITE>(first));
        if (roll100() < WAY_SITE_SECOND_PERCENT)
        {
            kinds.push_back(static_cast<WAY_SITE>((first + between(1, WAY_SITE_COUNT - 1)) % WAY_SITE_COUNT));
        }
    }

    const int apart = mMood == MOOD_REST ? 2 : 5;
    for (WAY_SITE kind : kinds)
    {
        constexpr int MAX_ATTEMPTS = 120;
        for (int attempt = 0; attempt < MAX_ATTEMPTS; ++attempt)
        {
            const Ivec2 pos = getRandomDataPos();
            const bool taken = floor[pos.y][pos.x] != FLOOR || tileDistance(pos, _playerStartPos) < apart
                || std::any_of(mWaySites.begin(), mWaySites.end(), [&](const WaySite& _site) { return tileDistance(_site.pos, pos) < 3; })
                || std::any_of(mItems.begin(), mItems.end(), [&](const Item& _item) { return _item.getPos() == pos; })
                || std::any_of(mRescueTargets.begin(), mRescueTargets.end(), [&](const RescueTarget& _target) { return _target.getPos() == pos; });
            if (taken)
            {
                continue;
            }
            WaySite site;
            site.type = kind;
            site.pos = pos;
            if (kind == SITE_PEDDLER)
            {
                // 1つは役に立つ手当ての品、あとは深さに応じたもの
                static const ITEM_TYPE basics[] = {ITEM_HEAL_MEDIUM, ITEM_LAMP_OIL, ITEM_AMBER_PLUM};
                std::vector<ITEM_TYPE> types = {basics[between(0, 2)]};
                for (int i = 0; i < MAX_ATTEMPTS && static_cast<int>(types.size()) < PEDDLER_GOODS; ++i)
                {
                    const ITEM_TYPE type = ItemSystem::RollFloorItemType(floor_num + 2, roll100());
                    if (!Item::isCurrency(type) && !Item::isStackable(type) && std::find(types.begin(), types.end(), type) == types.end())
                    {
                        types.push_back(type);
                    }
                }
                for (ITEM_TYPE type : types)
                {
                    site.goods.push_back({type, std::max(5, Item::getPriceForType(type) * PEDDLER_PRICE_PERCENT / 100 / 5 * 5), false});
                }
            }
            mWaySites.push_back(site);
            break;
        }
    }
    if (!mWaySites.empty() && mMood != MOOD_REST)
    {
        log.addText("どこかに " + WaySite::NameOf(mWaySites.front().type) + "が あるらしい");
    }
}

void Dungeon::placeWayLamps(const Ivec2& _playerStartPos)
{
    const auto isWallAt = [this](Ivec2 _pos) { return _pos.x < 0 || _pos.y < 0 || _pos.x >= FLOOR_W || _pos.y >= FLOOR_H || floor[_pos.y][_pos.x] < FLOOR; };
    const bool resting = mMood == MOOD_REST;
    constexpr int MAX_ATTEMPTS = 400;
    for (int attempt = 0; attempt < MAX_ATTEMPTS && static_cast<int>(mWayLamps.size()) < WAY_LAMP_COUNT; ++attempt)
    {
        const Ivec2 pos = getRandomDataPos();
        // 道ばたらしく、奥が壁になっているところに立てる
        const bool taken = floor[pos.y][pos.x] != FLOOR || (!resting && !isWallAt(pos + Ivec2(0, -1)) && attempt < MAX_ATTEMPTS / 2)
            || tileDistance(pos, _playerStartPos) < (resting ? 1 : WAY_LAMP_SPACING)
            || std::any_of(mWayLamps.begin(), mWayLamps.end(), [&](const WayLamp& _lamp) { return tileDistance(_lamp.pos, pos) < (resting ? 2 : WAY_LAMP_SPACING); })
            || std::any_of(mWaySites.begin(), mWaySites.end(), [&](const WaySite& _site) { return tileDistance(_site.pos, pos) < 2; })
            || std::any_of(mItems.begin(), mItems.end(), [&](const Item& _item) { return _item.getPos() == pos; })
            || std::any_of(mRescueTargets.begin(), mRescueTargets.end(), [&](const RescueTarget& _target) { return _target.getPos() == pos; });
        if (!taken)
        {
            mWayLamps.push_back({pos, resting}); // 灯だまりでは、はじめから ともっている
        }
    }
}

void Dungeon::lightWayLamps()
{
    if (mMood == MOOD_REST)
    {
        return;
    }
    bool any = false;
    for (WayLamp& lamp : mWayLamps)
    {
        if (lamp.lit || tileDistance(lamp.pos, player.getDataPos()) > 1)
        {
            continue;
        }
        lamp.lit = true;
        any = true;
        player.restoreOil(WAY_LAMP_OIL);
        mErrand.note(ERRAND_LAMPS);
        mView.markKnown(lamp.pos, WAY_LAMP_SIGHT);
    }
    if (!any)
    {
        return;
    }
    AudioSystem::Instance().Play("item_oil", mView.cue());
    if (std::any_of(mWayLamps.begin(), mWayLamps.end(), [](const WayLamp& _lamp) { return !_lamp.lit; }))
    {
        log.addText("消えていた道灯に 灯が ともった");
        return;
    }
    log.addText("この階の道灯が すべて ともった！ 階段の場所が わかった");
    mKnowStairs = true;
    markKnownPlaces();
    gainCoins(WAY_LAMP_COIN + floor_num * 3);
    AudioSystem::Instance().Play("skill_dawn_bell", mView.cue());
}

void Dungeon::enterWaySite()
{
    for (size_t i = 0; i < mWaySites.size(); ++i)
    {
        if (!mWaySites[i].used && mWaySites[i].pos == mLastPlayerPos)
        {
            mPendingSite = static_cast<int>(i);
            return;
        }
    }
}

void Dungeon::openSiteChoice()
{
    WaySite& site = mWaySites[static_cast<size_t>(mPendingSite)];
    if (!site.visited)
    {
        site.visited = true;
        mErrand.note(ERRAND_WANDER);
    }
    const SDL_Color tone = colorOf(WaySite::ColorOf(site.type));
    const auto num = [](int _v) { return std::to_string(_v); };
    std::string lead = WaySite::LineOf(site.type);
    std::vector<ChoiceMenu::Option> options;
    switch (site.type)
    {
    case SITE_PEDDLER:
        lead += "  手もち " + num(mCollectedCoins) + "ルク";
        for (const WaySite::Goods& goods : site.goods)
        {
            const bool room = mItemInventory.canAdd(goods.type);
            options.push_back({Item::getNameForType(goods.type), room || goods.sold ? Item::getDescriptionForType(goods.type) : "もちものが いっぱいで 持てない",
                goods.sold ? "売り切れ" : num(goods.price) + "ルク", tone, !goods.sold && room && mCollectedCoins >= goods.price});
        }
        options.push_back({"またにする", "拾ったルクで 買える", "", tone, true});
        break;
    case SITE_SEALED_BOX:
        options.push_back({"力ずくで こじ開ける", "良い道具が 手に入る。音で 影が とび出すかもしれない", "影 55%", tone, true});
        options.push_back({"油で 錠前を ゆるめる", "良い道具が 1つ、しずかに 手に入る", "油 " + num(SEALED_BOX_OIL), tone, player.getOil() > SEALED_BOX_OIL});
        options.push_back({"そっとしておく", "", "", tone, true});
        break;
    case SITE_SHRINE:
        options.push_back({"油を ささげる", "もらい火を 1つ えらべる", "油 " + num(SHRINE_OIL), tone, player.getOil() > SHRINE_OIL});
        options.push_back({"血を ささげる", "もらい火を 1つ えらべる", "HP " + num(player.getMaxHP() * SHRINE_HP_PERCENT / 100), tone, player.getNowHP() > player.getMaxHP() * SHRINE_HP_PERCENT / 100});
        options.push_back({"手を あわせる", "灯技の待ちが すべて なくなる", "", tone, true});
        options.push_back({"立ち去る", "", "", tone, true});
        break;
    case SITE_SPRING:
        options.push_back({"みんなで 飲む", "灯守と仲間のHPが " + num(SPRING_HEAL_PERCENT) + "% もどり、どくも消える", "", tone, true});
        options.push_back({"瓶に くむ", "薬瓶を 1つ 手に入れる", "", tone, mItemInventory.canAdd(ITEM_HEAL_MEDIUM)});
        options.push_back({"水面を のぞきこむ", "この階の地図と 迷い子の場所が わかる", "", tone, true});
        options.push_back({"立ち去る", "", "", tone, true});
        break;
    case SITE_OFFERING:
    default:
        options.push_back({"ルクを 入れて 祈る", "何が 起こるかは 運しだい", num(OFFERING_COST) + "ルク", tone, mCollectedCoins >= OFFERING_COST});
        options.push_back({"ゆすってみる", "ルクが こぼれる。かわりに 影が 寄ってくる", "", tone, true});
        options.push_back({"立ち去る", "", "", tone, true});
        break;
    }
    mChoiceKind = ChoiceKind::SITE;
    mChoice.open(ChoiceMenu::Style::LIST, WaySite::NameOf(site.type), lead, std::move(options), true);
    AudioSystem::Instance().Play("ui_open");
}

void Dungeon::resolveChoice(int _index)
{
    const ChoiceKind kind = mChoiceKind;
    mChoiceKind = ChoiceKind::NONE;
    if (kind == ChoiceKind::GIFT)
    {
        --mPendingGifts;
        if (_index < static_cast<int>(mOfferedFlames.size()))
        {
            takeFlame(mOfferedFlames[static_cast<size_t>(_index)]);
        }
    }
    else if (kind == ChoiceKind::SITE && mPendingSite >= 0)
    {
        WaySite& site = mWaySites[static_cast<size_t>(mPendingSite)];
        mPendingSite = -1;
        useSite(site, _index);
    }
}

void Dungeon::useSite(WaySite& _site, int _index)
{
    AudioSystem& audio = AudioSystem::Instance();
    const Ivec2 pos = _site.pos;
    switch (_site.type)
    {
    case SITE_PEDDLER:
        if (_index < static_cast<int>(_site.goods.size()))
        {
            WaySite::Goods& goods = _site.goods[static_cast<size_t>(_index)];
            if (goods.sold || mCollectedCoins < goods.price || !mItemInventory.add(goods.type))
            {
                return;
            }
            mCollectedCoins -= goods.price;
            goods.sold = true;
            log.addText(Item::getNameForType(goods.type) + "を 買った！ 「まいど、道中 気をつけて」");
            audio.Play("ui_buy");
            _site.used = std::all_of(_site.goods.begin(), _site.goods.end(), [](const WaySite::Goods& _goods) { return _goods.sold; });
            if (!_site.used)
            {
                mPendingSite = static_cast<int>(&_site - mWaySites.data()); // つづけて買えるように、もう一度ひらく
            }
            return;
        }
        break;

    case SITE_SEALED_BOX:
        if (_index == 0 || _index == 1)
        {
            _site.used = true;
            if (_index == 1)
            {
                player.setOil(player.getOil() - SEALED_BOX_OIL);
                log.addText("油が しみこみ、錠前が ほどけた");
            }
            giveItem(ItemSystem::RollFloorItemType(floor_num + 4, roll100()), 1, pos);
            if (_index == 0)
            {
                if (roll100() < 50)
                {
                    giveItem(ItemSystem::RollFloorItemType(floor_num + 4, roll100()), 1, pos);
                }
                if (roll100() < 55)
                {
                    log.addText("箱の底から 影が とび出した！");
                    audio.Play("trap_shadow");
                    spawnShadowsNear(pos, 2);
                    return;
                }
            }
            audio.Play("pickup");
            return;
        }
        break;

    case SITE_SHRINE:
        if (_index == 0)
        {
            player.setOil(player.getOil() - SHRINE_OIL);
            log.addText("ささげた油で 祠の灯が 大きくなった");
        }
        else if (_index == 1)
        {
            player.applyDirectDamage(player.getMaxHP() * SHRINE_HP_PERCENT / 100, true);
            log.addText("血のしずくを 灯が のみこんだ");
        }
        else if (_index == 2)
        {
            for (int slot = 0; slot < SKILL_SLOT_COUNT; ++slot)
            {
                player.setSkillCooldown(slot, 0);
            }
            log.addText("手を あわせると 灯技の力が もどってきた");
        }
        if (_index <= 2)
        {
            _site.used = true;
            mPendingGifts += _index < 2 ? 1 : 0;
            audio.Play("skill_dawn_bell");
            return;
        }
        break;

    case SITE_SPRING:
        if (_index == 0)
        {
            const auto drink = [&](Character& _ally) {
                if (_ally.getState() != DEAD)
                {
                    _ally.clearStatusConditions();
                    CombatSystem::ProcessHeal(_ally, _ally.getMaxHP() * SPRING_HEAL_PERCENT / 100, &mEventBus);
                }
            };
            drink(player);
            for (Partner& partner : mPartners)
            {
                drink(partner);
            }
            log.addText("冷たい水が からだに しみわたった");
            audio.Play("item_drink");
        }
        else if (_index == 1)
        {
            giveItem(ITEM_HEAL_MEDIUM, 1, pos);
            audio.Play("pickup");
        }
        else if (_index == 2)
        {
            log.addText("水面に この階のすがたが うつった");
            revealFloorMap();
            audio.Play("item_chart");
        }
        if (_index <= 2)
        {
            _site.used = true;
            return;
        }
        break;

    case SITE_OFFERING:
    default:
        if (_index == 0)
        {
            _site.used = true;
            mCollectedCoins -= OFFERING_COST;
            audio.Play("coin");
            const int luck = roll100();
            if (luck < 35)
            {
                log.addText("箱が ふるえて、ルクが あふれ出した！");
                gainCoins(between(70, 130));
            }
            else if (luck < 65)
            {
                log.addText("賽銭箱の奥で 小さな灯が ともった");
                ++mPendingGifts;
            }
            else if (luck < 88)
            {
                log.addText("いつのまにか 足もとに 何かが 置かれていた");
                giveItem(ItemSystem::RollFloorItemType(floor_num + 4, roll100()), 1, pos);
            }
            else
            {
                log.addText("……なにも 起こらなかった");
            }
            return;
        }
        if (_index == 1)
        {
            _site.used = true;
            log.addText("がらがらと 大きな音が ひびいた！");
            gainCoins(between(35, 70));
            audio.Play("trap_shadow");
            spawnShadowsNear(pos, between(1, 2));
            return;
        }
        break;
    }
    audio.Play("ui_cancel");
}

void Dungeon::gainCoins(int _amount)
{
    mCollectedCoins += _amount;
    mErrand.note(ERRAND_COINS, _amount);
    log.addText(std::to_string(_amount) + "ルクを 手に入れた！");
}

void Dungeon::giveItem(ITEM_TYPE _type, int _amount, Ivec2 _pos)
{
    if (Item::isCurrency(_type))
    {
        gainCoins(ItemSystem::RollItemAmount(_type) * 2);
        return;
    }
    const int amount = Item::isStackable(_type) ? ItemSystem::RollItemAmount(_type) : _amount;
    if (mItemInventory.add(_type, amount))
    {
        log.addText(Item::getNameForType(_type) + "を 手に入れた！");
        return;
    }
    for (int radius = 0; radius <= 3; ++radius)
    {
        for (int dy = -radius; dy <= radius; ++dy)
        {
            for (int dx = -radius; dx <= radius; ++dx)
            {
                const Ivec2 at = _pos + Ivec2(dx, dy);
                const bool ring = std::max(std::abs(dx), std::abs(dy)) == radius;
                if (!ring || !SkillSystem::IsWalkableTile(floor, at) || floor[at.y][at.x] == STEP
                    || std::any_of(mItems.begin(), mItems.end(), [&](const Item& _item) { return _item.getPos() == at; }))
                {
                    continue;
                }
                mItems.emplace_back(_type, at, amount);
                log.addText(Item::getNameForType(_type) + "が 足もとに ころがった（もちものが いっぱいだ）");
                return;
            }
        }
    }
}

void Dungeon::spawnShadowsNear(Ivec2 _pos, int _count)
{
    int left = _count;
    for (int radius = 1; radius <= 3 && left > 0; ++radius)
    {
        std::vector<Ivec2> ring;
        for (int dy = -radius; dy <= radius; ++dy)
        {
            for (int dx = -radius; dx <= radius; ++dx)
            {
                const Ivec2 at = _pos + Ivec2(dx, dy);
                if (std::max(std::abs(dx), std::abs(dy)) == radius && canGetOn(at))
                {
                    ring.push_back(at);
                }
            }
        }
        std::shuffle(ring.begin(), ring.end(), random_engine);
        for (size_t i = 0; i < ring.size() && left > 0; ++i, --left)
        {
            spawnEnemyAt(ring[i]);
        }
    }
}

// ===== ことづて =====

void Dungeon::finishErrand()
{
    if (mErrand.isActive())
    {
        MetaSession::Instance().settleErrand(mErrand, mErrand.isFulfilled(mMission));
    }
}

// ===== 2D表示 =====

void Dungeon::renderWaySites(const SDL_Rect& _camera) const
{
    TextCache& text = TextCache::Instance();
    for (const WayLamp& lamp : mWayLamps)
    {
        const int cx = lamp.pos.x * TILE_W - _camera.x + TILE_W / 4, base = lamp.pos.y * TILE_H - _camera.y + TILE_H / 2;
        if (cx < -TILE_W || base < -TILE_H || cx > SCREEN_WIDTH + TILE_W || base > SCREEN_HEIGHT + TILE_H)
        {
            continue;
        }
        const SDL_Color stone = lamp.lit ? SDL_Color{150, 142, 136, 255} : SDL_Color{92, 98, 116, 255}, dark = lamp.lit ? SDL_Color{98, 86, 82, 255} : SDL_Color{52, 56, 72, 255};
        if (lamp.lit) // 足もとにこぼれる灯り
        {
            const float wave = 1.0f + 0.06f * std::sin(SDL_GetTicks() * 0.005f + lamp.pos.x);
            for (int ring = 5; ring > 0; --ring)
            {
                const int r = static_cast<int>(ring * 13 * wave);
                for (int dy = -r; dy < r; dy += 4)
                {
                    const int half = static_cast<int>(std::sqrt(static_cast<float>(r * r - dy * dy)));
                    fillRect(gRenderer, cx - half, base - 34 + dy, half * 2, 4, {255, 176, 84, 16});
                }
            }
        }
        fillRect(gRenderer, cx - 14, base - 6, 28, 6, dark);
        fillRect(gRenderer, cx - 10, base - 11, 20, 5, stone);
        fillRect(gRenderer, cx - 5, base - 28, 10, 17, stone);
        fillRect(gRenderer, cx + 2, base - 28, 3, 17, dark);
        fillRect(gRenderer, cx - 12, base - 32, 24, 4, stone);
        fillRect(gRenderer, cx - 10, base - 48, 20, 16, dark);
        fillRect(gRenderer, cx - 6, base - 45, 12, 11, lamp.lit ? SDL_Color{255, 214, 120, 255} : SDL_Color{24, 26, 38, 255});
        if (lamp.lit) { fillRect(gRenderer, cx - 3, base - 42, 6, 8, {255, 248, 214, 255}); }
        fillRect(gRenderer, cx - 16, base - 52, 32, 4, stone);
        fillRect(gRenderer, cx - 11, base - 56, 22, 4, stone);
        fillRect(gRenderer, cx - 5, base - 60, 10, 4, dark);
    }
    for (const WaySite& site : mWaySites)
    {
        const int cx = site.pos.x * TILE_W - _camera.x + TILE_W / 2, cy = site.pos.y * TILE_H - _camera.y + TILE_H / 2;
        if (cx < -TILE_W || cy < -TILE_H || cx > SCREEN_WIDTH + TILE_W || cy > SCREEN_HEIGHT + TILE_H)
        {
            continue;
        }
        const SDL_Color tone = colorOf(WaySite::ColorOf(site.type));
        const float wave = 0.5f + 0.5f * std::sin(SDL_GetTicks() * 0.004f + site.pos.x);
        const Uint8 glow = site.used ? 30 : static_cast<Uint8>(70 + 60 * wave);
        // 台座と、ひし形の光
        SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_BLEND);
        for (int dy = -34; dy <= 34; dy += 2)
        {
            const int half = 36 - std::abs(dy);
            fillRect(gRenderer, cx - half, cy + dy, half * 2, 2, {12, 14, 26, 205});
            fillRect(gRenderer, cx - half, cy + dy, half * 2, 2, {tone.r, tone.g, tone.b, glow});
            fillRect(gRenderer, cx - half, cy + dy, 3, 2, {tone.r, tone.g, tone.b, static_cast<Uint8>(site.used ? 90 : 235)});
            fillRect(gRenderer, cx + half - 3, cy + dy, 3, 2, {tone.r, tone.g, tone.b, static_cast<Uint8>(site.used ? 90 : 235)});
        }
        text.draw(gRenderer, siteIcon(site.type), cx, cy - 18, site.used ? SDL_Color{150, 152, 166, 255} : tone, 28, true, TextCache::CENTER);
        if (!site.used)
        {
            text.draw(gRenderer, WaySite::NameOf(site.type), cx, cy + 36, {255, 255, 255, 255}, 14, false, TextCache::CENTER);
        }
    }
}

void Dungeon::renderEliteMarks(const SDL_Rect& _camera) const
{
    for (const Enemy& enemy : enemies)
    {
        if (!enemy.isElite() || enemy.getState() == DEAD || isHiddenByFog(enemy))
        {
            continue;
        }
        const Ivec2 at = enemy.getImagePos();
        TextCache::Instance().draw(gRenderer, enemy.getName(), at.x - _camera.x + SPRITE_CHAR_WIDTH / 2, at.y - _camera.y - 26, {226, 168, 255, 255}, 14, true, TextCache::CENTER);
    }
}

void Dungeon::renderFog(const SDL_Rect& _camera) const
{
    if (mMood != MOOD_FOG)
    {
        return;
    }
    // 灯守のまわりだけが晴れて見えるよう、遠いほど濃い霧をかける
    constexpr int CELL = 32;
    const Ivec2 at = player.getImagePos();
    const float px = static_cast<float>(at.x - _camera.x + SPRITE_CHAR_WIDTH / 2), py = static_cast<float>(at.y - _camera.y + SPRITE_CHAR_HEIGHT / 2);
    const float time = SDL_GetTicks() * 0.0006f;
    for (int y = 0; y < SCREEN_HEIGHT; y += CELL)
    {
        for (int x = 0; x < SCREEN_WIDTH; x += CELL)
        {
            const float dx = (x + CELL / 2 - px) / TILE_W, dy = (y + CELL / 2 - py) / TILE_H;
            const float drift = 0.35f * std::sin((x + _camera.x) * 0.011f + time * 3.0f) * std::sin((y + _camera.y) * 0.013f - time * 2.0f);
            const float thick = std::clamp((std::sqrt(dx * dx + dy * dy) + drift - 2.2f) / 2.8f, 0.0f, 1.0f);
            if (thick > 0.0f)
            {
                fillRect(gRenderer, x, y, CELL, CELL, {104, 118, 134, static_cast<Uint8>(205.0f * thick)});
            }
        }
    }
}
