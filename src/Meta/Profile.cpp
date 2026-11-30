#include "Meta/Profile.h"

#include <algorithm>

Profile::Profile()
{
    reset();
}

void Profile::reset()
{
    mRank = RANK_NORMAL;
    mRankPoints = 0;
    mCoins = 0;
    mMissionsCleared = 0;
    mMissionsFailed = 0;
    mPlayerLevel = 1;
    mPlayerExp = 0;
    mStorageItems.fill(0);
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

RESCUE_RANK Profile::computeRankForPoints(int _points)
{
    RESCUE_RANK result = RANK_NORMAL;
    for (int r = 0; r < static_cast<int>(RANK_COUNT); ++r)
    {
        const auto rank = static_cast<RESCUE_RANK>(r);
        if (_points >= getRankThreshold(rank))
        {
            result = rank;
        }
    }
    return result;
}

std::string Profile::getRankName(RESCUE_RANK _rank)
{
    switch (_rank)
    {
    case RANK_NORMAL:   return "ノーマル";
    case RANK_BRONZE:   return "ブロンズ";
    case RANK_SILVER:   return "シルバー";
    case RANK_GOLD:     return "ゴールド";
    case RANK_PLATINUM: return "プラチナ";
    case RANK_DIAMOND:  return "ダイヤモンド";
    case RANK_MASTER:   return "マスター";
    default:            return "ノーマル";
    }
}

int Profile::getRankThreshold(RESCUE_RANK _rank)
{
    switch (_rank)
    {
    case RANK_NORMAL:   return RANK_THRESHOLD_NORMAL;
    case RANK_BRONZE:   return RANK_THRESHOLD_BRONZE;
    case RANK_SILVER:   return RANK_THRESHOLD_SILVER;
    case RANK_GOLD:     return RANK_THRESHOLD_GOLD;
    case RANK_PLATINUM: return RANK_THRESHOLD_PLATINUM;
    case RANK_DIAMOND:  return RANK_THRESHOLD_DIAMOND;
    case RANK_MASTER:   return RANK_THRESHOLD_MASTER;
    default:            return RANK_THRESHOLD_NORMAL;
    }
}

int Profile::getNextRankThreshold() const
{
    const int nextIndex = static_cast<int>(mRank) + 1;
    if (nextIndex >= static_cast<int>(RANK_COUNT))
    {
        return getRankThreshold(RANK_MASTER);
    }
    return getRankThreshold(static_cast<RESCUE_RANK>(nextIndex));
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

    const RESCUE_RANK computedRank = computeRankForPoints(mRankPoints);
    if (computedRank > mRank)
    {
        mRank = computedRank;
    }
    _result.newRank = mRank;
    _result.rankedUp = (_result.newRank > _result.oldRank);

    _result.leveledUp = addExp(reward.exp);
    _result.newLevel = mPlayerLevel;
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
    return PLAYER_HP + (mPlayerLevel - 1) * LEVEL_UP_HP_BONUS;
}

int Profile::getPlayerSTR() const
{
    return PLAYER_STR + (mPlayerLevel - 1) * LEVEL_UP_STR_BONUS;
}

int Profile::getPlayerVIT() const
{
    return PLAYER_VIT + (mPlayerLevel - 1) * LEVEL_UP_VIT_BONUS;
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

void Profile::setRank(RESCUE_RANK _rank)
{
    const int r = std::clamp(static_cast<int>(_rank), 0, static_cast<int>(RANK_COUNT) - 1);
    mRank = static_cast<RESCUE_RANK>(r);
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
