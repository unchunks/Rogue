#pragma once

#include <array>
#include <memory>
#include <string>
#include <vector>

#include "Render3D/Voxel.h"

enum class DungeonTheme
{
    FOREST,   // こもれびの森
    RUINS,    // 月夜の遺跡
    MIST,     // 霧と結晶の谷
    VOLCANO,  // 溶岩の山
    ICE,      // 氷晶の洞
    SANCTUM   // 星の聖域
};

/// @brief ゲーム側のマップから見た目を作るための入力
struct DungeonPlan
{
    static constexpr int TILES = 40;
    struct RoomRect
    {
        int x, y, w, h;
    };
    std::array<std::array<uint8_t, TILES>, TILES> cell{}; // CELL_TYPE [y][x]
    std::vector<RoomRect> rooms;
    DungeonTheme theme = DungeonTheme::RUINS;
    uint32_t seed = 1;
};

namespace dungeon3d
{
constexpr int TILE = 16;            // 1マスのボクセル数
constexpr float FLOOR_Y = 14.0f;    // 床の高さ

DungeonTheme chooseTheme(const std::string& _missionName, int _floor, int _floorCount);
const char* themeName(DungeonTheme _theme);
Atmosphere themeAtmosphere(DungeonTheme _theme);
std::shared_ptr<VoxelWorld> build(const DungeonPlan& _plan);
} // namespace dungeon3d
