#pragma once

#include <string>

#include "GenerateDungeon/Enum.h"

/// @brief わざの範囲・形状
enum class SkillShape
{
    FRONT_TILE,      // 前方1マス
    LINE,            // 向いている方向に直線 N マス（最初の対象に命中）
    LINE_PIERCE,     // 向いている方向に直線 N マス（範囲内の敵すべてを貫通）
    ADJACENT_ALL,    // 周囲8マス全体
    TWO_TILE_RADIUS, // 周囲2マス以内の広範囲全体
    SELF,            // 自分自身
    PARTY_HEAL       // 自分と生存パートナー全体
};

/// @brief わざの追加効果
enum class SkillEffect
{
    NONE,
    HEAL_SELF,
    HEAL_PARTY,
    STUN,
    KNOCKBACK,
    POISON,
    SLEEP,
    DRAIN,
    SPEED_UP,
    MULTI_HIT,
    HIGH_CRIT,
    RECOIL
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
    std::string description;
};

/// @brief わざデータ定義の参照テーブル
class SkillDatabase
{
public:
    /// @brief 指定した SKILL_ID に対応するわざデータを返す
    static const SkillData& Get(SKILL_ID _id);

    /// @brief わざの形状ラベル（日本語）を返す
    static std::string GetShapeLabel(SkillShape _shape, int _range);
};
