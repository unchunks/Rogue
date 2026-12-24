#pragma once

#include "Render3D/Voxel.h"

/// @brief ダンジョンとジオラマが共有する造形部品
namespace props
{
struct LeafStyle
{
    uint32_t dark = 0x2C6A34;
    uint32_t mid = 0x4C9440;
    uint32_t light = 0x86BE4C;
    uint32_t bark = 0x5C4028;
    uint32_t barkDark = 0x3E2A1C;
    uint32_t blossom = 0;      // 0 なら花なし
    float glow = 0.0f;
};

void tree(VoxelWorld& _w, Vec3 _base, float _height, float _radius, uint32_t _seed, const LeafStyle& _style = {});
void pine(VoxelWorld& _w, Vec3 _base, float _height, float _radius, uint32_t _seed, const LeafStyle& _style, bool _snow = false);
void bush(VoxelWorld& _w, Vec3 _base, float _radius, uint32_t _seed, const LeafStyle& _style = {});
void mushroom(VoxelWorld& _w, Vec3 _base, float _height, float _radius, uint32_t _cap, float _glow, uint32_t _seed);
/// @brief 根元から放射状に伸びる結晶の群れ
void crystals(VoxelWorld& _w, Vec3 _base, float _size, uint32_t _color, float _glow, int _count, uint32_t _seed);
void grassTuft(VoxelWorld& _w, int _x, int _y, int _z, uint32_t _color, uint32_t _seed);
void flower(VoxelWorld& _w, int _x, int _y, int _z, uint32_t _petal, uint32_t _seed);
void rock(VoxelWorld& _w, Vec3 _base, float _radius, uint32_t _color, uint32_t _seed);
void palm(VoxelWorld& _w, Vec3 _base, float _height, float _radius, uint32_t _seed);
void cactus(VoxelWorld& _w, Vec3 _base, float _height, uint32_t _seed);
/// @brief 枯れ木。枝先に小さな星がともる
void deadTree(VoxelWorld& _w, Vec3 _base, float _height, uint32_t _bark, uint32_t _star, uint32_t _seed);

/// @brief 北側の壁（手前を向いた面）に取り付ける松明。_z は壁の手前1ボクセル目
void wallTorch(VoxelWorld& _w, int _x, int _y, int _z, const Vec3& _light, uint32_t _flame = 0xFFB040);
void standingLantern(VoxelWorld& _w, int _x, int _y, int _z, int _height, const Vec3& _light, uint32_t _glass = 0xFFC860);
void hangingLantern(VoxelWorld& _w, int _x, int _yTop, int _z, int _drop, const Vec3& _light, uint32_t _glass = 0xFFC860);
void brazier(VoxelWorld& _w, int _x, int _y, int _z, const Vec3& _light, uint32_t _flame = 0xFFA030);
void banner(VoxelWorld& _w, int _x, int _yTop, int _z, int _width, int _length, uint32_t _cloth, uint32_t _emblem);
void statue(VoxelWorld& _w, int _x, int _y, int _z, uint32_t _stone, uint32_t _eye);
void obelisk(VoxelWorld& _w, int _x, int _y, int _z, int _height, uint32_t _stone, uint32_t _glyph);
/// @brief 歯車。_flat なら床に寝かせ、そうでなければ南向きの壁に掛ける
void gear(VoxelWorld& _w, int _x, int _y, int _z, float _radius, bool _flat, uint32_t _color, uint32_t _seed);
void wallClock(VoxelWorld& _w, int _x, int _y, int _z, float _radius, uint32_t _seed);
void pot(VoxelWorld& _w, int _x, int _y, int _z, float _r, uint32_t _color);
void crate(VoxelWorld& _w, int _x, int _y, int _z, int _size, uint32_t _color);
void bookshelf(VoxelWorld& _w, int _x, int _y, int _z, int _width, int _height, uint32_t _seed);
/// @brief 上から下がる蔦や根
void hangingVine(VoxelWorld& _w, int _x, int _yTop, int _z, int _length, uint32_t _color, uint32_t _seed);
/// @brief 手前へ流れ落ちる滝。_z は岩肌の手前1ボクセル目
void waterfall(VoxelWorld& _w, int _x, int _yTop, int _yBottom, int _z, int _width, uint32_t _color, float _glow);
} // namespace props
