#pragma once

#include "Character.h"

class Player : public Character
{
public:
    Player(int _x, int _y, int _maxHP, int _STR, int _VIT);

    bool levelUp(int _exp);
    void reset();
    /// @brief この冒険のあいだだけ STR/VIT を上げる（ちから茶・まもり茶）
    /// @brief 最大HPを増やし、増えたぶんだけ回復する
    void raiseMaxHP(int _amount) { maxHP += _amount; nowHP += _amount; }
    void boostStats(int _strBonus, int _vitBonus);
    void applyMetaStats(int _level, int _exp, int _maxHP, int _STR, int _VIT);

    // ランタンの油
    int getOil() const { return mOil; }
    int getMaxOil() const { return mMaxOil; }
    /// @brief 油つぼの大きさ（工房の強化で増える）を設定する
    void setMaxOil(int _maxOil);
    void setOil(int _oil);
    /// @brief 油の残量を回復し、実際の回復量を返す（灯り油等の道具から利用可能）
    int restoreOil(int _amount);
    bool isOutOfOil() const { return mOil <= 0; }

    int level;
    int exp;

private:
    int mOil = OIL_MAX;
    int mMaxOil = OIL_MAX;
};
