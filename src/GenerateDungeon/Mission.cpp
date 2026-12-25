#include "Mission.h"

#include <algorithm>
#include <array>

#include "Const.h"

namespace
{
constexpr int ENDLESS_REALM_FLOORS = 3;     // 底なしの夜で同じ土地が続く階数
constexpr int THREAT_FLOOR_STEP = 3;        // 何階ごとに影が1段強くなるか
constexpr int BOSS_KIND_COUNT = static_cast<int>(ENEMY_TYPE_NUMBER) - static_cast<int>(ENEMY_NORMAL_NUMBER);
}

Mission::Mission()
    : Mission(3, 200, 5, "灯守の見回り")
{
}

Mission::Mission(int _rescueTarget, int _turnLimit, int _floorCount, const std::string& _name)
    : Mission(_rescueTarget, _turnLimit, _floorCount, _name, MissionTraits{})
{
}

Mission::Mission(int _rescueTarget, int _turnLimit, int _floorCount, const std::string& _name, const MissionTraits& _traits)
    : mName(_name)
    , mRescueTarget(_rescueTarget)
    , mTurnLimit(_turnLimit)
    , mFloorCount(_floorCount)
    , mTraits(_traits)
{
}

bool Mission::isComplete() const
{
    return !mTraits.endless && mRescuedCount >= mRescueTarget && mBossDefeated >= getBossTarget();
}

int Mission::getBossTarget() const
{
    if (mTraits.endless)
    {
        return 0;
    }
    if (mTraits.bossRush)
    {
        return mFloorCount;
    }
    return mTraits.boss != ENEMY_TYPE_NUMBER ? 1 : 0;
}

REALM_TYPE Mission::getRealmForFloor(int _floor) const
{
    const int floorIndex = std::max(0, _floor - 1);
    if (mTraits.bossRush)
    {
        static constexpr std::array<REALM_TYPE, 6> lairs = {
            REALM_RUINS, REALM_MIST, REALM_DESERT, REALM_VOLCANO, REALM_ICE, REALM_CLOCKWORK
        };
        return lairs[static_cast<size_t>(floorIndex) % lairs.size()];
    }
    if (mTraits.endless)
    {
        return static_cast<REALM_TYPE>((floorIndex / ENDLESS_REALM_FLOORS) % static_cast<int>(REALM_TYPE_NUMBER));
    }
    return mTraits.realm;
}

ENEMY_TYPE Mission::getBossForFloor(int _floor) const
{
    const int first = static_cast<int>(ENEMY_NORMAL_NUMBER);
    if (mTraits.bossRush)
    {
        return static_cast<ENEMY_TYPE>(first + std::max(0, _floor - 1) % BOSS_KIND_COUNT);
    }
    if (mTraits.endless)
    {
        return (_floor > 0 && _floor % ENDLESS_BOSS_INTERVAL == 0)
            ? static_cast<ENEMY_TYPE>(first + (_floor / ENDLESS_BOSS_INTERVAL - 1) % BOSS_KIND_COUNT)
            : ENEMY_TYPE_NUMBER;
    }
    return (_floor >= mFloorCount) ? mTraits.boss : ENEMY_TYPE_NUMBER;
}

int Mission::getThreatForFloor(int _floor) const
{
    const int floorIndex = std::max(0, _floor - 1);
    return mTraits.threat + (mTraits.endless ? floorIndex : floorIndex / THREAT_FLOOR_STEP);
}

int Mission::getEnemyCountForFloor(int _floor) const
{
    const int limit = getBossForFloor(_floor) != ENEMY_TYPE_NUMBER ? ENEMY_COUNT_WITH_BOSS : ENEMY_COUNT_MAX;
    // 底なしの夜は影の強さが早く増すので、数は階の深さから決めて増えすぎないようにする
    const int step = mTraits.endless ? mTraits.threat + std::max(0, _floor - 1) / 2 : getThreatForFloor(_floor);
    return std::min(limit, ENEMY_COUNT_BASE + step / ENEMY_COUNT_THREAT_STEP);
}

int Mission::getLostOnesForFloor(int _floor) const
{
    if (mTraits.endless)
    {
        return 1;
    }
    const int remaining = std::max(0, mRescueTarget - mRescuedCount);
    if (_floor >= mFloorCount)
    {
        return remaining;
    }
    // この階までに見つけられる人数を階の深さに比例させ、最後の一人は最後の階に残す
    const int reachable = std::min(mRescueTarget - 1, (mRescueTarget * _floor + mFloorCount - 1) / mFloorCount);
    return std::max(0, reachable - mRescuedCount);
}

void Mission::reset()
{
    mRescuedCount = 0;
    mTurnCount = 0;
    mBossDefeated = 0;
}
