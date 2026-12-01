#pragma once

#include <string>
#include <vector>

#include "GenerateDungeon/Enum.h"

/// @brief 拠点（Profile）に永続保存される仲間ポケモン情報
struct RosterMember
{
    PARTNER_SPECIES species = SPECIES_PIKACHU;
    std::string name = "ピカチュウ";
    int level = 1;
    int exp = 0;
    ABILITY_TYPE ability = ABILITY_SWIFT;
    SKILL_ID skill1 = SKILL_THUNDER_SHOCK;
    SKILL_ID skill2 = SKILL_THUNDERBOLT;
};

/// @brief ミッション勝利時の仲間レベルアップ内訳
struct PartnerLevelUpInfo
{
    std::string name;
    int oldLevel = 1;
    int newLevel = 1;
};
