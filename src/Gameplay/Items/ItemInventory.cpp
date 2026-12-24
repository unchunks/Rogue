#include "Gameplay/Items/ItemInventory.h"

#include <algorithm>

#include "GenerateDungeon/Item.h"

ItemInventory::ItemInventory()
{
    clear();
}

void ItemInventory::clear()
{
    mCounts.fill(0);
}

void ItemInventory::setCapacity(int _capacity)
{
    mCapacity = std::max(1, _capacity);
}

int ItemInventory::computeSlotsFor(ITEM_TYPE _type, int _count)
{
    if (_count <= 0 || Item::isCurrency(_type))
    {
        return 0;
    }
    if (Item::isStackable(_type))
    {
        return 1 + (_count - 1) / FEATHER_DART_MAX_STACK;
    }
    return _count;
}

int ItemInventory::getCount(ITEM_TYPE _type) const
{
    const int idx = static_cast<int>(_type);
    if (idx < 0 || idx >= static_cast<int>(ITEM_TYPE_NUMBER))
    {
        return 0;
    }
    return mCounts[idx];
}

void ItemInventory::setCount(ITEM_TYPE _type, int _count)
{
    const int idx = static_cast<int>(_type);
    if (idx < 0 || idx >= static_cast<int>(ITEM_TYPE_NUMBER))
    {
        return;
    }
    if (Item::isCurrency(_type))
    {
        mCounts[idx] = 0;
        return;
    }
    mCounts[idx] = std::max(0, _count);
}

int ItemInventory::getUsedCapacity() const
{
    int used = 0;
    for (int i = 0; i < static_cast<int>(ITEM_TYPE_NUMBER); ++i)
    {
        used += computeSlotsFor(static_cast<ITEM_TYPE>(i), mCounts[i]);
    }
    return used;
}

int ItemInventory::getFreeCapacity() const
{
    return std::max(0, mCapacity - getUsedCapacity());
}

bool ItemInventory::isFull() const
{
    return getUsedCapacity() >= mCapacity;
}

bool ItemInventory::canAdd(ITEM_TYPE _type, int _amount) const
{
    if (_amount <= 0 || Item::isCurrency(_type))
    {
        return false;
    }
    const int idx = static_cast<int>(_type);
    if (idx < 0 || idx >= static_cast<int>(ITEM_TYPE_NUMBER))
    {
        return false;
    }

    const int current = mCounts[idx];
    const int next = current + _amount;
    if (Item::isStackable(_type) && next > FEATHER_DART_MAX_STACK)
    {
        return false;
    }

    const int currentSlots = computeSlotsFor(_type, current);
    const int nextSlots = computeSlotsFor(_type, next);
    const int usedAfter = getUsedCapacity() - currentSlots + nextSlots;
    return usedAfter <= mCapacity;
}

bool ItemInventory::add(ITEM_TYPE _type, int _amount)
{
    if (!canAdd(_type, _amount))
    {
        return false;
    }
    const int idx = static_cast<int>(_type);
    mCounts[idx] += _amount;
    return true;
}

bool ItemInventory::remove(ITEM_TYPE _type, int _amount)
{
    if (_amount <= 0)
    {
        return false;
    }
    const int idx = static_cast<int>(_type);
    if (idx < 0 || idx >= static_cast<int>(ITEM_TYPE_NUMBER))
    {
        return false;
    }
    if (mCounts[idx] < _amount)
    {
        return false;
    }
    mCounts[idx] -= _amount;
    return true;
}

int ItemInventory::getTotalItemCount() const
{
    int total = 0;
    for (int i = 0; i < static_cast<int>(ITEM_TYPE_NUMBER); ++i)
    {
        if (!Item::isCurrency(static_cast<ITEM_TYPE>(i)))
        {
            total += mCounts[i];
        }
    }
    return total;
}

std::vector<ITEM_TYPE> ItemInventory::getOwnedTypes() const
{
    std::vector<ITEM_TYPE> owned;
    for (int i = 0; i < static_cast<int>(ITEM_TYPE_NUMBER); ++i)
    {
        const ITEM_TYPE type = static_cast<ITEM_TYPE>(i);
        if (!Item::isCurrency(type) && mCounts[i] > 0)
        {
            owned.push_back(type);
        }
    }
    return owned;
}

void ItemInventory::loadFromArray(const int _arr[ITEM_TYPE_NUMBER])
{
    clear();
    if (!_arr)
    {
        return;
    }
    for (int i = 0; i < static_cast<int>(ITEM_TYPE_NUMBER); ++i)
    {
        const ITEM_TYPE type = static_cast<ITEM_TYPE>(i);
        if (Item::isCurrency(type))
        {
            continue;
        }
        const int count = std::max(0, _arr[i]);
        if (count == 0)
        {
            continue;
        }
        if (Item::isStackable(type))
        {
            const int toAdd = std::min(count, FEATHER_DART_MAX_STACK);
            add(type, toAdd);
        }
        else
        {
            for (int n = 0; n < count; ++n)
            {
                if (!add(type, 1))
                {
                    break;
                }
            }
        }
    }
}

void ItemInventory::copyToArray(int _arr[ITEM_TYPE_NUMBER]) const
{
    if (!_arr)
    {
        return;
    }
    for (int i = 0; i < static_cast<int>(ITEM_TYPE_NUMBER); ++i)
    {
        _arr[i] = mCounts[i];
    }
}
