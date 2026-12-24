#pragma once

#include <string>
#include <vector>

#include "Core/EventBus.h"
#include "Gameplay/Party/PartyTypes.h"
#include "GenerateDungeon/Enum.h"

/// @brief 迷い子の仲間勧誘判定・RosterMember 生成を担当するシステム
class RecruitmentSystem
{
public:
    /// @brief 乱数(0..99)に基づき、迷い子が仲間になりたがるか判定する
    static bool ShouldOfferToJoin(int _roll100, size_t _currentRosterCount, size_t _pendingCount);

    /// @brief 種族から初期状態の RosterMember を構築する
    static RosterMember BuildRosterMember(PARTNER_SPECIES _species, const std::string& _customName = "");

    /// @brief 迷い子を見つけた時に勧誘ロールを行い、成立したらログ・イベント出力して保留リストへ追加する
    static bool TryQueueRecruitOnRescue(
        const std::string& _rescuedName,
        size_t _currentRosterCount,
        std::vector<PARTNER_SPECIES>& _pendingRecruits,
        EventBus* _eventBus = nullptr
    );

    /// @brief もう宿に仲間がいる種族の迷い子が、お礼にくれる道具を選ぶ
    static ITEM_TYPE PickThanksGift(int _roll);
};
