#include "Meta/Profile.h"

#include <algorithm>

#include "GenerateDungeon/Item.h"
#include "GenerateDungeon/Partner.h"

Profile::Profile()
{
    reset();
}

void Profile::reset()
{
    mRank = RANK_SPARK;
    mRankPoints = 0;
    mCoins = 0;
    mMissionsCleared = 0;
    mMissionsFailed = 0;
    mPlayerLevel = 1;
    mPlayerExp = 0;
    mPlayerAbility = ABILITY_FLARE_UP;
    mPlayerSkills = {SKILL_LANTERN_BASH, SKILL_SPARK_NEEDLE, SKILL_HEAVEN_DRUM, SKILL_WARM_LIGHT};
    mStorageItems.fill(0);
    mUpgrades.fill(0);
    mMissionClears.fill(0);
    mEnemyDefeats.fill(0);
    mBestDepth = 0;

    // 初期プロフィールからひとりの仲間（ナルカ）を同行させ、すぐパーティープレイできるようにする
    mRoster.clear();
    mActivePartnerIndices.clear();
    recruitPartner(SPECIES_THUNDER_OWL);
    if (!mRoster.empty())
    {
        mActivePartnerIndices.push_back(0);
    }
}

RewardCalculation Profile::calculateVictoryReward(
    int _rescuedCount,
    int _turnsUsed,
    int _turnLimit,
    int _floors,
    int _bonusMultiplierPercent)
{
    const int rescued = std::max(0, _rescuedCount);
    const int floors = std::max(1, _floors);
    const int remainingTurns = std::max(0, _turnLimit - std::max(0, _turnsUsed));
    const int mult = std::max(1, _bonusMultiplierPercent);

    const int baseCoins =
        rescued * REWARD_COINS_PER_RESCUE +
        floors * REWARD_COINS_PER_FLOOR +
        remainingTurns * REWARD_COINS_PER_REMAINING_TURN;

    const int baseRankPoints =
        rescued * REWARD_POINTS_PER_RESCUE +
        floors * REWARD_POINTS_PER_FLOOR +
        (remainingTurns / REWARD_POINTS_TURN_BONUS_DIV);

    const int baseExp =
        rescued * REWARD_EXP_PER_RESCUE +
        floors * REWARD_EXP_PER_FLOOR +
        (remainingTurns / REWARD_EXP_TURN_BONUS_DIV);

    RewardCalculation reward;
    reward.coins = (baseCoins * mult) / 100;
    reward.rankPoints = (baseRankPoints * mult) / 100;
    reward.exp = (baseExp * mult) / 100;
    return reward;
}

KEEPER_RANK Profile::computeRankForPoints(int _points)
{
    KEEPER_RANK result = RANK_SPARK;
    for (int r = 0; r < static_cast<int>(RANK_COUNT); ++r)
    {
        const auto rank = static_cast<KEEPER_RANK>(r);
        if (_points >= getRankThreshold(rank))
        {
            result = rank;
        }
    }
    return result;
}

std::string Profile::getRankName(KEEPER_RANK _rank)
{
    switch (_rank)
    {
    case RANK_SPARK:      return "火種";
    case RANK_WICK:       return "灯芯";
    case RANK_CANDLE:     return "燭台";
    case RANK_LANTERN:    return "角灯";
    case RANK_BONFIRE:    return "篝火";
    case RANK_LIGHTHOUSE: return "灯台";
    case RANK_DAYBREAK:   return "暁";
    default:              return "火種";
    }
}

int Profile::getRankThreshold(KEEPER_RANK _rank)
{
    switch (_rank)
    {
    case RANK_SPARK:      return RANK_THRESHOLD_SPARK;
    case RANK_WICK:       return RANK_THRESHOLD_WICK;
    case RANK_CANDLE:     return RANK_THRESHOLD_CANDLE;
    case RANK_LANTERN:    return RANK_THRESHOLD_LANTERN;
    case RANK_BONFIRE:    return RANK_THRESHOLD_BONFIRE;
    case RANK_LIGHTHOUSE: return RANK_THRESHOLD_LIGHTHOUSE;
    case RANK_DAYBREAK:   return RANK_THRESHOLD_DAYBREAK;
    default:              return RANK_THRESHOLD_SPARK;
    }
}

int Profile::getNextRankThreshold() const
{
    const int nextIndex = static_cast<int>(mRank) + 1;
    if (nextIndex >= static_cast<int>(RANK_COUNT))
    {
        return getRankThreshold(RANK_DAYBREAK);
    }
    return getRankThreshold(static_cast<KEEPER_RANK>(nextIndex));
}

void Profile::applyMissionVictory(MissionResult& _result, int _bonusMultiplierPercent)
{
    const RewardCalculation reward = calculateVictoryReward(
        _result.rescuedCount,
        _result.turnsUsed,
        _result.turnLimit,
        _result.totalFloors,
        _bonusMultiplierPercent);

    _result.valid = true;
    _result.victory = true;
    _result.coinsEarned = reward.coins;
    _result.coinsLost = 0;
    _result.rankPointsEarned = reward.rankPoints;
    _result.expEarned = reward.exp;

    _result.oldRank = mRank;
    _result.oldLevel = mPlayerLevel;

    mCoins += reward.coins;
    mRankPoints += reward.rankPoints;
    mMissionsCleared++;

    const KEEPER_RANK computedRank = computeRankForPoints(mRankPoints);
    if (computedRank > mRank)
    {
        mRank = computedRank;
    }
    _result.newRank = mRank;
    _result.rankedUp = (_result.newRank > _result.oldRank);

    _result.leveledUp = addExp(reward.exp);
    _result.newLevel = mPlayerLevel;

    // 同行パートナーにもEXPを付与し、レベルアップを記録
    _result.partnerLevelUps.clear();
    for (int idx : mActivePartnerIndices)
    {
        if (idx < 0 || idx >= static_cast<int>(mRoster.size()))
        {
            continue;
        }
        const int prevLv = mRoster[idx].level;
        if (addPartnerExp(static_cast<size_t>(idx), reward.exp))
        {
            _result.partnerLevelUps.push_back(PartnerLevelUpInfo{
                mRoster[idx].name,
                prevLv,
                mRoster[idx].level
            });
        }
    }
}

void Profile::applyMissionDefeat(MissionResult& _result)
{
    const int lost = mCoins / 2;
    mCoins -= lost;
    mMissionsFailed++;

    _result.valid = true;
    _result.victory = false;
    _result.coinsEarned = 0;
    _result.coinsLost = lost;
    _result.rankPointsEarned = 0;
    _result.expEarned = 0;

    _result.rankedUp = false;
    _result.oldRank = mRank;
    _result.newRank = mRank;

    _result.leveledUp = false;
    _result.oldLevel = mPlayerLevel;
    _result.newLevel = mPlayerLevel;
}

bool Profile::addExp(int _exp)
{
    if (_exp <= 0)
    {
        return false;
    }

    mPlayerExp += _exp;
    bool leveledUp = false;
    while (mPlayerExp >= getExpToNextLevel())
    {
        mPlayerExp -= getExpToNextLevel();
        mPlayerLevel++;
        leveledUp = true;
    }
    return leveledUp;
}

int Profile::getPlayerMaxHP() const
{
    return PLAYER_HP + (mPlayerLevel - 1) * LEVEL_UP_HP_BONUS + getUpgradeLevel(UPGRADE_HP) * UPGRADE_HP_PER_LEVEL;
}

int Profile::getPlayerSTR() const
{
    return PLAYER_STR + (mPlayerLevel - 1) * LEVEL_UP_STR_BONUS + getUpgradeLevel(UPGRADE_STR) * UPGRADE_STR_PER_LEVEL;
}

int Profile::getPlayerVIT() const
{
    return PLAYER_VIT + (mPlayerLevel - 1) * LEVEL_UP_VIT_BONUS + getUpgradeLevel(UPGRADE_VIT) * UPGRADE_VIT_PER_LEVEL;
}

int Profile::getStorageCount(ITEM_TYPE _type) const
{
    const int idx = static_cast<int>(_type);
    if (idx < 0 || idx >= static_cast<int>(ITEM_TYPE_NUMBER))
    {
        return 0;
    }
    return mStorageItems[idx];
}

void Profile::setStorageCount(ITEM_TYPE _type, int _count)
{
    const int idx = static_cast<int>(_type);
    if (idx < 0 || idx >= static_cast<int>(ITEM_TYPE_NUMBER))
    {
        return;
    }
    mStorageItems[idx] = std::max(0, _count);
}

void Profile::addStorageItem(ITEM_TYPE _type, int _delta)
{
    const int idx = static_cast<int>(_type);
    if (idx < 0 || idx >= static_cast<int>(ITEM_TYPE_NUMBER))
    {
        return;
    }
    mStorageItems[idx] = std::max(0, mStorageItems[idx] + _delta);
}

void Profile::setRank(KEEPER_RANK _rank)
{
    const int r = std::clamp(static_cast<int>(_rank), 0, static_cast<int>(RANK_COUNT) - 1);
    mRank = static_cast<KEEPER_RANK>(r);
}

void Profile::setRankPoints(int _points)
{
    mRankPoints = std::max(0, _points);
}

void Profile::setCoins(int _coins)
{
    mCoins = std::max(0, _coins);
}

void Profile::setMissionsCleared(int _count)
{
    mMissionsCleared = std::max(0, _count);
}

void Profile::setMissionsFailed(int _count)
{
    mMissionsFailed = std::max(0, _count);
}

void Profile::setPlayerLevel(int _level)
{
    mPlayerLevel = std::max(1, _level);
}

void Profile::setPlayerExp(int _exp)
{
    mPlayerExp = std::max(0, _exp);
}

void Profile::setPlayerAbility(ABILITY_TYPE _ability)
{
    const int val = static_cast<int>(_ability);
    if (val >= 0 && val < static_cast<int>(ABILITY_TYPE_NUMBER))
    {
        mPlayerAbility = _ability;
    }
}

SKILL_ID Profile::getPlayerSkill(int _slot) const
{
    if (_slot < 0 || _slot >= SKILL_SLOT_COUNT)
    {
        return SKILL_NONE;
    }
    return mPlayerSkills[_slot];
}

void Profile::setPlayerSkill(int _slot, SKILL_ID _skillId)
{
    if (_slot < 0 || _slot >= SKILL_SLOT_COUNT)
    {
        return;
    }
    const int val = static_cast<int>(_skillId);
    if (val >= 0 && val < static_cast<int>(SKILL_ID_NUMBER))
    {
        mPlayerSkills[_slot] = _skillId;
    }
}

std::vector<RosterMember> Profile::getActivePartners() const
{
    std::vector<RosterMember> active;
    for (int idx : mActivePartnerIndices)
    {
        if (idx >= 0 && idx < static_cast<int>(mRoster.size()))
        {
            active.push_back(mRoster[idx]);
        }
    }
    return active;
}

bool Profile::isActivePartner(size_t _rosterIndex) const
{
    const int target = static_cast<int>(_rosterIndex);
    return std::find(mActivePartnerIndices.begin(), mActivePartnerIndices.end(), target) != mActivePartnerIndices.end();
}

bool Profile::toggleActivePartner(size_t _rosterIndex)
{
    if (_rosterIndex >= mRoster.size())
    {
        return false;
    }

    const int target = static_cast<int>(_rosterIndex);
    auto it = std::find(mActivePartnerIndices.begin(), mActivePartnerIndices.end(), target);
    if (it != mActivePartnerIndices.end())
    {
        mActivePartnerIndices.erase(it);
        return true;
    }

    if (static_cast<int>(mActivePartnerIndices.size()) >= MAX_PARTY_PARTNERS)
    {
        return false;
    }

    mActivePartnerIndices.push_back(target);
    return true;
}

void Profile::setActivePartnerIndices(const std::vector<int>& _indices)
{
    mActivePartnerIndices.clear();
    for (int idx : _indices)
    {
        if (idx < 0 || idx >= static_cast<int>(mRoster.size()))
        {
            continue;
        }
        if (std::find(mActivePartnerIndices.begin(), mActivePartnerIndices.end(), idx) != mActivePartnerIndices.end())
        {
            continue;
        }
        mActivePartnerIndices.push_back(idx);
        if (static_cast<int>(mActivePartnerIndices.size()) >= MAX_PARTY_PARTNERS)
        {
            break;
        }
    }
}

void Profile::clearRoster()
{
    mRoster.clear();
    mActivePartnerIndices.clear();
}

bool Profile::addRosterMember(const RosterMember& _member)
{
    if (static_cast<int>(mRoster.size()) >= MAX_ROSTER_SIZE)
    {
        return false;
    }

    RosterMember sanitized = _member;
    const int speciesInt = std::clamp(static_cast<int>(sanitized.species), 0, static_cast<int>(PARTNER_SPECIES_COUNT) - 1);
    sanitized.species = static_cast<PARTNER_SPECIES>(speciesInt);
    if (sanitized.name.empty())
    {
        sanitized.name = Partner::GetSpeciesInfo(sanitized.species).name;
    }
    sanitized.level = std::max(1, sanitized.level);
    sanitized.exp = std::max(0, sanitized.exp);

    mRoster.push_back(sanitized);
    return true;
}

bool Profile::recruitPartner(PARTNER_SPECIES _species, const std::string& _customName)
{
    const PartnerSpeciesInfo& info = Partner::GetSpeciesInfo(_species);
    RosterMember member;
    member.species = info.species;
    member.name = _customName.empty() ? info.name : _customName;
    member.level = 1;
    member.exp = 0;
    member.ability = info.ability;
    member.skill1 = info.skill1;
    member.skill2 = info.skill2;
    return addRosterMember(member);
}

bool Profile::addPartnerExp(size_t _rosterIndex, int _exp)
{
    if (_rosterIndex >= mRoster.size() || _exp <= 0)
    {
        return false;
    }

    RosterMember& member = mRoster[_rosterIndex];
    member.exp += _exp;
    bool leveledUp = false;
    while (member.exp >= getPartnerExpToNextLevel(member.level))
    {
        member.exp -= getPartnerExpToNextLevel(member.level);
        member.level++;
        leveledUp = true;
    }
    return leveledUp;
}

namespace
{
/// @brief 灯火の工房の強化1種類ぶんの定義
struct UpgradeSpec
{
    const char* name;
    const char* description;
    int maxLevel;
    int baseCost;   // n 段階目の値段 = baseCost * n
};

const UpgradeSpec& upgradeSpec(UPGRADE_TYPE _type)
{
    // UPGRADE_TYPE の並びと一致させる
    static const std::array<UpgradeSpec, UPGRADE_TYPE_NUMBER> specs = {{
        {"丈夫な外套", "最大HPが 8 増える", 10, 120},
        {"研ぎなおし", "STRが 1 上がる", 10, 150},
        {"当て革", "VITが 1 上がる", 10, 150},
        {"大きな油つぼ", "ランタンに入る油が 15 増える", 5, 180},
        {"縫い足した鞄", "持てる道具が 2 つ増える", 5, 220},
        {"おそろいの鈴", "仲間の HP・STR・VIT が 4% 上がる", 8, 200},
    }};
    const int index = std::clamp(static_cast<int>(_type), 0, static_cast<int>(UPGRADE_TYPE_NUMBER) - 1);
    return specs[static_cast<size_t>(index)];
}
} // namespace

int Profile::getUpgradeLevel(UPGRADE_TYPE _type) const
{
    const auto index = static_cast<size_t>(_type);
    return index < mUpgrades.size() ? mUpgrades[index] : 0;
}

void Profile::setUpgradeLevel(UPGRADE_TYPE _type, int _level)
{
    const auto index = static_cast<size_t>(_type);
    if (index < mUpgrades.size())
    {
        mUpgrades[index] = std::clamp(_level, 0, getUpgradeMaxLevel(_type));
    }
}

int Profile::getUpgradeMaxLevel(UPGRADE_TYPE _type)
{
    return upgradeSpec(_type).maxLevel;
}

std::string Profile::getUpgradeName(UPGRADE_TYPE _type)
{
    return upgradeSpec(_type).name;
}

std::string Profile::getUpgradeDescription(UPGRADE_TYPE _type)
{
    return upgradeSpec(_type).description;
}

int Profile::getUpgradeCost(UPGRADE_TYPE _type) const
{
    const int level = getUpgradeLevel(_type);
    return level >= getUpgradeMaxLevel(_type) ? 0 : upgradeSpec(_type).baseCost * (level + 1);
}

bool Profile::buyUpgrade(UPGRADE_TYPE _type)
{
    const int cost = getUpgradeCost(_type);
    if (cost <= 0 || mCoins < cost)
    {
        return false;
    }
    mCoins -= cost;
    setUpgradeLevel(_type, getUpgradeLevel(_type) + 1);
    return true;
}

int Profile::getMaxOil() const
{
    return OIL_MAX + getUpgradeLevel(UPGRADE_OIL) * UPGRADE_OIL_PER_LEVEL;
}

int Profile::getBagCapacity() const
{
    return BAG_CAPACITY + getUpgradeLevel(UPGRADE_BAG) * UPGRADE_BAG_PER_LEVEL;
}

int Profile::getBondPercent() const
{
    return getUpgradeLevel(UPGRADE_BOND) * UPGRADE_BOND_PERCENT_PER_LEVEL;
}

bool Profile::buyItem(ITEM_TYPE _type, int _count)
{
    const int price = Item::getPriceForType(_type) * _count;
    if (_count <= 0 || price <= 0 || mCoins < price)
    {
        return false;
    }
    mCoins -= price;
    addStorageItem(_type, _count);
    return true;
}

std::vector<ITEM_TYPE> Profile::getShopItems(KEEPER_RANK _rank)
{
    std::vector<ITEM_TYPE> items = {
        ITEM_FIREFLY_BERRY, ITEM_HEAL_SMALL, ITEM_LAMP_OIL, ITEM_FEATHER_DART, ITEM_CLEAR_WATER, ITEM_FIRECRACKER
    };
    const auto stock = [&](KEEPER_RANK _required, std::initializer_list<ITEM_TYPE> _types) {
        if (_rank >= _required)
        {
            items.insert(items.end(), _types);
        }
    };
    stock(RANK_WICK, {ITEM_AMBER_PLUM, ITEM_HEAL_MEDIUM, ITEM_LEAP_MIRROR, ITEM_STAR_CHART});
    stock(RANK_CANDLE, {ITEM_FINE_LAMP_OIL, ITEM_LULLABY_BOX, ITEM_ICE_BALL, ITEM_HOMING_THREAD});
    stock(RANK_LANTERN, {ITEM_SWIFT_CANDY, ITEM_HUSH_BELL, ITEM_CALLING_WHISTLE, ITEM_PARTY_STEW});
    stock(RANK_BONFIRE, {ITEM_HEAL_LARGE, ITEM_WIND_SPRING, ITEM_POWER_TEA, ITEM_GUARD_TEA});
    stock(RANK_LIGHTHOUSE, {ITEM_LIFE_EMBER});
    return items;
}

int Profile::getMissionClearCount(size_t _missionIndex) const
{
    return _missionIndex < mMissionClears.size() ? mMissionClears[_missionIndex] : 0;
}

void Profile::setMissionClearCount(size_t _missionIndex, int _count)
{
    if (_missionIndex < mMissionClears.size())
    {
        mMissionClears[_missionIndex] = std::max(0, _count);
    }
}

int Profile::getEnemyDefeatCount(ENEMY_TYPE _type) const
{
    const auto index = static_cast<size_t>(_type);
    return index < mEnemyDefeats.size() ? mEnemyDefeats[index] : 0;
}

void Profile::setEnemyDefeatCount(ENEMY_TYPE _type, int _count)
{
    const auto index = static_cast<size_t>(_type);
    if (index < mEnemyDefeats.size())
    {
        mEnemyDefeats[index] = std::max(0, _count);
    }
}

void Profile::setBestDepth(int _depth)
{
    mBestDepth = std::max(0, _depth);
}
