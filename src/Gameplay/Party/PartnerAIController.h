#pragma once

#include <vector>

#include "Ivec2.h"
#include "Core/EventBus.h"
#include "GenerateDungeon/Const.h"
#include "GenerateDungeon/Enemy.h"
#include "GenerateDungeon/Enum.h"
#include "GenerateDungeon/Partner.h"
#include "GenerateDungeon/Player.h"

enum class PartnerAction
{
    NONE = 0,
    WAIT,
    MOVE,
    ATTACK,
    SKILL
};

struct PartnerDecision
{
    PartnerAction action = PartnerAction::WAIT;
    Ivec2 targetTile{0, 0};
    DIRECTION dir = NO_DIRECTION;
    int skillSlot = -1;
};

/// @brief 仲間（パートナー）のAI行動・追従・敗北ルールを管理するコントローラ
class PartnerAIController
{
public:
    /// @brief リーダーのみが倒れたときに敗北とする PMD ルール判定
    static bool IsPartyDefeated(const Player& _leader);

    /// @brief パートナーの1ターン分の行動を決定する（テスト容易な純粋判定）
    static PartnerDecision DecideAction(
        const Partner& _partner,
        const Player& _leader,
        const std::vector<Partner>& _allPartners,
        const std::vector<Enemy>& _enemies,
        const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
        int _forcedSkillRoll = -1
    );

    /// @brief パートナー1体の行動を実行する（ワナは踏まない）
    static void UpdatePartner(
        Partner& _partner,
        const Player& _leader,
        const std::vector<Partner>& _allPartners,
        std::vector<Enemy>& _enemies,
        const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
        EventBus* _eventBus = nullptr
    );
};
