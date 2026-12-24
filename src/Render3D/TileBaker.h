#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include "Render3D/DungeonBuilder.h"

/// @brief クラシック2Dで使う、1階ぶんのタイル画像。マス (x, y) の絵は (x, y) * TILE_PX から始まる
struct TileSheet
{
    static constexpr int VOXEL_PX = 4;                              // 1ボクセルの画素数
    static constexpr int TILE_PX = dungeon3d::TILE * VOXEL_PX;      // 1マスの画素数
    static constexpr int SIZE = TILE_PX * DungeonPlan::TILES;
    std::vector<uint32_t> pixels;                                   // ARGB8888
};

/// @brief 地形全体から先に求めておく明るさの情報。CPU版（TileBaker）とGPU版（TileShader）で共通
struct TileLighting
{
    static constexpr float FLOOR = 0.105f;  // 床の明るさの平均の目安。上に立つものが見える暗さにする
    static constexpr float RAW = 0.16f;     // 調整する前の床の明るさの、10の土地での中ほど

    Vec3 floorColor;                        // 歩く床の色の平均。模様をここへ寄せて、上に立つものを見やすくする
    std::array<std::vector<int>, DungeonPlan::TILES * DungeonPlan::TILES> lights;   // マスごとの、届く灯り

    TileLighting(const DungeonPlan& _plan, const VoxelWorld& _world);
};

namespace dungeon3d
{
/// @brief ボクセルの地形を斜め上から見下ろし、3D表示と同じ土地の2D用タイルにする。
/// GPUを使えない環境用。見た目の決まりは TileShader（tile_*.frag）と同じなので、片方を変えたら、もう片方も合わせる
TileSheet bakeTiles(const DungeonPlan& _plan, const VoxelWorld& _world);
} // namespace dungeon3d
