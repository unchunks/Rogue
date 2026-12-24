#include "Gameplay/Dungeon/ShadowNest.h"

#include <algorithm>
#include <random>

#include "Core/GameEvents.h"

extern std::mt19937 random_engine;
extern std::uniform_int_distribution<int> random_num;

void ShadowNest::Reset()
{
    mHasShadowNest = false;
    mTriggered = false;
    mRoom = Room{};
}

void ShadowNest::InitFloor(int _floorNum, const IDungeonGenerationStrategy& _generator, Ivec2 _playerStartPos)
{
    std::vector<Room> rooms;
    const int count = _generator.roomCount();
    rooms.reserve(std::max(0, count));
    for (int i = 0; i < count; ++i)
    {
        rooms.push_back(_generator.roomAt(i));
    }
    InitFloor(_floorNum, rooms, _playerStartPos);
}

void ShadowNest::InitFloor(int _floorNum, const std::vector<Room>& _rooms, Ivec2 _playerStartPos, int _forcedChancePercent)
{
    Reset();

    const int floorOffset = std::max(0, _floorNum - 1);
    const int chance = (_forcedChancePercent >= 0)
        ? _forcedChancePercent
        : std::min(SHADOW_NEST_MAX_CHANCE_PERCENT, SHADOW_NEST_BASE_CHANCE_PERCENT + floorOffset * SHADOW_NEST_FLOOR_CHANCE_STEP);

    if ((random_num(random_engine) % 100) >= chance)
    {
        return;
    }

    std::vector<Room> candidates;
    for (const auto& r : _rooms)
    {
        if (r.w < 3 || r.h < 3)
        {
            continue;
        }
        const bool containsStart = (_playerStartPos.x >= r.x && _playerStartPos.x < r.x + r.w &&
                                    _playerStartPos.y >= r.y && _playerStartPos.y < r.y + r.h);
        if (!containsStart)
        {
            candidates.push_back(r);
        }
    }

    if (candidates.empty())
    {
        return;
    }

    const int idx = random_num(random_engine) % static_cast<int>(candidates.size());
    mRoom = candidates[idx];
    mHasShadowNest = true;
    mTriggered = false;
}

bool ShadowNest::IsInsideRoom(Ivec2 _pos) const
{
    if (!mHasShadowNest)
    {
        return false;
    }
    return (_pos.x >= mRoom.x && _pos.x < mRoom.x + mRoom.w &&
            _pos.y >= mRoom.y && _pos.y < mRoom.y + mRoom.h);
}

bool ShadowNest::CheckAndTrigger(
    Ivec2 _playerPos,
    const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
    const IsOccupiedFunc& _isOccupied,
    const SpawnEnemyFunc& _spawnEnemyAt,
    EventBus* _eventBus)
{
    if (!mHasShadowNest || mTriggered || !IsInsideRoom(_playerPos))
    {
        return false;
    }

    mTriggered = true;

    std::vector<Ivec2> farTiles;
    std::vector<Ivec2> nearTiles;
    for (int y = mRoom.y; y < mRoom.y + mRoom.h; ++y)
    {
        for (int x = mRoom.x; x < mRoom.x + mRoom.w; ++x)
        {
            if (x < 0 || x >= FLOOR_W || y < 0 || y >= FLOOR_H)
            {
                continue;
            }
            if (_floor[y][x] != FLOOR)
            {
                continue;
            }
            Ivec2 p(x, y);
            if (p == _playerPos)
            {
                continue;
            }
            if (_isOccupied && _isOccupied(p))
            {
                continue;
            }
            if (std::abs(x - _playerPos.x) <= 1 && std::abs(y - _playerPos.y) <= 1)
            {
                nearTiles.push_back(p);
            }
            else
            {
                farTiles.push_back(p);
            }
        }
    }

    std::shuffle(farTiles.begin(), farTiles.end(), random_engine);
    std::shuffle(nearTiles.begin(), nearTiles.end(), random_engine);
    farTiles.insert(farTiles.end(), nearTiles.begin(), nearTiles.end());

    const int span = std::max(1, SHADOW_NEST_MAX_ENEMIES - SHADOW_NEST_MIN_ENEMIES + 1);
    const int desired = SHADOW_NEST_MIN_ENEMIES + (random_num(random_engine) % span);
    const int spawnCount = std::min(desired, static_cast<int>(farTiles.size()));

    for (int i = 0; i < spawnCount; ++i)
    {
        if (_spawnEnemyAt)
        {
            _spawnEnemyAt(farTiles[i]);
        }
    }

    if (_eventBus)
    {
        _eventBus->Publish(LogMessageEvent{"闇だまりだ！"});
        _eventBus->Publish(ShadowNestEvent{
            mRoom.x,
            mRoom.y,
            mRoom.w,
            mRoom.h,
            spawnCount,
            _playerPos.x,
            _playerPos.y
        });
    }

    return true;
}
