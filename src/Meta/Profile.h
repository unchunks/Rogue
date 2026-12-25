#pragma once

#include <array>
#include <string>
#include <vector>

#include "Gameplay/Party/PartyTypes.h"
#include "GenerateDungeon/Const.h"
#include "GenerateDungeon/Enum.h"
#include "GenerateDungeon/Mission.h"

/// @brief ミッション勝利時の報酬計算結果
struct RewardCalculation
{
    int coins = 0;
    int rankPoints = 0;
    int exp = 0;
};

/// @brief ミッション終了時の結果・報酬内訳
struct MissionResult
{
    bool valid = false;
    bool victory = false;
    std::string missionName;
    int rescueTarget = 0;
    int rescuedCount = 0;
    int turnsUsed = 0;
    int turnLimit = 0;
    int floorReached = 0;
    int totalFloors = 0;
    std::string defeatReason;

    int coinsEarned = 0;
    int dungeonCoinsFound = 0;
    int coinsLost = 0;
    int rankPointsEarned = 0;
    int expEarned = 0;

    bool rankedUp = false;
    KEEPER_RANK oldRank = RANK_SPARK;
    KEEPER_RANK newRank = RANK_SPARK;

    bool leveledUp = false;
    int oldLevel = 1;
    int newLevel = 1;

    std::string clearText;      // 依頼を果たしたあとの言葉
    std::string errandText;     // ことづての内容（なければ空）
    int errandCoins = 0;        // ことづてのお礼（果たせなければ 0）
    bool endless = false;       // 底なしの夜の記録か
    bool newBestDepth = false;  // 最深記録を更新したか
    int bestDepth = 0;

    std::vector<PartnerLevelUpInfo> partnerLevelUps;
    std::vector<std::string> recruitedNames;
};

/// @brief プレイヤーの永続メタプロフィール
class Profile
{
public:
    Profile();

    /// @brief プロフィールを初期状態にリセットする
    void reset();

    /// @brief 勝利報酬を計算する（純粋関数）
    static RewardCalculation calculateVictoryReward(
        int _rescuedCount,
        int _turnsUsed,
        int _turnLimit,
        int _floors,
        int _bonusMultiplierPercent = 100);

    /// @brief ポイントに応じた灯守ランクを返す
    static KEEPER_RANK computeRankForPoints(int _points);

    /// @brief ランクの日本語名称を返す
    static std::string getRankName(KEEPER_RANK _rank);

    /// @brief ランク到達に必要な累計ポイントを返す
    static int getRankThreshold(KEEPER_RANK _rank);

    /// @brief 勝利結果を適用し、報酬・ランク・レベルを計算する
    void applyMissionVictory(MissionResult& _result, int _bonusMultiplierPercent = 100);

    /// @brief 敗北結果を適用する（所持ルクを半分失う）
    void applyMissionDefeat(MissionResult& _result);

    /// @brief 経験値を加算し、レベルアップしたらtrueを返す
    bool addExp(int _exp);

    KEEPER_RANK getRank() const { return mRank; }
    int getRankPoints() const { return mRankPoints; }
    int getNextRankThreshold() const;
    int getCoins() const { return mCoins; }
    int getMissionsCleared() const { return mMissionsCleared; }
    int getMissionsFailed() const { return mMissionsFailed; }
    int getPlayerLevel() const { return mPlayerLevel; }
    int getPlayerExp() const { return mPlayerExp; }
    int getExpToNextLevel() const { return mPlayerLevel * PLAYER_EXP; }

    int getPlayerMaxHP() const;
    int getPlayerSTR() const;
    int getPlayerVIT() const;

    int getStorageCount(ITEM_TYPE _type) const;
    void setStorageCount(ITEM_TYPE _type, int _count);
    void addStorageItem(ITEM_TYPE _type, int _delta);
    const std::array<int, ITEM_TYPE_NUMBER>& getStorageItems() const { return mStorageItems; }

    void setRank(KEEPER_RANK _rank);
    void setRankPoints(int _points);
    void setCoins(int _coins);
    void setMissionsCleared(int _count);
    void setMissionsFailed(int _count);
    void setPlayerLevel(int _level);
    void setPlayerExp(int _exp);

    /// @brief 灯火の工房の強化
    int getUpgradeLevel(UPGRADE_TYPE _type) const;
    void setUpgradeLevel(UPGRADE_TYPE _type, int _level);
    static int getUpgradeMaxLevel(UPGRADE_TYPE _type);
    static std::string getUpgradeName(UPGRADE_TYPE _type);
    static std::string getUpgradeDescription(UPGRADE_TYPE _type);
    /// @brief 次の段階へ強化するのに必要なルクを返す（上限なら 0）
    int getUpgradeCost(UPGRADE_TYPE _type) const;
    /// @brief ルクを払って1段階強化する。足りないか上限なら false
    bool buyUpgrade(UPGRADE_TYPE _type);
    int getMaxOil() const;
    int getBagCapacity() const;
    int getBondPercent() const;

    /// @brief よろず屋で道具を買い、倉庫へ入れる。ルクが足りなければ false
    bool buyItem(ITEM_TYPE _type, int _count = 1);
    /// @brief 灯守ランクに応じた、よろず屋の品ぞろえを返す
    static std::vector<ITEM_TYPE> getShopItems(KEEPER_RANK _rank);

    /// @brief 灯守の手帳（果たした依頼・倒した影・底なしの夜の最深記録）
    int getMissionClearCount(size_t _missionIndex) const;
    void setMissionClearCount(size_t _missionIndex, int _count);
    int getEnemyDefeatCount(ENEMY_TYPE _type) const;
    void setEnemyDefeatCount(ENEMY_TYPE _type, int _count);
    int getBestDepth() const { return mBestDepth; }
    void setBestDepth(int _depth);

    // 灯守の灯技・気質カスタマイズ
    ABILITY_TYPE getPlayerAbility() const { return mPlayerAbility; }
    void setPlayerAbility(ABILITY_TYPE _ability);
    SKILL_ID getPlayerSkill(int _slot) const;
    void setPlayerSkill(int _slot, SKILL_ID _skillId);
    const std::array<SKILL_ID, SKILL_SLOT_COUNT>& getPlayerSkills() const { return mPlayerSkills; }

    // 仲間ロスター・アクティブパーティー管理
    const std::vector<RosterMember>& getRoster() const { return mRoster; }
    const std::vector<int>& getActivePartnerIndices() const { return mActivePartnerIndices; }
    std::vector<RosterMember> getActivePartners() const;
    bool isActivePartner(size_t _rosterIndex) const;
    bool toggleActivePartner(size_t _rosterIndex);
    void setActivePartnerIndices(const std::vector<int>& _indices);
    void clearRoster();
    bool addRosterMember(const RosterMember& _member);
    bool recruitPartner(PARTNER_SPECIES _species, const std::string& _customName = "");
    bool addPartnerExp(size_t _rosterIndex, int _exp);
    static int getPartnerExpToNextLevel(int _level) { return std::max(1, _level) * PARTNER_EXP_PER_LEVEL; }

private:
    KEEPER_RANK mRank = RANK_SPARK;
    int mRankPoints = 0;
    int mCoins = 0;
    int mMissionsCleared = 0;
    int mMissionsFailed = 0;
    int mPlayerLevel = 1;
    int mPlayerExp = 0;
    ABILITY_TYPE mPlayerAbility = ABILITY_FLARE_UP;
    std::array<SKILL_ID, SKILL_SLOT_COUNT> mPlayerSkills{
        SKILL_LANTERN_BASH, SKILL_SPARK_NEEDLE, SKILL_HEAVEN_DRUM, SKILL_WARM_LIGHT
    };
    std::array<int, ITEM_TYPE_NUMBER> mStorageItems{};
    std::array<int, UPGRADE_TYPE_NUMBER> mUpgrades{};
    std::array<int, MAX_MISSION_KINDS> mMissionClears{};
    std::array<int, ENEMY_TYPE_NUMBER> mEnemyDefeats{};
    int mBestDepth = 0;
    std::vector<RosterMember> mRoster;
    std::vector<int> mActivePartnerIndices;
};
