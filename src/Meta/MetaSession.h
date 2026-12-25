#pragma once

#include <array>
#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

#include "Gameplay/Dungeon/Errand.h"
#include "Gameplay/Items/ItemInventory.h"
#include "GenerateDungeon/Enum.h"
#include "GenerateDungeon/Mission.h"
#include "GenerateDungeon/Partner.h"
#include "GenerateDungeon/Player.h"
#include "Meta/MissionBoard.h"
#include "Meta/Profile.h"

/// @brief シーン間で共有するメタプログレス・選択ミッション・結果管理
class MetaSession
{
public:
    static MetaSession& Instance();

    bool load();
    bool save() const;
    void setSavePath(const std::filesystem::path& _path);
    const std::filesystem::path& getSavePath() const { return mSavePath; }

    Profile& getProfile() { return mProfile; }
    const Profile& getProfile() const { return mProfile; }

    const std::vector<MissionOffer>& getOffers() const { return mOffers; }
    size_t getSelectedIndex() const { return mSelectedIndex; }
    void selectNext();
    void selectPrev();
    bool selectIndex(size_t _idx);

    const MissionOffer& getSelectedOffer() const;
    bool isSelectedMissionUnlocked() const;
    bool isMissionUnlocked(size_t _idx) const;
    Mission getSelectedMission() const;

    /// @brief 選んでいる依頼に添えられた、ことづて（冒険の結果が出るまで変わらない）
    Errand getErrand() const;
    /// @brief 果たしたかどうかを控える。報酬は、続く recordVictory で足す
    void settleErrand(const Errand& _errand, bool _fulfilled);

    /// @brief プロフィールのレベル・ステータスをダンジョン開始時のプレイヤーへ適用する
    void applyProfileToPlayer(Player& _player) const;

    /// @brief 出撃中のパートナーインスタンスを生成する
    std::vector<Partner> createActivePartners() const;

    /// @brief 倉庫の道具をダンジョン所持品へ読み込む
    void loadStorageToInventory(int _inventory[ITEM_TYPE_NUMBER]) const;
    void loadStorageToInventory(ItemInventory& _inventory) const;

    /// @brief 勝利を記録し、報酬・倉庫更新・仲間加入・自動セーブを行う
    void recordVictory(const Mission& _mission, int _floorReached, const int _inventory[ITEM_TYPE_NUMBER], int _collectedCoins = 0, const std::vector<PARTNER_SPECIES>& _pendingRecruits = {});
    void recordVictory(const Mission& _mission, int _floorReached, const ItemInventory& _inventory, int _collectedCoins = 0, const std::vector<PARTNER_SPECIES>& _pendingRecruits = {});

    /// @brief 帰り糸等で途中脱出した際、所持品と拾得ルクを倉庫へ保存する
    void recordEscape(const ItemInventory& _inventory, int _collectedCoins = 0);

    /// @brief 底なしの夜からの帰還を記録する（見つけた人数と深さに応じて報酬を得る）
    void recordEndlessReturn(const Mission& _mission, int _floorReached, const ItemInventory& _inventory, int _collectedCoins = 0, const std::vector<PARTNER_SPECIES>& _pendingRecruits = {});

    /// @brief 倒した影を手帳に書きとめる（保存は冒険の終わりに行う）
    void noteEnemyDefeated(ENEMY_TYPE _type);

    /// @brief その種族がもう宿にいるか
    bool isSpeciesOnRoster(PARTNER_SPECIES _species) const;

    /// @brief 敗北を記録し、所持ルク半減・自動セーブを行う
    void recordDefeat(const Mission& _mission, int _floorReached, const std::string& _reason);

    const MissionResult& getLastResult() const { return mLastResult; }

private:
    MetaSession();

    Profile mProfile;
    std::vector<MissionOffer> mOffers;
    size_t mSelectedIndex = 0;
    MissionResult mLastResult;
    std::filesystem::path mSavePath;
    mutable std::array<int, ITEM_TYPE_NUMBER> mStoredOverflow{};
    unsigned mErrandSeed = 0;           // 冒険の結果が出るたびに変わる
    std::string mErrandText;            // 直前の冒険のことづて
    int mErrandCoins = 0;               // その報酬（果たせなければ 0）
};
