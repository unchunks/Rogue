#include "Gameplay/Dungeon/HiddenItemSystem.h"

#include <algorithm>
#include <cmath>
#include <random>

#include "Core/GameEvents.h"

extern std::mt19937 random_engine;
extern std::uniform_int_distribution<int> random_num;

namespace
{
bool isForbiddenPos(Ivec2 _pos, const std::vector<Ivec2>& _forbidden)
{
    for (const auto& f : _forbidden)
    {
        if (f == _pos)
        {
            return true;
        }
    }
    return false;
}
} // namespace

void HiddenItemSystem::Clear()
{
    mHiddenItems.clear();
}

void HiddenItemSystem::AddHiddenItem(ITEM_TYPE _type, Ivec2 _pos)
{
    mHiddenItems.push_back(HiddenItemEntry{_type, _pos});
}

bool HiddenItemSystem::hasHiddenItemAt(Ivec2 _pos) const
{
    for (const auto& entry : mHiddenItems)
    {
        if (entry.pos == _pos)
        {
            return true;
        }
    }
    return false;
}

void HiddenItemSystem::RevealAll(const RevealItemFunc& _onReveal)
{
    for (const HiddenItemEntry& entry : mHiddenItems)
    {
        _onReveal(entry.type, entry.pos);
    }
    mHiddenItems.clear();
}

void HiddenItemSystem::InitFloor(
    int _floorNum,
    const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
    const std::vector<Ivec2>& _forbiddenPositions,
    const RandomPosFunc& _getRandomPos)
{
    (void)_floorNum;
    mHiddenItems.clear();
    if (!_getRandomPos)
    {
        return;
    }

    const int span = std::max(1, HIDDEN_ITEM_MAX_PER_FLOOR - HIDDEN_ITEM_MIN_PER_FLOOR + 1);
    const int targetCount = HIDDEN_ITEM_MIN_PER_FLOOR + (random_num(random_engine) % span);

    constexpr int MAX_ATTEMPTS = 200;
    int attempts = 0;
    while (static_cast<int>(mHiddenItems.size()) < targetCount && attempts < MAX_ATTEMPTS)
    {
        ++attempts;
        Ivec2 pos = _getRandomPos();
        if (pos.x < 0 || pos.x >= FLOOR_W || pos.y < 0 || pos.y >= FLOOR_H)
        {
            continue;
        }
        if (_floor[pos.y][pos.x] != FLOOR)
        {
            continue;
        }
        if (isForbiddenPos(pos, _forbiddenPositions) || hasHiddenItemAt(pos))
        {
            continue;
        }

        const int roll = random_num(random_engine) % 100;
        ITEM_TYPE type = ITEM_HEAL_SMALL;
        if (roll >= 80)
        {
            type = ITEM_HEAL_LARGE;
        }
        else if (roll >= 45)
        {
            type = ITEM_HEAL_MEDIUM;
        }
        mHiddenItems.push_back(HiddenItemEntry{type, pos});
    }
}

int HiddenItemSystem::TryRevealAdjacent(
    Ivec2 _centerPos,
    int _chancePercent,
    const RevealItemFunc& _onReveal,
    EventBus* _eventBus)
{
    int revealed = 0;
    for (auto it = mHiddenItems.begin(); it != mHiddenItems.end();)
    {
        const Ivec2 p = it->pos;
        if (std::abs(p.x - _centerPos.x) <= 1 && std::abs(p.y - _centerPos.y) <= 1 &&
            (random_num(random_engine) % 100) < _chancePercent)
        {
            const ITEM_TYPE foundType = it->type;
            it = mHiddenItems.erase(it);
            ++revealed;
            if (_onReveal)
            {
                _onReveal(foundType, p);
            }
            if (_eventBus)
            {
                _eventBus->Publish(LogMessageEvent{"かくし道具を みつけた！"});
            }
        }
        else
        {
            ++it;
        }
    }
    return revealed;
}
