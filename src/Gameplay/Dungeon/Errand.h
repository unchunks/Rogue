#pragma once

#include <string>

#include "GenerateDungeon/Mission.h"

/// @brief ことづて。依頼とは別に、出発のたびに1つ頼まれること
enum ERRAND_TYPE
{
    ERRAND_NONE = 0,
    ERRAND_SHADOWS,     // 影を しずめる
    ERRAND_SWIFT,       // 帰り火を のこして もどる
    ERRAND_NAMED,       // 名うての影を 倒す
    ERRAND_CAREFUL,     // 罠を 踏まない
    ERRAND_FRUGAL,      // 道具を あまり使わない
    ERRAND_WANDER,      // 寄り道の場所を たずねる
    ERRAND_TOGETHER,    // 仲間を 倒れさせない
    ERRAND_COINS,       // ルクを 拾う
    ERRAND_LAMPS,       // 道灯を ともす

    ERRAND_TYPE_COUNT
};

class Errand
{
public:
    Errand() = default;

    /// @brief 依頼と乱数から、頼まれることを決める（底なしの夜では頼まれない）
    static Errand Create(const Mission& _mission, bool _hasPartners, unsigned _roll);

    ERRAND_TYPE getType() const { return mType; }
    bool isActive() const { return mType != ERRAND_NONE; }
    int getGoal() const { return mGoal; }
    int getReward() const { return mReward; }
    int getCount() const { return mCount; }

    /// @brief 数える種類のできごとを _amount だけ進める（ほかの種類なら何もしない）
    void note(ERRAND_TYPE _type, int _amount = 1);

    /// @brief いま終えたら果たしたことになるか
    bool isFulfilled(const Mission& _mission) const;
    /// @brief もう果たせなくなったか
    bool isBroken(const Mission& _mission) const;

    /// @brief 頼まれたことの文（「影を 12体 しずめてほしい」など）
    std::string getText() const;
    /// @brief 画面の端に出す短い進み具合
    std::string getProgress(const Mission& _mission) const;

private:
    /// @brief 数えすぎると果たせなくなる種類か
    bool isLimit() const { return mType == ERRAND_CAREFUL || mType == ERRAND_FRUGAL || mType == ERRAND_TOGETHER; }
    int turnsToSpare(const Mission& _mission) const;

    ERRAND_TYPE mType = ERRAND_NONE;
    int mGoal = 0;
    int mReward = 0;
    int mCount = 0;
};
