#pragma once

#include <cmath>
#include <memory>
#include <vector>

#include "Render3D/VoxelModel.h"

/// @brief 生き物のモデルを作るときに共通で使う形
namespace creature
{
using Role = PartRole;
using ModelPtr = std::shared_ptr<VoxelModel>;

inline float sq(float _v) { return _v * _v; }

inline float ellipse(const Vec3& _p, const Vec3& _c, const Vec3& _r)
{
    return sq((_p.x - _c.x) / _r.x) + sq((_p.y - _c.y) / _r.y) + sq((_p.z - _c.z) / _r.z);
}

inline int cellHash(const Vec3& _p, uint32_t _seed)
{
    return static_cast<int>(hash3(static_cast<int>(std::floor(_p.x * 2.0f)), static_cast<int>(std::floor(_p.y * 2.0f)), static_cast<int>(std::floor(_p.z * 2.0f)), _seed) & 0xFFFF);
}

/// @brief 折れ線に沿って太さの変わる管を描く
inline void tube(ModelBuilder& _b, const std::vector<Vec3>& _pts, float _r0, float _r1, Mat _m)
{
    const float n = static_cast<float>(_pts.size() - 1);
    for (size_t i = 0; i + 1 < _pts.size(); ++i)
    {
        _b.limb(_pts[i], _pts[i + 1], lerp(_r0, _r1, i / n), lerp(_r0, _r1, (i + 1) / n), _m);
    }
}

// 左右対称の目
inline void eyes(ModelBuilder& _b, float _x, float _y, float _zMin, float _rx, float _ry, Mat _m)
{
    _b.paint({-_x - _rx - 1, _y - _ry - 1, _zMin}, {_x + _rx + 1, _y + _ry + 1, 14.0f}, [=](Vec3 p, Mat m) {
        return m != 0 && sq((std::fabs(p.x) - _x) / _rx) + sq((p.y - _y) / _ry) <= 1.0f ? static_cast<int>(_m) : 0;
    });
}

// 四つ足の生き物
struct BeastColors
{
    Mat fur;
    Mat belly;
    Mat foot;
    Mat eye;
};

/// @brief 四つ足の共通の体（胴・足4本・頭の土台）
inline void beastBody(ModelBuilder& _b, const BeastColors& _c, float _len, float _girth, float _legH)
{
    int i = 0;
    for (const float z : {_len * 0.55f, -_len * 0.55f})
    {
        for (const float s : {-1.0f, 1.0f})
        {
            const float x = (_girth - 1.2f) * s;
            _b.part(s < 0 ? Role::LEG_L : Role::LEG_R, {x, _legH, z}, (i++ % 3 == 0 ? 0.0f : PI_F));
            _b.limb({x, _legH + 0.5f, z}, {x, 0.9f, z + 0.3f}, 1.35f, 1.2f, _c.fur).box({x - 1.2f, 0.0f, z - 1.0f}, {x + 1.2f, 1.2f, z + 1.8f}, _c.foot);
        }
    }
    const float cy = _legH + _girth * 0.7f;
    _b.part(Role::BODY, {0, _legH, 0}).fill({-_girth - 1, _legH - 2, -_len - 1}, {_girth + 1, cy + _girth + 1, _len + 1}, [=](Vec3 p) {
        const float e = ellipse(p, {0, cy, 0}, {_girth, _girth * 0.95f, _len});
        return e <= 1.0f ? static_cast<int>(p.y < cy - _girth * 0.35f ? _c.belly : _c.fur) : 0;
    });
}

inline void beastFace(ModelBuilder& _b, const Vec3& _c, float _eyeX, float _eyeY, Mat _eye, Mat _nose, Mat _shine)
{
    eyes(_b, _eyeX, _eyeY, _c.z + 1.0f, 0.85f, 1.3f, _eye);
    _b.paint({-_eyeX - 2, _eyeY, _c.z + 1}, {_eyeX + 2, _eyeY + 1.6f, 14}, [=](Vec3 p, Mat m) {
        return m == _eye && p.y > _eyeY + 0.3f && std::fabs(std::fabs(p.x) - _eyeX - 0.1f) < 0.45f ? static_cast<int>(_shine) : 0;
    });
    _b.box({-0.7f, _eyeY - 2.3f, _c.z + 3.2f}, {0.7f, _eyeY - 1.4f, _c.z + 5.4f}, _nose);
}

std::vector<ModelPtr> makeCompanions(); // SPECIES_STONE_LANTERN 以降の仲間
std::vector<ModelPtr> makeShadows();    // SOOT 以降の影
std::vector<ModelPtr> makeBosses();     // BOSS_ANTLER 以降の主
} // namespace creature
