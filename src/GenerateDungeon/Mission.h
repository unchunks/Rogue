#pragma once
#include <string>

#include "Enum.h"

class Dungeon;

/// @brief 依頼ごとの迷宮の性質
struct MissionTraits
{
    REALM_TYPE realm = REALM_FOREST;
    ENEMY_TYPE boss = ENEMY_TYPE_NUMBER;    // 最後の階で待つ主（ENEMY_TYPE_NUMBER なら いない）
    int threat = 0;                         // 影の強さの底上げ
    bool bossRush = false;                  // 階ごとに主と戦う
    bool endless = false;                   // 倒れるか帰るまで どこまでも続く
    int turnsPerFloor = 0;                  // 階を降りるたびに増える残りターン
};

class Mission
{
public:
    Mission();
    Mission(int _rescueTarget, int _turnLimit, int _floorCount, const std::string& _name);
    Mission(int _rescueTarget, int _turnLimit, int _floorCount, const std::string& _name, const MissionTraits& _traits);

    int getRescueTarget() const { return mRescueTarget; }
    int getTurnLimit() const { return mTurnLimit; }
    int getFloorCount() const { return mFloorCount; }
    const std::string& getName() const { return mName; }
    const MissionTraits& getTraits() const { return mTraits; }
    bool isEndless() const { return mTraits.endless; }

    int getRescuedCount() const { return mRescuedCount; }
    void addRescue() { mRescuedCount++; }
    /// @brief 迷い子を全員見つけ、主がいる依頼では主も倒したか（底なしの夜は終わらない）
    bool isComplete() const;

    /// @brief 主を倒したことを記録する
    void markBossDefeated() { mBossDefeated++; }
    int getBossDefeatedCount() const { return mBossDefeated; }
    /// @brief 依頼を終えるまでに倒す必要がある主の数
    int getBossTarget() const;

    int getTurnCount() const { return mTurnCount; }
    int& getTurnCountRef() { return mTurnCount; }
    void advanceTurn() { mTurnCount++; }
    bool isTurnLimitReached() const { return mTurnCount >= mTurnLimit; }
    int getRemainingTurns() const { return mTurnLimit - mTurnCount; }
    /// @brief 残りターンを増やす（底なしの夜で階を降りたとき）
    void extendTurns(int _turns) { mTurnLimit += _turns; }

    /// @brief 指定した階の土地・主・影の強さを返す
    REALM_TYPE getRealmForFloor(int _floor) const;
    ENEMY_TYPE getBossForFloor(int _floor) const;
    int getThreatForFloor(int _floor) const;
    /// @brief 指定した階にいる影の数（主を除く）を返す
    int getEnemyCountForFloor(int _floor) const;
    /// @brief 指定した階に現れる迷い子の人数を返す（最後の一人は必ず最後の階で待つ）
    int getLostOnesForFloor(int _floor) const;

    void reset();

    friend class Dungeon;

private:
    std::string mName = "灯守の見回り";
    int mRescueTarget = 3;   // 見つける迷い子の人数
    int mTurnLimit = 200;    // 帰り火が消えるまでのターン数
    int mFloorCount = 5;     // 階数
    int mRescuedCount = 0;   // 見つけた人数
    int mTurnCount = 0;      // 経過ターン数
    int mBossDefeated = 0;   // 倒した主の数
    MissionTraits mTraits;
};
