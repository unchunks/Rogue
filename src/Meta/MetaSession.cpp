#include "Meta/MetaSession.h"

#include <algorithm>

#include "GenerateDungeon/Item.h"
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
    _player.setAbility(mProfile.getPlayerAbility());
    for (int slot = 0; slot < SKILL_SLOT_COUNT; ++slot)
    {
        _player.setSkillSlot(slot, mProfile.getPlayerSkill(slot));
    }
}

std::vector<Partner> MetaSession::createActivePartners(const std::vector<SDL_Rect>& _spriteClips) const
{
    std::vector<Partner> partners;
    const auto& roster = mProfile.getRoster();
    const auto& activeIndices = mProfile.getActivePartnerIndices();

    for (int idx : activeIndices)
    {
        if (idx < 0 || idx >= static_cast<int>(roster.size()))
        {
            continue;
        }
        Partner p(roster[idx], idx);
        if (!_spriteClips.empty())
        {
            p.sprile_clips = _spriteClips;
        }
        partners.push_back(std::move(p));
        if (static_cast<int>(partners.size()) >= MAX_PARTY_PARTNERS)
        {
            break;
        }
    }
    return partners;
}

void MetaSession::loadStorageToInventory(int _inventory[ITEM_TYPE_NUMBER]) const
{
    mStoredOverflow.fill(0);
    if (!_inventory)
    {
        return;
    }

    ItemInventory bag;
    for (int i = 0; i < static_cast<int>(ITEM_TYPE_NUMBER); ++i)
    {
        const ITEM_TYPE type = static_cast<ITEM_TYPE>(i);
        const int stored = mProfile.getStorageCount(type);
        int taken = 0;
        if (stored > 0 && !Item::isCurrency(type))
        {
            if (Item::isStackable(type))
            {
                const int want = std::min(stored, IRON_THORN_MAX_STACK);
                if (bag.add(type, want))
                {
                    taken = want;
                }
            }
            else
            {
                for (int n = 0; n < stored; ++n)
                {
                    if (!bag.add(type, 1))
                    {
                        break;
                    }
                    taken++;
                }
            }
        }
        _inventory[i] = taken;
        mStoredOverflow[i] = std::max(0, stored - taken);
    }
}

void MetaSession::loadStorageToInventory(ItemInventory& _inventory) const
{
    int arr[ITEM_TYPE_NUMBER] = {0};
    loadStorageToInventory(arr);
    _inventory.loadFromArray(arr);
}

void MetaSession::recordVictory(const Mission& _mission, int _floorReached, const int _inventory[ITEM_TYPE_NUMBER], int _collectedCoins, const std::vector<PARTNER_SPECIES>& _pendingRecruits)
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

    for (PARTNER_SPECIES species : _pendingRecruits)
    {
        if (mProfile.recruitPartner(species))
        {
            result.recruitedNames.push_back(Partner::GetSpeciesInfo(species).name);
        }
    }

    const int floorCoins = std::max(0, _collectedCoins);
    if (floorCoins > 0)
    {
        mProfile.setCoins(mProfile.getCoins() + floorCoins);
        result.dungeonCoinsFound = floorCoins;
        result.coinsEarned += floorCoins;
    }

    if (_inventory)
    {
        for (int i = 0; i < static_cast<int>(ITEM_TYPE_NUMBER); ++i)
        {
            const ITEM_TYPE type = static_cast<ITEM_TYPE>(i);
            if (!Item::isCurrency(type))
            {
                mProfile.setStorageCount(type, mStoredOverflow[i] + std::max(0, _inventory[i]));
            }
        }
    }
    mStoredOverflow.fill(0);

    mLastResult = result;
    save();
}

void MetaSession::recordVictory(const Mission& _mission, int _floorReached, const ItemInventory& _inventory, int _collectedCoins, const std::vector<PARTNER_SPECIES>& _pendingRecruits)
{
    int arr[ITEM_TYPE_NUMBER] = {0};
    _inventory.copyToArray(arr);
    recordVictory(_mission, _floorReached, arr, _collectedCoins, _pendingRecruits);
}

void MetaSession::recordEscape(const ItemInventory& _inventory, int _collectedCoins)
{
    const int floorCoins = std::max(0, _collectedCoins);
    if (floorCoins > 0)
    {
        mProfile.setCoins(mProfile.getCoins() + floorCoins);
    }
    for (int i = 0; i < static_cast<int>(ITEM_TYPE_NUMBER); ++i)
    {
        const ITEM_TYPE type = static_cast<ITEM_TYPE>(i);
        if (!Item::isCurrency(type))
        {
            mProfile.setStorageCount(type, mStoredOverflow[i] + _inventory.getCount(type));
        }
    }
    mStoredOverflow.fill(0);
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

    mStoredOverflow.fill(0);
    mProfile.applyMissionDefeat(result);
    mLastResult = result;
    save();
}
