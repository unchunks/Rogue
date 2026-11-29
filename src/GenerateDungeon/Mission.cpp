#include "Mission.h"

Mission::Mission()
    : mName("rescue")
    , mRescueTarget(3)
    , mTurnLimit(200)
    , mFloorCount(5)
    , mRescuedCount(0)
    , mTurnCount(0)
{
}

Mission::Mission(int _rescueTarget, int _turnLimit, int _floorCount, const std::string& _name)
    : mName(_name)
    , mRescueTarget(_rescueTarget)
    , mTurnLimit(_turnLimit)
    , mFloorCount(_floorCount)
    , mRescuedCount(0)
    , mTurnCount(0)
{
}

void Mission::reset()
{
    mRescuedCount = 0;
    mTurnCount = 0;
}
