#pragma once
#include <string>

class Dungeon;

class Mission
{
public:
    Mission();
    Mission(int _rescueTarget, int _turnLimit, int _floorCount, const std::string& _name);

    int getRescueTarget() const { return mRescueTarget; }
    int getTurnLimit() const { return mTurnLimit; }
    int getFloorCount() const { return mFloorCount; }
    const std::string& getName() const { return mName; }

    int getRescuedCount() const { return mRescuedCount; }
    void addRescue() { mRescuedCount++; }
    bool isComplete() const { return mRescuedCount >= mRescueTarget; }

    int getTurnCount() const { return mTurnCount; }
    int& getTurnCountRef() { return mTurnCount; }
    void advanceTurn() { mTurnCount++; }
    bool isTurnLimitReached() const { return mTurnCount >= mTurnLimit; }
    int getRemainingTurns() const { return mTurnLimit - mTurnCount; }

    void reset();

    friend class Dungeon;

private:
    std::string mName = "rescue";
    int mRescueTarget = 3;   // Number of Pokemon to rescue
    int mTurnLimit = 200;    // Turn limit
    int mFloorCount = 5;     // Number of floors
    int mRescuedCount = 0;   // Rescued so far
    int mTurnCount = 0;      // Turns used
};
