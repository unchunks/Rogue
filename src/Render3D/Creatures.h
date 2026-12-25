#pragma once

#include "Gameplay/Dungeon/WaySite.h"
#include "GenerateDungeon/Enum.h"
#include "Render3D/Renderer3D.h"
#include "Render3D/VoxelModel.h"

/// @brief ゲームに登場するもののボクセルモデル集。最初に使うときに組み立てて使い回す
namespace models
{
const VoxelModel& hero();
const VoxelModel& enemy(ENEMY_TYPE _type);
/// @brief 仲間は属性から発想したオリジナルの生き物（若葉の子鹿・残り火の小熊猫・水辺のかわうそ・雷ふくろう・綿毛うさぎ）
const VoxelModel& partner(PARTNER_SPECIES _species);
const VoxelModel& rescueTarget();
const VoxelModel& item(ITEM_TYPE _type);
const VoxelModel& trap(TRAP_TYPE _type);
/// @brief 寄り道の場所。灯守が手前に立てるよう、マスの奥側に寄せてある
const VoxelModel& site(WAY_SITE _type);
const VoxelModel& wayLamp(bool _lit);
const VoxelModel& emblem();

/// @brief モデルを代表する色（破片や光に使う）
Vec3 itemGlow(ITEM_TYPE _type);
Vec3 trapGlow(TRAP_TYPE _type);
Vec3 siteGlow(WAY_SITE _type);
} // namespace models

/// @brief 手続きアニメーションの入力
struct AnimState
{
    float time = 0.0f;
    float walk = 0.0f;        // 歩きの強さ 0〜1
    float walkPhase = 0.0f;   // 歩幅に合わせた位相（ラジアン）
    float attack = -1.0f;     // 攻撃の進み具合 0〜1、負なら攻撃していない
    float hurt = 0.0f;        // のけぞり 0〜1
    float sleep = 0.0f;       // 眠っている度合い 0〜1
    float cheer = 0.0f;       // 喜びの跳ね 0〜1
    float seed = 0.0f;        // 個体差
};

/// @brief モデルの各部位の姿勢を計算する
/// @param _pos 足元のワールド座標
/// @param _yaw 向き（0で+z＝手前）
ModelInstance poseModel(const VoxelModel& _model, const Vec3& _pos, float _yaw, const AnimState& _anim, float _scale = 1.0f);
