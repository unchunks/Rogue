#pragma once

#include <string>

#include "GenerateDungeon/Enum.h"

/// @brief わざの範囲・形状
enum class SkillShape
{
    FRONT_TILE,   // 前方1マス
    LINE,         // 向いている方向に直線 N マス（最初の対象に命中）
    ADJACENT_ALL, // 周囲8マス全体
    SELF          // 自分自身
};

/// @brief わざの追加効果
enum class SkillEffect
{
    NONE,
    HEAL_SELF,
    STUN,
    KNOCKBACK
};

/// @brief わざの静的データ定義
struct SkillData
{
    SKILL_ID id = SKILL_NONE;
    std::string name;
    double powerMultiplier = 1.0;
    SkillShape shape = SkillShape::FRONT_TILE;
    int range = 1;
    int cooldown = 0;
    SkillEffect effect = SkillEffect::NONE;
    int effectValue = 0;
};

/// @brief わざデータ定義の参照テーブル
class SkillDatabase
{
public:
    /// @brief 指定した SKILL_ID に対応するわざデータを返す
    static const SkillData& Get(SKILL_ID _id);
};
