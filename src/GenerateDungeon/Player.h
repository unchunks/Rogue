#pragma once

#include "Character.h"

class Player : public Character
{
public:
    Player(int _x, int _y, int _maxHP, int _STR, int _VIT);

    bool levelUp(int _exp);
    void reset();
    void applyMetaStats(int _level, int _exp, int _maxHP, int _STR, int _VIT);

    // P8: おなか（満腹度）
    int getBelly() const { return mBelly; }
    int getMaxBelly() const { return BELLY_MAX; }
    void setBelly(int _belly);
    /// @brief 満腹度を回復し、実際の回復量を返す（リンゴ等のアイテムから利用可能）
    int restoreBelly(int _amount);
    bool isStarving() const { return mBelly <= 0; }

    int level;
    int exp;

private:
    int mBelly = BELLY_MAX;
};
