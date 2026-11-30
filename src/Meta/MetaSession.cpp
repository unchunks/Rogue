#include "Meta/MetaSession.h"

#include <algorithm>

#include "Meta/SaveManager.h"

MetaSession& MetaSession::Instance()
{
    static MetaSession instance;
    return instance;
}

MetaSession::MetaSession()
    : mOffers(MissionBoard::getAvailableMissions())
    , mSelectedIndex(0)
    , mSavePath(SaveManager::getDefaultSavePath())
{
}

bool MetaSession::load()
{
    return SaveManager::load(mProfile, mSavePath);
}

bool MetaSession::save() const
{
    return SaveManager::save(mProfile, mSavePath);
}

void MetaSession::setSavePath(const std::string& _path)
{
    mSavePath = _path;
}

void MetaSession::selectNext()
{
    if (mOffers.empty())
    {
        return;
    }
    mSelectedIndex = (mSelectedIndex + 1) % mOffers.size();
}

void MetaSession::selectPrev()
{
    if (mOffers.empty())
    {
        return;
    }
    mSelectedIndex = (mSelectedIndex + mOffers.size() - 1) % mOffers.size();
}

bool MetaSession::selectIndex(size_t _idx)
{
    if (_idx >= mOffers.size())
    {
        return false;
    }
    mSelectedIndex = _idx;
    return true;
}

const MissionOffer& MetaSession::getSelectedOffer() const
{
    return mOffers.at(mSelectedIndex);
}

bool MetaSession::isMissionUnlocked(size_t _idx) const
{
    if (_idx >= mOffers.size())
    {
        return false;
    }
    return mProfile.getRank() >= mOffers[_idx].requiredRank;
}

bool MetaSession::isSelectedMissionUnlocked() const
{
    return isMissionUnlocked(mSelectedIndex);
}

Mission MetaSession::getSelectedMission() const
{
    if (mOffers.empty())
    {
        return Mission();
    }
    return mOffers[mSelectedIndex].mission;
}

void MetaSession::applyProfileToPlayer(Player& _player) const
{
    _player.applyMetaStats(
        mProfile.getPlayerLevel(),
        mProfile.getPlayerExp(),
        mProfile.getPlayerMaxHP(),
        mProfile.getPlayerSTR(),
        mProfile.getPlayerVIT()
    );
}

void MetaSession::loadStorageToInventory(int _inventory[ITEM_TYPE_NUMBER]) const
{
    if (!_inventory)
    {
        return;
    }
    for (int i = 0; i < static_cast<int>(ITEM_TYPE_NUMBER); ++i)
    {
        _inventory[i] = mProfile.getStorageCount(static_cast<ITEM_TYPE>(i));
    }
}

void MetaSession::recordVictory(const Mission& _mission, int _floorReached, const int _inventory[ITEM_TYPE_NUMBER])
{
    MissionResult result;
    result.missionName = _mission.getName();
    result.rescueTarget = _mission.getRescueTarget();
    result.rescuedCount = _mission.getRescuedCount();
    result.turnsUsed = _mission.getTurnCount();
    result.turnLimit = _mission.getTurnLimit();
    result.floorReached = std::max(1, std::min(_floorReached, _mission.getFloorCount()));
    result.totalFloors = _mission.getFloorCount();

    const int bonusMult = mOffers.empty() ? 100 : mOffers[mSelectedIndex].bonusMultiplierPercent;
    mProfile.applyMissionVictory(result, bonusMult);

    if (_inventory)
    {
        for (int i = 0; i < static_cast<int>(ITEM_TYPE_NUMBER); ++i)
        {
            mProfile.setStorageCount(static_cast<ITEM_TYPE>(i), _inventory[i]);
        }
    }

    mLastResult = result;
    save();
}

void MetaSession::recordDefeat(const Mission& _mission, int _floorReached, const std::string& _reason)
{
    MissionResult result;
    result.missionName = _mission.getName();
    result.rescueTarget = _mission.getRescueTarget();
    result.rescuedCount = _mission.getRescuedCount();
    result.turnsUsed = _mission.getTurnCount();
    result.turnLimit = _mission.getTurnLimit();
    result.floorReached = std::max(1, _floorReached);
    result.totalFloors = _mission.getFloorCount();
    result.defeatReason = _reason;

    mProfile.applyMissionDefeat(result);
    mLastResult = result;
    save();
}
