#pragma once

#include <memory>

#include "Render3D/Voxel.h"

/// @brief メニュー画面の背景になる手作りのジオラマ
namespace stage3d
{
/// @brief 夕暮れの崖に立つ「時の門」と雲海に浮かぶ島々
struct TitleStage
{
    static constexpr float GATE_X = 160.0f, GATE_Z = 104.0f, GROUND = 30.0f;
    static constexpr float PORTAL_Y = 68.0f, PORTAL_R = 21.0f;
};
std::shared_ptr<VoxelWorld> buildTitle();

/// @brief 大樹の根元の救助基地
struct HomeStage
{
    static constexpr float GROUND = 24.0f;
    static constexpr float FIRE_X = 118.0f, FIRE_Z = 168.0f;
};
std::shared_ptr<VoxelWorld> buildHome();
Atmosphere homeDay();
Atmosphere homeVictory();
Atmosphere homeDefeat();

/// @brief ダンジョンへ下る結晶の洞窟
struct DepartStage
{
    static constexpr float GROUND = 40.0f, STAIR_X = 128.0f, STAIR_Z = 112.0f;
    static constexpr float PEDESTAL_LX = 66.0f, PEDESTAL_RX = 190.0f, PEDESTAL_Z = 142.0f, PEDESTAL_TOP = 50.0f;
};
std::shared_ptr<VoxelWorld> buildDepart();
} // namespace stage3d
