#pragma once

#include <string>

#include "GenerateDungeon/Enum.h"

/// @brief 灯技の範囲・形状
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

/// @brief 灯技の追加効果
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

/// @brief 灯技の静的データ定義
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
    KEEPER_RANK requiredRank = RANK_SPARK; // 覚えるのに必要な灯守ランク
};

/// @brief 灯技データ定義の参照テーブル
class SkillDatabase
{
public:
    /// @brief 指定した SKILL_ID に対応する灯技データを返す
    static const SkillData& Get(SKILL_ID _id);

    /// @brief 灯技の形状ラベル（日本語）を返す
    static std::string GetShapeLabel(SkillShape _shape, int _range);

    /// @brief 灯技の追加効果のラベル（日本語）を返す
    static std::string GetEffectLabel(const SkillData& _skill);
};
