#pragma once

#include <string>
#include <vector>

#include "GenerateDungeon/Enum.h"
#include "GenerateDungeon/Mission.h"

/// @brief 依頼ボード上の1件の救助ミッション情報
struct MissionOffer
{
    Mission mission;
    std::string title;
    std::string difficultyLabel;
    RESCUE_RANK requiredRank = RANK_NORMAL;
    int bonusMultiplierPercent = 100;
};

/// @brief 救助基地で受注可能なミッション一覧を生成する
class MissionBoard
{
public:
    static std::vector<MissionOffer> getAvailableMissions();
};
