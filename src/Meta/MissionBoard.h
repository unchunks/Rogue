#pragma once

#include <string>
#include <vector>

#include "GenerateDungeon/Enum.h"
#include "GenerateDungeon/Mission.h"

/// @brief 依頼ボード上の1件の依頼情報
struct MissionOffer
{
    Mission mission;
    std::string title;
    std::string difficultyLabel;
    KEEPER_RANK requiredRank = RANK_SPARK;
    int bonusMultiplierPercent = 100;
    std::string client;     // 依頼主
    std::string story;      // 依頼の手紙
    std::string clearText;  // 果たしたあとの言葉
};

/// @brief 灯守の宿で受けられる依頼の一覧を生成する
class MissionBoard
{
public:
    static std::vector<MissionOffer> getAvailableMissions();
};
