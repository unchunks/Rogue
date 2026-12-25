#pragma once

#include <array>
#include <memory>
#include <string>
#include <vector>

#include "Gameplay/Dungeon/NightMood.h"
#include "GenerateDungeon/Enum.h"
#include "Render3D/Voxel.h"

/// @brief 地形の種類（REALM_TYPE と同じ並び）
enum class DungeonTheme
{
    FOREST,     // 木もれ日の森
    RUINS,      // 月影の遺跡
    MIST,       // 霧灯りの湿原
    VOLCANO,    // 炎の炉心
    ICE,        // 氷晶の回廊
    SANCTUM,    // 星の聖域
    DESERT,     // 砂に眠る都
    FUNGAL,     // 胞子の谷
    CLOCKWORK,  // 止まった大時計
    ABYSS       // 夜の底
};
constexpr int DUNGEON_THEME_COUNT = 10;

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

/// @brief 土地の種別に対応する地形を返す
DungeonTheme themeForRealm(REALM_TYPE _realm);
const char* themeName(DungeonTheme _theme);
Atmosphere themeAtmosphere(DungeonTheme _theme);
std::shared_ptr<VoxelWorld> build(const DungeonPlan& _plan);
/// @brief 夜模様に合わせて、霧や光の色を変える
void applyMood(Atmosphere& _air, NIGHT_MOOD _mood);
} // namespace dungeon3d
