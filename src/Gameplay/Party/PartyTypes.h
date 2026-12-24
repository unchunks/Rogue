#pragma once

#include <string>
#include <vector>

#include "GenerateDungeon/Enum.h"

/// @brief 拠点（Profile）に永続保存される仲間情報
struct RosterMember
{
    PARTNER_SPECIES species = SPECIES_THUNDER_OWL;
    std::string name = "ナルカ";
    int level = 1;
    int exp = 0;
    ABILITY_TYPE ability = ABILITY_QUICK_STEP;
    SKILL_ID skill1 = SKILL_SPARK_NEEDLE;
    SKILL_ID skill2 = SKILL_HEAVEN_DRUM;
};

/// @brief ミッション勝利時の仲間レベルアップ内訳
struct PartnerLevelUpInfo
{
    std::string name;
    int oldLevel = 1;
    int newLevel = 1;
};
