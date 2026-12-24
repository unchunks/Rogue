#include "Render3D/Creatures.h"

#include <array>

namespace
{
using Role = PartRole;
using ModelPtr = std::shared_ptr<VoxelModel>;

float sq(float _v) { return _v * _v; }

float ellipse(const Vec3& _p, const Vec3& _c, const Vec3& _r)
{
    return sq((_p.x - _c.x) / _r.x) + sq((_p.y - _c.y) / _r.y) + sq((_p.z - _c.z) / _r.z);
}

int cellHash(const Vec3& _p, uint32_t _seed)
{
    return static_cast<int>(hash3(static_cast<int>(std::floor(_p.x * 2.0f)), static_cast<int>(std::floor(_p.y * 2.0f)), static_cast<int>(std::floor(_p.z * 2.0f)), _seed) & 0xFFFF);
}

/// @brief 折れ線に沿って太さの変わる管を描く
void tube(ModelBuilder& _b, const std::vector<Vec3>& _pts, float _r0, float _r1, Mat _m)
{
    const float n = static_cast<float>(_pts.size() - 1);
    for (size_t i = 0; i + 1 < _pts.size(); ++i)
    {
        _b.limb(_pts[i], _pts[i + 1], lerp(_r0, _r1, i / n), lerp(_r0, _r1, (i + 1) / n), _m);
    }
}

// 左右対称の目
void eyes(ModelBuilder& _b, float _x, float _y, float _zMin, float _rx, float _ry, Mat _m)
{
    _b.paint({-_x - _rx - 1, _y - _ry - 1, _zMin}, {_x + _rx + 1, _y + _ry + 1, 14.0f}, [=](Vec3 p, Mat m) {
        return m != 0 && sq((std::fabs(p.x) - _x) / _rx) + sq((p.y - _y) / _ry) <= 1.0f ? static_cast<int>(_m) : 0;
    });
}

// ---------------------------------------------------------------- 主人公
ModelPtr makeHero()
{
    const Mat navy = modelMat(0x26336E, 0.0f, 0.12f), fold = modelMat(0x3A4C9A, 0.0f, 0.12f), inner = modelMat(0x14161F);
    const Mat bone = modelMat(0xF4F1E4, 0.0f, 0.3f), shade = modelMat(0xCFCBC4, 0.0f, 0.2f);
    const Mat scarf = modelMat(0xE0442E), scarfDark = modelMat(0xA82A26), brass = modelMat(0xB98A3C, 0.0f, 0.6f);
    const Mat glowMat = modelMat(0xFFC85A, 5.0f);

    ModelBuilder b("hero");
    b.part(Role::LEG_L, {-1.7f, 3.0f, 0.0f}).box({-2.7f, 0.0f, -1.0f}, {-0.7f, 3.0f, 1.2f}, inner);
    b.part(Role::LEG_R, {1.7f, 3.0f, 0.0f}).box({0.7f, 0.0f, -1.0f}, {2.7f, 3.0f, 1.2f}, inner);
    b.part(Role::CLOAK, {0.0f, 9.5f, 0.0f}).fill({-7, 1, -7}, {7, 11, 7}, [&](Vec3 p) {
        const float a = std::atan2(p.x, p.z);
        const float t = clamp01((p.y - 1.0f) / 9.5f);
        const float r = lerp(5.7f, 2.7f, std::pow(t, 0.8f)) + 0.35f * std::sin(a * 7.0f) * (1.0f - t);
        const float d = std::sqrt(p.x * p.x + p.z * p.z * 1.15f);
        const float hem = 1.2f + 1.0f * std::fabs(std::sin(a * 3.5f + 0.6f));
        if (d > r || p.y < hem)
        {
            return 0;
        }
        if (std::fabs(a) < 0.30f * (1.2f - t) && d > r - 1.4f)
        {
            return static_cast<int>(inner); // 前の合わせ目
        }
        return static_cast<int>(std::sin(a * 7.0f) > 0.35f ? fold : navy);
    });
    b.part(Role::HEAD, {0.0f, 10.0f, 0.0f}).fill({-6, 8, -6}, {6, 19, 6}, [&](Vec3 p) {
        const float w = p.y < 12.5f ? lerp(3.4f, 4.8f, clamp01((p.y - 9.6f) / 2.9f)) : 4.8f;
        return p.y > 9.6f && ellipse(p, {0, 13.6f, 0.2f}, {w, 4.4f, 4.2f}) <= 1.0f ? static_cast<int>(p.y < 11.0f || p.z < -2.6f ? shade : bone) : 0;
    });
    eyes(b, 2.0f, 13.0f, 1.8f, 1.25f, 1.9f, inner);
    for (const float s : {-1.0f, 1.0f})
    {
        tube(b, {{2.7f * s, 16.4f, 0}, {4.9f * s, 18.6f, -0.2f}, {5.3f * s, 21.6f, -0.3f}, {3.7f * s, 24.4f, 0}}, 1.35f, 0.55f, bone);
    }
    // えり巻き
    b.fill({-5, 8.4f, -5}, {5, 10.8f, 5}, [&](Vec3 p) {
        const float d = std::sqrt(p.x * p.x + p.z * p.z);
        return d < 3.9f + 0.4f * std::sin(p.y * 2.0f) && d > 1.5f && p.y > 8.7f && p.y < 10.5f ? static_cast<int>(p.y < 9.4f ? scarfDark : scarf) : 0;
    });
    b.part(Role::TAIL, {-1.6f, 9.6f, -3.2f}).fill({-4, 1, -8}, {1, 11, -2}, [&](Vec3 p) {
        const float t = (9.8f - p.y) / 7.4f;
        if (t < 0.0f || t > 1.0f)
        {
            return 0;
        }
        const float cz = -3.3f - t * 2.6f;
        return std::fabs(p.x + 1.6f) < 1.5f - t * 0.3f && std::fabs(p.z - cz) < 0.55f ? static_cast<int>(t > 0.8f ? scarfDark : scarf) : 0;
    });
    // 手に提げたランタン
    b.part(Role::ARM_R, {4.0f, 8.4f, 0.6f}).limb({3.6f, 8.2f, 0.4f}, {5.4f, 7.4f, 2.4f}, 1.0f, 0.8f, inner);
    b.box({4.4f, 6.2f, 1.4f}, {6.6f, 6.6f, 3.6f}, brass).box({4.4f, 2.8f, 1.4f}, {6.6f, 3.2f, 3.6f}, brass);
    b.box({4.8f, 3.3f, 1.8f}, {6.2f, 6.1f, 3.2f}, glowMat);
    for (const float x : {4.45f, 6.45f})
    {
        for (const float z : {1.45f, 3.45f})
        {
            b.box({x - 0.1f, 3.0f, z - 0.1f}, {x + 0.4f, 6.4f, z + 0.4f}, brass);
        }
    }
    b.box({5.3f, 6.6f, 2.3f}, {5.7f, 7.6f, 2.7f}, brass);
    return b.build();
}

// ---------------------------------------------------------------- 敵
ModelPtr makeDeka()
{
    const Mat lite = modelMat(0xE8A55E, 0, 0.35f), mid = modelMat(0xC98442, 0, 0.35f), dark = modelMat(0x96582A, 0, 0.3f);
    const Mat white = modelMat(0xFFF3C8, 1.6f), pupil = modelMat(0x14161F);
    ModelBuilder b("deka");
    b.part(Role::BODY, {0, 9, 0}).fill({-11, 3, -11}, {11, 26, 11}, [&](Vec3 p) {
        const float up = p.y > 12.0f ? (p.y - 12.0f) / 12.0f : (12.0f - p.y) / 7.5f;
        const float ax = std::fabs(p.x), az = std::fabs(p.z);
        if (up + (ax + az) / 9.8f > 1.0f)
        {
            return 0;
        }
        if (std::fabs(p.y - 12.0f) < 0.3f)
        {
            return static_cast<int>(lite);
        }
        if (p.y < 12.0f)
        {
            return static_cast<int>(ax > az ? dark : mid);
        }
        return static_cast<int>(p.x < 0.0f ? (ax > az ? mid : lite) : (ax > az ? dark : mid));
    });
    b.ellipsoid({0, 12.8f, 6.4f}, {2.6f, 2.4f, 2.0f}, white).ellipsoid({0, 12.8f, 8.2f}, {1.0f, 1.8f, 0.8f}, pupil);
    int i = 0;
    for (const float a : {0.7f, 2.3f, 3.98f, 5.58f, 1.57f, 4.71f})
    {
        const float c = std::sin(a), s = std::cos(a);
        const Vec3 root(c * 5.0f, 10.0f, s * 5.0f);
        b.part(Role::TENTACLE, root, i++ * 1.1f);
        tube(b, {root, {c * 9.6f, 10.6f, s * 9.6f}, {c * 10.6f, 5.0f, s * 10.6f}, {c * 9.2f, 0.7f, s * 9.2f}}, 1.7f, 0.8f, i % 2 ? mid : lite);
    }
    return b.build();
}

ModelPtr makeGuri()
{
    const Mat red = modelMat(0xE8302A), redDark = modelMat(0xA81820), black = modelMat(0x14161F), yellow = modelMat(0xFFE23A, 3.0f);
    const Mat steel = modelMat(0x565A6A, 0, 0.6f), edge = modelMat(0x9AA2B4, 0, 0.75f), wood = modelMat(0x6B4A2E);
    ModelBuilder b("guri");
    b.part(Role::LEG_L, {-1.8f, 2.5f, 0}).box({-3, 0, -1}, {-0.8f, 3, 1.6f}, redDark);
    b.part(Role::LEG_R, {1.8f, 2.5f, 0}).box({0.8f, 0, -1}, {3, 3, 1.6f}, redDark);
    b.part(Role::BODY, {0, 3, 0}).fill({-6, 2, -6}, {6, 13, 6}, [&](Vec3 p) {
        return ellipse(p, {0, 7, 0}, {4.8f, 5.4f, 4.2f}) <= 1.0f ? static_cast<int>(p.y < 4.2f ? redDark : red) : 0;
    });
    for (const float s : {-1.0f, 1.0f})
    {
        tube(b, {{2.4f * s, 11.4f, 0}, {4.2f * s, 13.2f, 0}, {4.0f * s, 14.8f, 0}}, 0.9f, 0.4f, black);
    }
    b.paint({-5, 5, 1}, {5, 12, 6}, [&](Vec3 p, Mat m) {
        if (m == 0)
        {
            return 0;
        }
        const float ax = std::fabs(p.x);
        if (ax > 0.8f && ax < 3.0f && p.y > 7.6f && p.y < 9.2f - (3.0f - ax) * 0.45f)
        {
            return static_cast<int>(yellow); // つり上がった目
        }
        return p.y > 5.2f && p.y < 6.2f && ax < 2.4f && static_cast<int>(std::floor(ax * 2.0f)) % 2 == 0 ? static_cast<int>(black) : 0;
    });
    b.part(Role::ARM_R, {0, 9, 0});
    for (const float s : {-1.0f, 1.0f})
    {
        tube(b, {{4.0f * s, 7.6f, 0.4f}, {5.4f * s, 11.0f, 0.6f}, {1.2f * s, 14.6f, 0.4f}}, 1.0f, 0.9f, red);
    }
    b.limb({0, 13.4f, 0.4f}, {0, 19, 0}, 0.7f, 0.7f, wood);
    b.fill({-7, 17, -5}, {7, 26, 5}, [&](Vec3 p) {
        const Vec3 q(std::fabs(p.x), std::fabs(p.y - 21.4f), std::fabs(p.z));
        if (q.x > 6.2f || q.y > 3.6f || q.z > 3.8f || q.y + q.z > 6.0f || q.x + q.y > 8.8f)
        {
            return 0;
        }
        return static_cast<int>(q.x > 5.2f || (q.x > 2.9f && q.x < 3.5f) ? edge : steel);
    });
    return b.build();
}

ModelPtr makeJelyf()
{
    const Mat skin = modelMat(0xB3A4EE, 0.45f, 0.5f), lite = modelMat(0xE6DEFF, 1.3f, 0.5f), deep = modelMat(0x7C68C8, 0.5f, 0.3f);
    const Mat black = modelMat(0x14161F);
    ModelBuilder b("jelyf");
    b.model().floats = true;
    b.part(Role::BODY, {0, 13, 0}).fill({-9, 10, -9}, {9, 23, 9}, [&](Vec3 p) {
        const float a = std::atan2(p.x, p.z);
        const float e = ellipse(p, {0, 14.4f, 0}, {8.0f, 7.2f, 8.0f});
        const float hem = 12.2f + 0.7f * std::sin(a * 8.0f);
        if (e > 1.0f || p.y < hem || (e < 0.55f && p.y < 14.5f))
        {
            return 0;
        }
        const float ring = std::fabs(std::fmod(std::fabs(a) * 8.0f / PI_F, 2.0f) - 1.0f);
        return static_cast<int>(p.y < hem + 1.0f ? deep : (ring < 0.22f && p.y < 19.0f) ? lite : (cellHash(p, 3) % 40 == 0 ? lite : skin));
    });
    b.ellipsoid({0, 14.0f, 0}, {2.6f, 2.2f, 2.6f}, lite);
    eyes(b, 2.4f, 15.4f, 3.0f, 0.9f, 1.3f, black);
    for (int i = 0; i < 9; ++i)
    {
        const float a = i * 2.0f * PI_F / 9.0f;
        const float rr = i % 3 == 0 ? 2.4f : 5.2f;
        const float c = std::sin(a) * rr, s = std::cos(a) * rr;
        b.part(Role::TENTACLE, {c, 13, s}, i * 0.9f);
        const float w = 1.0f + 0.4f * (i % 2);
        tube(b, {{c, 13, s}, {c * 1.2f + w, 10, s * 1.2f}, {c * 1.15f - w, 7, s * 1.15f}, {c * 1.25f + w, 4, s * 1.25f}, {c * 1.2f, 1.6f + (i % 3), s * 1.2f}}, 0.75f, 0.45f, i % 3 == 0 ? lite : skin);
    }
    return b.build();
}

ModelPtr makeYummy()
{
    const Mat tar = modelMat(0x17151F, 0, 0.85f), sheen = modelMat(0x352C52, 0, 0.9f), yellow = modelMat(0xFFE23A, 3.0f), slit = modelMat(0x2A1A05);
    ModelBuilder b("yummy");
    b.part(Role::BODY, {0, 0, 0}).fill({-11, 0, -10}, {11, 13, 10}, [&](Vec3 p) {
        const float a = std::atan2(p.x, p.z);
        const float skirt = 9.6f + 0.9f * std::sin(a * 6.0f + 0.7f);
        const bool heap = sq(p.x / skirt) + sq(p.z / (skirt * 0.88f)) + sq(p.y / 7.6f) <= 1.0f;
        const bool puddle = p.y < 1.1f && sq(p.x / (skirt + 1.2f)) + sq(p.z / skirt) <= 1.0f;
        return heap || puddle ? static_cast<int>(cellHash(p, 9) % 23 == 0 ? sheen : tar) : 0;
    });
    b.paint({-9, 2, 2}, {9, 8, 10}, [&](Vec3 p, Mat m) {
        const float ax = std::fabs(p.x);
        const float e = sq((ax - 3.7f) / 1.7f) + sq((p.y - 4.2f - (ax - 3.7f) * 0.25f) / 1.5f);
        return m == 0 || e > 1.0f ? 0 : static_cast<int>(std::fabs(ax - 3.4f) < 0.45f ? slit : yellow);
    });
    b.part(Role::HEAD, {1.2f, 6, 0}, 1.0f).ellipsoid({1.4f, 8.6f, 0}, {3.3f, 3.0f, 3.2f}, tar);
    b.paint({-2, 7, 1}, {5, 12, 5}, [&](Vec3 p, Mat m) {
        return m != 0 && sq((std::fabs(p.x - 1.4f) - 1.2f) / 0.75f) + sq((p.y - 9.2f) / 0.75f) <= 1.0f ? static_cast<int>(yellow) : 0;
    });
    return b.build();
}

ModelPtr makeCrystal()
{
    const Mat a0 = modelMat(0xFFFFFF, 0.25f, 0.9f), a1 = modelMat(0xCBD8F0, 0.2f, 0.9f), a2 = modelMat(0x93A6D0, 0.15f, 0.9f);
    const Mat gold = modelMat(0xFFD27A, 3.2f), dark = modelMat(0x5B6CA0, 0.1f, 0.9f);
    ModelBuilder b("crystal");
    b.model().floats = true;
    const auto facet = [&](const Vec3& c, float up, float down, float r) {
        b.fill({c.x - r, c.y - down, c.z - r}, {c.x + r, c.y + up, c.z + r}, [&, c, up, down, r](Vec3 p) {
            const float t = p.y > c.y ? (p.y - c.y) / up : (c.y - p.y) / down;
            const float x = p.x - c.x, z = p.z - c.z;
            const float hex = std::max(std::fabs(x), std::fabs(x) * 0.5f + std::fabs(z) * 0.866f);
            if (hex > r * (1.0f - t))
            {
                return 0;
            }
            const int side = static_cast<int>(std::floor((std::atan2(x, z) + PI_F) / (PI_F / 3.0f)));
            const Mat pick[6] = {a1, a2, a1, a0, a0, dark};
            return static_cast<int>(pick[std::clamp(side, 0, 5)]);
        });
    };
    b.part(Role::SPIN, {0, 14, 0});
    facet({0, 17.5f, 0}, 9.0f, 15.0f, 6.2f);
    b.paint({-3, 11, 1}, {3, 20, 7}, [&](Vec3 p, Mat m) {
        const float ax = std::fabs(p.x), y = p.y - 15.6f;
        const bool mark = (ax < 0.55f && std::fabs(y) < 3.6f) || (std::fabs(ax - std::fabs(y - 1.0f) * 0.7f) < 0.5f && y > 0.0f && y < 3.4f);
        return m != 0 && mark ? static_cast<int>(gold) : 0;
    });
    for (int i = 0; i < 3; ++i)
    {
        b.part(Role::ORBIT, {0, 14, 0}, i * 2.0f * PI_F / 3.0f);
        facet({0, 14.0f + i, 10.5f}, 2.6f, 3.4f, 1.5f);
    }
    return b.build();
}

ModelPtr makeSpider()
{
    const Mat black = modelMat(0x1E1C24, 0, 0.55f), hair = modelMat(0x3A3642), red = modelMat(0xFF4438, 0.7f), yellow = modelMat(0xF0DC3C, 0.15f);
    const Mat ink = modelMat(0x14161F);
    ModelBuilder b("spider");
    b.part(Role::BODY, {0, 7, 0}).fill({-8, 1, -12}, {8, 15, 5}, [&](Vec3 p) {
        if (ellipse(p, {0, 7.6f, -4.0f}, {6.6f, 5.6f, 6.8f}) <= 1.0f)
        {
            const float ax = std::fabs(p.x), z = p.z + 4.5f;
            const bool mark = p.y > 9.0f && (ax < std::fabs(z) * 0.75f && std::fabs(z) < 3.6f);
            return static_cast<int>(mark ? red : cellHash(p, 4) % 9 == 0 ? hair : black);
        }
        return ellipse(p, {0, 6.8f, 2.0f}, {3.6f, 3.2f, 3.4f}) <= 1.0f ? static_cast<int>(black) : 0;
    });
    b.part(Role::HEAD, {0, 7.4f, 3.6f}).ellipsoid({0, 7.8f, 6.4f}, {3.9f, 3.7f, 3.2f}, yellow);
    b.paint({-4, 4, 6}, {4, 12, 11}, [&](Vec3 p, Mat m) {
        if (m == 0)
        {
            return 0;
        }
        const float ax = std::fabs(p.x), y = p.y - 7.8f;
        const bool eye = sq((ax - 1.4f) / 0.6f) + sq((y - 1.0f) / 0.9f) <= 1.0f;
        const bool smile = std::fabs(y + 1.9f - ax * ax * 0.28f) < 0.45f && ax < 2.1f;
        return eye || smile ? static_cast<int>(ink) : 0;
    });
    for (int i = 0; i < 4; ++i)
    {
        for (const float s : {-1.0f, 1.0f})
        {
            const float z = 3.0f - i * 2.1f, spread = 2.6f - i * 1.9f;
            const Vec3 root(3.0f * s, 7.2f, z);
            b.part(s < 0 ? Role::LEG_L : Role::LEG_R, root, i * PI_F * 0.5f + (s > 0 ? PI_F * 0.5f : 0.0f));
            tube(b, {root, {7.4f * s, 12.4f, z + spread * 0.8f}, {10.0f * s, 6.0f, z + spread * 1.4f}, {11.2f * s, 0.5f, z + spread * 1.7f}}, 0.95f, 0.45f, black);
        }
    }
    return b.build();
}

ModelPtr makeIron()
{
    const Mat robe = modelMat(0x0F6B58), robeLite = modelMat(0x1C9A7E), robeDark = modelMat(0x083E36), teal = modelMat(0x3CF5D8, 2.8f);
    const Mat steel = modelMat(0x565A6A, 0, 0.6f), edge = modelMat(0x9AA2B4, 0, 0.75f), wood = modelMat(0x6B4A2E);
    const Mat flame = modelMat(0xFF7A1C, 4.5f), hot = modelMat(0xFFD86A, 6.5f), coal = modelMat(0x2A1A18);
    ModelBuilder b("iron");
    b.part(Role::CLOAK, {0, 12, 0}).fill({-7, 0, -7}, {7, 15, 7}, [&](Vec3 p) {
        const float a = std::atan2(p.x, p.z), t = clamp01(p.y / 14.0f);
        const float r = t < 0.45f ? lerp(4.4f, 5.6f, t / 0.45f) : lerp(5.6f, 3.0f, (t - 0.45f) / 0.55f);
        const float d = std::sqrt(p.x * p.x + p.z * p.z * 1.2f);
        if (d > r || p.y > 14.0f || (p.y < 1.4f && std::sin(a * 5.0f) > 0.1f))
        {
            return 0;
        }
        if (std::fabs(p.y - 5.0f) < 0.8f)
        {
            return static_cast<int>(robeLite);
        }
        return static_cast<int>(std::sin(a * 6.0f + p.y * 0.3f) > 0.55f ? robeDark : robe);
    });
    b.part(Role::HEAD, {0, 14, 0}).ellipsoid({0, 16.4f, 0}, {3.6f, 3.0f, 3.4f}, coal);
    b.fill({-5, 14, -5}, {5, 19, 5}, [&](Vec3 p) {
        const float d = std::sqrt(p.x * p.x + p.z * p.z);
        return d < 4.4f && d > 3.2f && (std::fabs(p.y - 15.0f) < 0.4f || std::fabs(p.y - 17.8f) < 0.4f) ? static_cast<int>(teal) : 0;
    });
    eyes(b, 1.6f, 16.4f, 1.0f, 0.8f, 0.9f, hot);
    b.part(Role::FLAME, {0, 18, 0}).fill({-4, 17, -4}, {4, 27, 4}, [&](Vec3 p) {
        const float t = (p.y - 17.5f) / 8.0f;
        const float r = 3.6f * std::sqrt(std::max(0.0f, 1.0f - t)) * (0.75f + 0.35f * std::sin(p.y * 1.4f + std::atan2(p.x, p.z) * 2.0f));
        const float d = std::sqrt(p.x * p.x + p.z * p.z);
        return t >= 0.0f && d < r ? static_cast<int>(d < r * 0.5f && t < 0.6f ? hot : flame) : 0;
    });
    b.part(Role::ARM_L, {-4.2f, 11, 0}).limb({-4.0f, 11, 0}, {-6.2f, 7.0f, 1.6f}, 1.6f, 1.2f, robeLite);
    b.part(Role::ARM_R, {4.2f, 11, 0}).limb({4.0f, 11, 0}, {7.4f, 9.0f, 1.8f}, 1.6f, 1.2f, robeLite);
    b.limb({7.6f, 0.6f, 2.0f}, {7.6f, 19.0f, 2.0f}, 0.65f, 0.65f, wood);
    b.fill({4, 12, 0}, {14, 23, 4}, [&](Vec3 p) {
        const float x = p.x - 7.6f, y = p.y - 17.2f;
        if (std::fabs(p.z - 2.0f) > 1.3f - std::fabs(x) * 0.13f || std::fabs(x) > 5.4f)
        {
            return 0;
        }
        const float h = 1.5f + std::fabs(x) * 0.72f;
        return std::fabs(y) < h ? static_cast<int>(std::fabs(x) > 4.4f ? edge : steel) : 0;
    });
    return b.build();
}

ModelPtr makeTatsu()
{
    const Mat white = modelMat(0xF4F8FF, 0.35f), pale = modelMat(0xBFD4EE, 0.25f), shade = modelMat(0x86A2CC, 0.15f), eye = modelMat(0x3CF5D8, 2.8f);
    ModelBuilder b("tatsu");
    b.model().floats = true;
    for (int i = 0; i < 7; ++i)
    {
        const float y = 1.0f + i * 3.0f, r = 1.9f + i * 1.25f + 0.05f * i * i;
        const float ox = std::sin(i * 1.3f) * 0.9f;
        b.part(Role::SPIN, {ox, y, 0}, i * 0.8f).fill({ox - r - 2, y - 2, -r - 2}, {ox + r + 2, y + 2.4f, r + 2}, [&, y, r, ox, i](Vec3 p) {
            const float x = p.x - ox, a = std::atan2(x, p.z);
            const float d = std::sqrt(x * x + p.z * p.z);
            const float yy = y + std::sin(a + i) * 0.9f;
            if (d > r + 0.9f || d < r - 1.4f || std::fabs(p.y - yy) > 1.05f)
            {
                return 0;
            }
            const float s = std::sin(a * 3.0f + i * 1.7f + d);
            return s < -0.75f ? 0 : static_cast<int>(s > 0.45f ? white : s > -0.2f ? pale : shade);
        });
    }
    b.part(Role::BODY, {0, 12, 0}).ellipsoid({0, 13, 0}, {4.6f, 3.6f, 4.6f}, shade).ellipsoid({0, 13, 0}, {4.8f, 1.6f, 4.8f}, pale);
    eyes(b, 2.2f, 13.6f, 1.0f, 1.0f, 1.3f, eye);
    return b.build();
}

ModelPtr makeBall()
{
    const Mat fur = modelMat(0xB4B4BC), lite = modelMat(0xDCDCE2), dark = modelMat(0x82828E), ink = modelMat(0x14161F), blush = modelMat(0xF08A8A);
    ModelBuilder b("ball");
    b.part(Role::BODY, {0, 8.5f, 0}).fill({-10, 0, -10}, {10, 18, 10}, [&](Vec3 p) {
        const Vec3 q = p - Vec3(0, 8.5f, 0);
        const float d = length(q);
        const float tuft = valueNoise(q.x * 0.9f + 20, q.y * 0.9f + 20, q.z * 0.9f + 20, 7);
        if (d > 6.4f + tuft * 2.4f)
        {
            return 0;
        }
        return static_cast<int>(d > 7.4f ? lite : tuft < 0.36f ? dark : fur);
    });
    b.fill({-5, 5, 5}, {5, 12, 9}, [&](Vec3 p) {
        const float ax = std::fabs(p.x);
        if (p.z > 8.3f)
        {
            return 0;
        }
        if (sq((ax - 2.4f) / 1.0f) + sq((p.y - 9.4f) / 1.3f) <= 1.0f)
        {
            return static_cast<int>(ink);
        }
        return sq((ax - 4.0f) / 0.9f) + sq((p.y - 7.4f) / 0.6f) <= 1.0f ? static_cast<int>(blush) : 0;
    });
    for (int i = 0; i < 3; ++i)
    {
        const float a = i * 2.0f * PI_F / 3.0f;
        b.part(Role::ORBIT, {0, 13, 0}, a).fill({-3, 11, 8}, {3, 18, 14}, [&, i](Vec3 p) {
            const float r = 1.5f + 0.4f * i + 0.5f * static_cast<float>(cellHash(p, 2) % 100) / 100.0f;
            return length(p - Vec3(0, 14.0f + i * 0.8f, 11)) < r ? static_cast<int>(cellHash(p, 5) % 3 == 0 ? dark : lite) : 0;
        });
    }
    return b.build();
}

// ---------------------------------------------------------------- 仲間
struct BeastColors
{
    Mat fur;
    Mat belly;
    Mat foot;
    Mat eye;
};

/// @brief 四つ足の共通の体（胴・足4本・頭の土台）
void beastBody(ModelBuilder& _b, const BeastColors& _c, float _len, float _girth, float _legH)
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

void beastFace(ModelBuilder& _b, const Vec3& _c, float _eyeX, float _eyeY, Mat _eye, Mat _nose, Mat _shine)
{
    eyes(_b, _eyeX, _eyeY, _c.z + 1.0f, 0.85f, 1.3f, _eye);
    _b.paint({-_eyeX - 2, _eyeY, _c.z + 1}, {_eyeX + 2, _eyeY + 1.6f, 14}, [=](Vec3 p, Mat m) {
        return m == _eye && p.y > _eyeY + 0.3f && std::fabs(std::fabs(p.x) - _eyeX - 0.1f) < 0.45f ? static_cast<int>(_shine) : 0;
    });
    _b.box({-0.7f, _eyeY - 2.3f, _c.z + 3.2f}, {0.7f, _eyeY - 1.4f, _c.z + 5.4f}, _nose);
}

ModelPtr makeLeafFawn()
{
    const Mat green = modelMat(0x7CB85A), cream = modelMat(0xF1E8C4), bark = modelMat(0x7A5634), leaf = modelMat(0x3E9A46, 0, 0.1f, MAT_LEAF);
    const Mat ink = modelMat(0x14161F), shine = modelMat(0xFFFFFF, 0.8f), petal = modelMat(0xFF9AC0, 0.6f);
    ModelBuilder b("fawn");
    beastBody(b, {green, cream, bark, ink}, 5.6f, 3.4f, 4.6f);
    b.fill({-3, 8, -5}, {3, 12, 3}, [&](Vec3 p) { // 背中の苔と花
        return ellipse(p, {0, 9.6f, -1.0f}, {2.7f, 1.6f, 4.0f}) <= 1.0f ? static_cast<int>(cellHash(p, 1) % 9 == 0 ? petal : leaf) : 0;
    });
    b.part(Role::HEAD, {0, 9, 4}).ellipsoid({0, 12.6f, 5.6f}, {3.7f, 3.5f, 3.5f}, green).ellipsoid({0, 11.2f, 7.8f}, {2.0f, 1.6f, 2.0f}, cream);
    b.limb({0, 8.6f, 3.4f}, {0, 11.4f, 5.0f}, 1.9f, 1.9f, green);
    beastFace(b, {0, 12, 5.0f}, 2.1f, 13.0f, ink, ink, shine);
    for (const float s : {-1.0f, 1.0f})
    {
        b.limb({3.0f * s, 14.2f, 5.0f}, {5.4f * s, 14.8f, 4.4f}, 1.1f, 0.6f, green);
        tube(b, {{1.4f * s, 15.6f, 5.2f}, {2.6f * s, 18.2f, 4.6f}, {4.4f * s, 20.2f, 4.0f}}, 0.6f, 0.45f, bark);
        b.limb({2.5f * s, 18.0f, 4.6f}, {1.6f * s, 20.6f, 4.8f}, 0.45f, 0.4f, bark);
        b.ellipsoid({4.6f * s, 20.6f, 4.0f}, {1.7f, 1.3f, 1.5f}, leaf).ellipsoid({1.6f * s, 21.0f, 4.8f}, {1.3f, 1.2f, 1.3f}, leaf);
    }
    b.part(Role::TAIL, {0, 8.4f, -5}).ellipsoid({0, 9.4f, -6.2f}, {1.3f, 1.7f, 1.3f}, cream);
    return b.build();
}

ModelPtr makeEmberPanda()
{
    const Mat rust = modelMat(0xE86A2C), cream = modelMat(0xF1E8C4), soot = modelMat(0x3A2226), ink = modelMat(0x14161F), shine = modelMat(0xFFFFFF, 0.8f);
    const Mat flame = modelMat(0xFF7A1C, 4.5f), hot = modelMat(0xFFD86A, 6.5f);
    ModelBuilder b("panda");
    beastBody(b, {rust, soot, soot, ink}, 5.4f, 3.7f, 3.2f);
    b.part(Role::HEAD, {0, 7.4f, 4}).fill({-6, 5, 0}, {6, 16, 11}, [&](Vec3 p) {
        const float ax = std::fabs(p.x);
        if (ellipse(p, {0, 10.6f, 5.4f}, {4.8f, 4.0f, 3.9f}) <= 1.0f)
        {
            const bool cheek = p.z > 5.0f && ax > 2.6f && p.y < 10.8f;
            const bool brow = p.z > 5.0f && std::fabs(p.y - 13.0f) < 0.7f && ax > 1.0f && ax < 3.0f;
            const bool tear = p.z > 6.0f && std::fabs(ax - 2.6f) < 0.7f && p.y < 10.0f && p.y > 7.6f;
            return static_cast<int>(tear ? soot : cheek || brow ? cream : rust);
        }
        return ellipse(p, {0, 9.2f, 8.4f}, {1.9f, 1.4f, 1.7f}) <= 1.0f ? static_cast<int>(cream) : 0;
    });
    beastFace(b, {0, 10, 5.2f}, 2.2f, 11.1f, ink, ink, shine);
    for (const float s : {-1.0f, 1.0f})
    {
        b.limb({3.2f * s, 13.6f, 4.8f}, {4.4f * s, 15.6f, 4.6f}, 1.7f, 1.0f, rust).ellipsoid({3.8f * s, 14.6f, 5.8f}, {0.9f, 1.1f, 0.7f}, cream);
    }
    b.part(Role::TAIL, {0, 6.4f, -5}).fill({-4, 3, -16}, {4, 18, -3}, [&](Vec3 p) {
        // 縞の尾が後ろから上へ立ち上がり、先が燃えている
        for (float t = 0.0f; t <= 1.0f; t += 0.04f)
        {
            const Vec3 c(0, 6.4f + t * t * 8.4f, -5.0f - std::sin(t * PI_F * 0.55f) * 6.2f);
            const float r = 1.5f + std::sin(t * PI_F) * 1.0f;
            if (length(p - c) < r)
            {
                return static_cast<int>(static_cast<int>(t * 6.0f) % 2 == 0 ? rust : soot);
            }
        }
        return 0;
    });
    b.part(Role::FLAME, {0, 14.4f, -11}).fill({-3, 13, -14}, {3, 21, -8}, [&](Vec3 p) {
        const float t = (p.y - 13.6f) / 6.4f;
        const float d = std::sqrt(p.x * p.x + sq(p.z + 11.0f));
        const float r = 2.5f * std::sqrt(std::max(0.0f, 1.0f - t));
        return t >= 0.0f && d < r ? static_cast<int>(d < r * 0.5f && t < 0.6f ? hot : flame) : 0;
    });
    return b.build();
}

ModelPtr makeOtter()
{
    const Mat blue = modelMat(0x4E96D8, 0, 0.35f), pale = modelMat(0xE4F4FA), deep = modelMat(0x2A5CA8), ink = modelMat(0x14161F), shine = modelMat(0xFFFFFF, 0.8f);
    const Mat shell = modelMat(0xFFB27A, 0.2f, 0.6f), drop = modelMat(0x7CE8FF, 1.6f, 0.8f);
    ModelBuilder b("otter");
    b.part(Role::LEG_L, {-2.2f, 2.6f, 0}).ellipsoid({-2.4f, 1.0f, 1.0f}, {1.7f, 1.2f, 2.4f}, deep);
    b.part(Role::LEG_R, {2.2f, 2.6f, 0}, PI_F).ellipsoid({2.4f, 1.0f, 1.0f}, {1.7f, 1.2f, 2.4f}, deep);
    b.part(Role::BODY, {0, 2, 0}).fill({-6, 1, -6}, {6, 12, 6}, [&](Vec3 p) {
        const float e = ellipse(p, {0, 6.2f, 0}, {3.9f, 5.2f, 3.5f});
        return e <= 1.0f ? static_cast<int>(p.z > 1.0f && std::fabs(p.x) < 2.6f ? pale : blue) : 0;
    });
    b.fill({-2, 5, 2.4f}, {2, 8.4f, 5.2f}, [&](Vec3 p) { // お腹に抱えた貝
        const float d = std::sqrt(p.x * p.x + sq(p.y - 6.4f));
        return d < 1.8f && p.z > 2.8f && p.z < 4.6f ? static_cast<int>(shell) : 0;
    });
    b.part(Role::ARM_L, {-3.2f, 8.4f, 0.8f}).limb({-3.2f, 8.4f, 0.8f}, {-1.8f, 6.0f, 3.9f}, 1.15f, 0.9f, blue);
    b.part(Role::ARM_R, {3.2f, 8.4f, 0.8f}).limb({3.2f, 8.4f, 0.8f}, {1.8f, 6.0f, 3.9f}, 1.15f, 0.9f, blue);
    b.part(Role::HEAD, {0, 10.4f, 0}).ellipsoid({0, 13.4f, 0.4f}, {4.4f, 3.7f, 3.9f}, blue).ellipsoid({0, 12.2f, 3.2f}, {2.5f, 1.7f, 1.8f}, pale);
    beastFace(b, {0, 13, 0.2f}, 2.4f, 14.0f, ink, ink, shine);
    b.ellipsoid({-3.8f, 16.0f, 0}, {1.3f, 1.3f, 1.0f}, deep).ellipsoid({3.8f, 16.0f, 0}, {1.3f, 1.3f, 1.0f}, deep);
    b.fill({-1.4f, 16, -2}, {1.4f, 21, 2}, [&](Vec3 p) { // しずくのとさか
        const float t = (p.y - 16.6f) / 3.6f;
        return t >= 0 && t <= 1 && std::sqrt(p.x * p.x + p.z * p.z) < 1.35f * std::sqrt(1.0f - t) ? static_cast<int>(drop) : 0;
    });
    b.part(Role::TAIL, {0, 3, -2.8f}).fill({-4, 0, -12}, {4, 5, -2}, [&](Vec3 p) {
        const float t = (-2.4f - p.z) / 9.0f;
        return t >= 0 && t <= 1 && std::fabs(p.x) < 1.6f + 1.5f * std::sin(t * PI_F * 0.8f) && std::fabs(p.y - 2.4f + t * 0.9f) < 0.95f - t * 0.3f
            ? static_cast<int>(t > 0.72f ? deep : blue) : 0;
    });
    return b.build();
}

ModelPtr makeThunderOwl()
{
    const Mat gold = modelMat(0xFFCF3A, 0.12f), cream = modelMat(0xFFF2C8), navy = modelMat(0x26336E, 0.0f, 0.12f), bolt = modelMat(0xFFF27A, 4.0f);
    const Mat ink = modelMat(0x14161F), beak = modelMat(0xE8842C), iris = modelMat(0xFF9A2A, 0.8f);
    ModelBuilder b("owl");
    b.part(Role::LEG_L, {-1.8f, 2, 0}).box({-2.8f, 0, -0.6f}, {-0.9f, 1.8f, 2.2f}, beak);
    b.part(Role::LEG_R, {1.8f, 2, 0}, PI_F).box({0.9f, 0, -0.6f}, {2.8f, 1.8f, 2.2f}, beak);
    b.part(Role::BODY, {0, 2, 0}).fill({-7, 1, -6}, {7, 18, 7}, [&](Vec3 p) {
        const float e = ellipse(p, {0, 8.2f, 0}, {5.4f, 6.8f, 4.9f});
        if (e > 1.0f)
        {
            return 0;
        }
        if (p.z > 1.6f && p.y < 8.2f && std::fabs(p.x) < 3.6f)
        {
            const bool chevron = std::fmod(p.y + std::fabs(p.x) * 0.8f, 2.6f) < 0.8f;
            return static_cast<int>(chevron ? navy : cream);
        }
        return static_cast<int>(gold);
    });
    b.fill({-5, 8, 2}, {5, 15, 7}, [&](Vec3 p) { // 大きな目
        const float r = std::sqrt(sq(std::fabs(p.x) - 2.1f) + sq(p.y - 11.0f));
        const float face = 4.9f * std::sqrt(std::max(0.0f, 1.0f - sq(p.x / 5.4f) - sq((p.y - 8.2f) / 6.8f)));
        if (r > 2.2f || p.z > face + 0.7f)
        {
            return 0;
        }
        return static_cast<int>(r > 1.75f ? cream : r > 1.05f ? iris : ink);
    });
    b.limb({0, 9.8f, 4.6f}, {0, 8.6f, 5.9f}, 0.9f, 0.4f, beak);
    for (const float s : {-1.0f, 1.0f})
    {
        // 稲妻の形の羽角
        tube(b, {{3.0f * s, 13.6f, 0}, {5.0f * s, 15.6f, 0}, {3.9f * s, 16.4f, 0}, {6.2f * s, 19.4f, 0}}, 0.95f, 0.5f, bolt);
        b.part(s < 0 ? Role::ARM_L : Role::ARM_R, {5.0f * s, 11, 0}).fill({-9, 2, -5}, {9, 13, 5}, [&, s](Vec3 p) {
            const float x = p.x * s;
            const float t = (11.6f - p.y) / 8.6f;
            if (t < 0 || t > 1 || std::fabs(x - 5.5f - std::sin(t * PI_F) * 0.7f) > 0.8f || std::fabs(p.z + 0.4f + t) > 3.4f * std::sqrt(1.0f - t * 0.75f))
            {
                return 0;
            }
            const float zig = std::fabs(p.z + 0.4f + t - (std::fmod(t * 3.0f, 1.0f) - 0.5f) * 2.4f);
            return static_cast<int>(zig < 0.6f ? bolt : navy);
        });
    }
    b.part(Role::TAIL, {0, 4, -4}).fill({-3, 1, -9}, {3, 6, -3}, [&](Vec3 p) {
        const float t = (-3.6f - p.z) / 4.6f;
        return t >= 0 && t <= 1 && std::fabs(p.x) < 1.6f + t && std::fabs(p.y - 4.4f + t * 1.8f) < 0.7f ? static_cast<int>(t > 0.7f ? bolt : navy) : 0;
    });
    return b.build();
}

ModelPtr makeCottonHare()
{
    const Mat brown = modelMat(0xB97C48), dark = modelMat(0x7A5634), cream = modelMat(0xFFF2C8), pink = modelMat(0xF08A8A), ink = modelMat(0x14161F), shine = modelMat(0xFFFFFF, 0.8f);
    const Mat star = modelMat(0xFFD27A, 3.2f);
    ModelBuilder b("hare");
    beastBody(b, {brown, cream, dark, ink}, 4.6f, 3.4f, 3.0f);
    b.part(Role::HEAD, {0, 7, 3}).ellipsoid({0, 11.4f, 4.4f}, {4.2f, 3.8f, 3.6f}, brown).ellipsoid({0, 10.2f, 6.9f}, {2.1f, 1.5f, 1.6f}, cream);
    beastFace(b, {0, 11, 4.2f}, 2.2f, 12.0f, ink, pink, shine);
    b.fill({-6, 4, -1}, {6, 10, 8}, [&](Vec3 p) { // 綿毛のえり
        const float n = valueNoise(p.x * 1.1f + 9, p.y * 1.1f + 9, p.z * 1.1f + 9, 3);
        return ellipse(p, {0, 7.4f, 3.4f}, {4.6f, 2.8f, 3.9f}) <= 0.72f + n * 0.5f ? static_cast<int>(cream) : 0;
    });
    for (const float s : {-1.0f, 1.0f})
    {
        b.part(s < 0 ? Role::TENTACLE : Role::TENTACLE, {2.0f * s, 14.4f, 3.6f}, s * 0.6f);
        tube(b, {{2.0f * s, 14.2f, 3.8f}, {3.0f * s, 18.0f, 3.0f}, {4.6f * s, 21.6f, 1.6f}}, 1.5f, 1.0f, brown);
        tube(b, {{2.1f * s, 15.6f, 4.8f}, {3.1f * s, 18.2f, 4.0f}, {4.4f * s, 20.8f, 2.6f}}, 0.7f, 0.5f, pink);
        b.ellipsoid({4.7f * s, 22.0f, 1.4f}, {1.1f, 1.1f, 1.1f}, dark);
    }
    b.part(Role::TAIL, {0, 6, -4.4f}).fill({-4, 3, -10}, {4, 12, -3}, [&](Vec3 p) {
        const float n = valueNoise(p.x + 5, p.y + 5, p.z + 5, 8);
        return ellipse(p, {0, 7.4f, -6.0f}, {2.9f, 3.1f, 2.7f}) <= 0.75f + n * 0.5f ? static_cast<int>(cream) : 0;
    });
    b.ellipsoid({0, 7.6f, 7.2f}, {0.9f, 0.9f, 0.7f}, star); // えりの星飾り
    return b.build();
}

// ---------------------------------------------------------------- 救助対象
ModelPtr makeRescue()
{
    const Mat coat = modelMat(0xE8B23C), coatDark = modelMat(0xB07A24), skin = modelMat(0xE9C9A4), ink = modelMat(0x14161F), bone = modelMat(0xF4F1E4, 0.0f, 0.3f);
    const Mat wood = modelMat(0x6B4A2E), red = modelMat(0xE8302A), lamp = modelMat(0xFF5A4A, 5.0f), blush = modelMat(0xF08A8A);
    ModelBuilder b("rescue");
    b.part(Role::BODY, {0, 0, 0}).fill({-6, 0, -6}, {6, 9, 7}, [&](Vec3 p) { // 座り込んだ体
        const float e = ellipse(p, {0, 3.4f, 0}, {4.8f, 5.2f, 4.2f});
        if (e <= 1.0f)
        {
            return static_cast<int>(std::fabs(p.x) < 0.5f && p.z > 0 ? coatDark : coat);
        }
        return p.y < 1.9f && std::fabs(std::fabs(p.x) - 2.4f) < 1.2f && p.z > 0 && p.z < 6.4f ? static_cast<int>(p.z > 4.8f ? wood : coatDark) : 0;
    });
    b.part(Role::HEAD, {0, 7.4f, 0}).ellipsoid({0, 10.6f, 0.4f}, {4.0f, 3.7f, 3.7f}, skin);
    b.fill({-7, 9, -6}, {7, 17, 7}, [&](Vec3 p) { // 探検帽
        const float d = std::sqrt(p.x * p.x + sq(p.z - 0.2f));
        if (p.y > 11.8f && p.y < 12.8f && d < 5.9f)
        {
            return static_cast<int>(coatDark);
        }
        return p.y >= 12.8f && ellipse(p, {0, 12.6f, 0.2f}, {4.2f, 3.0f, 4.0f}) <= 1.0f ? static_cast<int>(p.y < 13.6f ? red : coat) : 0;
    });
    eyes(b, 1.7f, 10.4f, 1.5f, 0.6f, 0.9f, ink);
    eyes(b, 2.8f, 9.2f, 1.5f, 0.7f, 0.5f, blush);
    b.part(Role::ARM_R, {4.0f, 6, 1}).limb({3.8f, 6, 1}, {6.2f, 7.6f, 2.0f}, 1.3f, 1.0f, coat); // 救難信号の旗
    b.limb({6.4f, 1.0f, 2.0f}, {6.4f, 19.0f, 2.0f}, 0.5f, 0.5f, wood).ellipsoid({6.4f, 19.6f, 2.0f}, {1.1f, 1.1f, 1.1f}, lamp);
    b.fill({6.6f, 13, 1.6f}, {13, 18.6f, 2.6f}, [&](Vec3 p) {
        const float wave = std::sin(p.x * 0.9f) * 0.6f;
        if (std::fabs(p.y - 15.8f - wave) > 2.3f)
        {
            return 0;
        }
        const float x = p.x - 9.6f, y = p.y - 15.8f - wave;
        return static_cast<int>((std::fabs(x) < 0.6f && std::fabs(y) < 1.6f) || (std::fabs(y) < 0.6f && std::fabs(x) < 1.6f) ? red : bone);
    });
    return b.build();
}

// ---------------------------------------------------------------- アイテム
struct ItemLook
{
    uint32_t color;
    int shape; // 0:薬瓶 1:木の実 2:りんご 3:種 4:玉 5:トゲ 6:コイン
    float size;
};

ItemLook itemLook(ITEM_TYPE _type)
{
    switch (_type)
    {
    case ITEM_HEAL_SMALL: return {0x6CF08A, 0, 0.85f};
    case ITEM_HEAL_MEDIUM: return {0x5AC8FF, 0, 1.0f};
    case ITEM_HEAL_LARGE: return {0xFF7AD8, 0, 1.2f};
    case ITEM_ORAN_BERRY: return {0x4A7CFF, 1, 1.0f};
    case ITEM_SITRUS_BERRY: return {0xFFD23A, 1, 1.15f};
    case ITEM_APPLE: return {0xF04438, 2, 0.95f};
    case ITEM_BIG_APPLE: return {0xFF6A3A, 2, 1.3f};
    case ITEM_REVIVER_SEED: return {0xFFE27A, 3, 1.15f};
    case ITEM_BLAST_SEED: return {0xFF5A2A, 3, 1.0f};
    case ITEM_QUICK_SEED: return {0x5AF0E0, 3, 1.0f};
    case ITEM_WARP_ORB: return {0xB06AFF, 4, 1.0f};
    case ITEM_SLUMBER_ORB: return {0x6A8CFF, 4, 1.0f};
    case ITEM_ESCAPE_ORB: return {0x6CF0A0, 4, 1.0f};
    case ITEM_PETRIFY_ORB: return {0xE8C85A, 4, 1.0f};
    case ITEM_IRON_THORN: return {0xC4D0E4, 5, 1.0f};
    case ITEM_POKE_COIN: return {0xFFD23A, 6, 1.0f};
    default: return {0xFFFFFF, 4, 1.0f};
    }
}

ModelPtr makeItem(ITEM_TYPE _type)
{
    const ItemLook look = itemLook(_type);
    const float k = look.size;
    const Mat glass = modelMat(0xE4F4FA, 0.2f, 0.9f), cork = modelMat(0x7A5634), leaf = modelMat(0x3E9A46, 0, 0.1f, MAT_LEAF), brass = modelMat(0xB98A3C, 0.0f, 0.6f);
    ModelBuilder b("item" + std::to_string(_type));
    b.model().floats = true;
    b.part(Role::SPIN, {0, 4, 0});
    const Vec3 c(0, 4.6f, 0);
    if (look.shape == 0)
    {
        const Mat liquid = modelMat(look.color, 1.8f, 0.9f);
        b.fill({-5, 0, -5}, {5, 12, 5}, [&](Vec3 p) {
            const float d = std::sqrt(p.x * p.x + p.z * p.z);
            const float e = ellipse(p, {0, 3.8f * k, 0}, {3.4f * k, 3.2f * k, 3.4f * k});
            if (e <= 1.0f)
            {
                return static_cast<int>(p.y < 4.6f * k ? liquid : glass);
            }
            if (d < 1.3f * k && p.y > 4.0f * k && p.y < 8.2f * k)
            {
                return static_cast<int>(glass);
            }
            return d < 1.5f * k && p.y >= 8.2f * k && p.y < 9.6f * k ? static_cast<int>(cork) : 0;
        });
    }
    else if (look.shape == 1 || look.shape == 2)
    {
        const Mat skin = modelMat(look.color, 0.25f, 0.6f);
        b.fill({-5, 0, -5}, {5, 11, 5}, [&](Vec3 p) {
            const float d = std::sqrt(p.x * p.x + p.z * p.z);
            const float dent = look.shape == 2 ? std::max(0.0f, 1.4f - d) * 1.1f : 0.0f;
            return ellipse(p, c, Vec3(3.4f * k, (look.shape == 1 ? 3.8f : 3.1f) * k, 3.4f * k)) <= 1.0f && p.y < c.y + 3.0f * k - dent ? static_cast<int>(skin) : 0;
        });
        b.limb({0, c.y + 2.2f * k, 0}, {0.6f, c.y + 4.4f * k, 0}, 0.45f, 0.4f, cork);
        b.ellipsoid({1.9f, c.y + 3.8f * k, 0}, {1.8f, 0.6f, 1.0f}, leaf);
    }
    else if (look.shape == 3)
    {
        const Mat skin = modelMat(look.color, 1.2f, 0.4f);
        b.fill({-5, 0, -5}, {5, 11, 5}, [&](Vec3 p) {
            const float t = (p.y - 1.4f) / (7.0f * k);
            const float d = std::sqrt(p.x * p.x + p.z * p.z);
            return t >= 0 && t <= 1 && d < 2.9f * k * std::sin(std::pow(t, 0.7f) * PI_F) ? static_cast<int>(std::fabs(p.x) < 0.3f ? cork : skin) : 0;
        });
        b.ellipsoid({1.4f, 8.6f * k, 0}, {1.7f, 0.6f, 0.9f}, leaf).ellipsoid({-1.4f, 8.9f * k, 0}, {1.7f, 0.6f, 0.9f}, leaf);
    }
    else if (look.shape == 4)
    {
        const Mat core = modelMat(look.color, 2.6f, 0.9f);
        b.ellipsoid({0, 5, 0}, {3.4f, 3.4f, 3.4f}, core);
        b.fill({-5, 0, -5}, {5, 10, 5}, [&](Vec3 p) {
            const float d = std::sqrt(p.x * p.x + p.z * p.z);
            return (std::fabs(p.y - 5.0f) < 0.6f && d < 4.4f && d > 3.0f) ? static_cast<int>(brass) : 0;
        });
        b.ellipsoid({-1.2f, 6.6f, 2.0f}, {1.0f, 1.0f, 1.0f}, glass);
    }
    else if (look.shape == 5)
    {
        const Mat steel = modelMat(look.color, 0.15f, 0.9f), dark = modelMat(0x565A6A, 0, 0.6f);
        for (int i = 0; i < 3; ++i)
        {
            const float a = i * 2.0f * PI_F / 3.0f;
            b.limb({std::sin(a) * 1.4f, 1.0f, std::cos(a) * 1.4f}, {std::sin(a) * 2.8f, 9.2f, std::cos(a) * 2.8f}, 1.2f, 0.25f, steel);
        }
        b.ellipsoid({0, 2.4f, 0}, {2.3f, 1.2f, 2.3f}, dark);
    }
    else
    {
        const Mat gold = modelMat(look.color, 0.8f, 0.95f);
        b.fill({-5, 0, -2}, {5, 10, 2}, [&](Vec3 p) {
            const float d = std::sqrt(p.x * p.x + sq(p.y - 5.0f));
            if (d > 4.1f || std::fabs(p.z) > 0.8f)
            {
                return 0;
            }
            const bool mark = std::fabs(p.x) < 0.5f && std::fabs(p.y - 5.0f) < 2.2f;
            return static_cast<int>(d > 3.3f || mark ? brass : gold);
        });
    }
    return b.build();
}

uint32_t trapColor(TRAP_TYPE _type)
{
    switch (_type)
    {
    case TRAP_POISON: return 0xB04AFF;
    case TRAP_SLEEP: return 0x5A8CFF;
    case TRAP_WARP: return 0x3CF5D8;
    case TRAP_BLAST: return 0xFF5A2A;
    default: return 0xFF2A5A;
    }
}

ModelPtr makeTrap(TRAP_TYPE _type)
{
    const Mat plate = modelMat(0x565A6A, 0, 0.6f), rim = modelMat(0x3A3642), glowMat = modelMat(trapColor(_type), 2.4f);
    ModelBuilder b("trap" + std::to_string(_type));
    b.model().castsShadow = false;
    const int spokes = 3 + static_cast<int>(_type);
    b.part(Role::BODY, {0, 0, 0}).fill({-8, 0, -8}, {8, 1, 8}, [&](Vec3 p) {
        const float d = std::sqrt(p.x * p.x + p.z * p.z);
        const float a = std::atan2(p.x, p.z);
        if (d > 7.2f || p.y > 1.0f)
        {
            return 0;
        }
        if (p.y < 0.5f)
        {
            return static_cast<int>(rim);
        }
        const bool ring = std::fabs(d - 6.0f) < 0.45f || std::fabs(d - 2.6f) < 0.4f;
        const bool ray = d > 2.6f && d < 6.0f && std::fabs(std::sin(a * spokes * 0.5f)) * d < 0.5f;
        return static_cast<int>(ring || ray || d < 0.9f ? glowMat : plate);
    });
    if (_type == TRAP_BLAST || _type == TRAP_MONSTER)
    {
        const Mat spike = modelMat(0x9AA2B4, 0, 0.75f);
        for (int i = 0; i < 4; ++i)
        {
            const float a = i * PI_F * 0.5f + PI_F * 0.25f;
            b.limb({std::sin(a) * 4.3f, 0.6f, std::cos(a) * 4.3f}, {std::sin(a) * 4.3f, 3.4f, std::cos(a) * 4.3f}, 0.9f, 0.2f, spike);
        }
    }
    return b.build();
}

ModelPtr makeEmblem()
{
    const Mat gold = modelMat(0xFFD23A, 0.8f, 0.95f), brass = modelMat(0xB98A3C, 0.0f, 0.6f), gem = modelMat(0x5AC8FF, 3.4f, 0.9f), silver = modelMat(0xCBD8F0, 0.2f, 0.9f), dark = modelMat(0x93A6D0, 0.15f, 0.9f);
    ModelBuilder b("emblem");
    b.model().floats = true;
    b.part(Role::SPIN, {0, 12, 0}).fill({-20, 0, -3}, {20, 26, 3}, [&](Vec3 p) {
        const float x = p.x, y = p.y - 12.0f, d = std::sqrt(x * x + y * y);
        const float az = std::fabs(p.z);
        if (d < 3.6f)
        {
            return az < 2.6f - d * 0.3f ? static_cast<int>(gem) : 0;
        }
        const float a = std::atan2(x, y);
        const float seg = std::fabs(std::remainder(a, 2.0f * PI_F / 5.0f));
        const float r = 10.8f * std::cos(PI_F * 0.4f) / std::cos(PI_F * 0.4f - seg * 1.0f + 0.0f) * 1.0f;
        const float star = lerp(10.8f, 4.9f, clamp01(seg / (PI_F / 5.0f)));
        (void)r;
        if (d < star && az < 1.6f - d * 0.06f + 0.3f)
        {
            return static_cast<int>(d > star - 0.9f || d < 4.6f ? brass : gold);
        }
        const float ax = std::fabs(x); // 左右の翼
        if (ax > 6.0f && ax < 18.5f && az < 0.9f)
        {
            const float top = 6.5f + (ax - 6.0f) * 0.25f - 3.0f, len = 3.0f + std::sin((ax - 6.0f) / 12.5f * PI_F) * 5.5f;
            if (y < top && y > top - len)
            {
                return static_cast<int>(static_cast<int>(ax + y * 0.4f) % 3 == 0 ? dark : silver);
            }
        }
        return 0;
    });
    return b.build();
}
} // namespace

namespace models
{
const VoxelModel& hero()
{
    static const ModelPtr model = makeHero();
    return *model;
}

const VoxelModel& enemy(ENEMY_TYPE _type)
{
    static const std::array<ModelPtr, ENEMY_TYPE_NUMBER> all = {
        makeDeka(), makeGuri(), makeJelyf(), makeYummy(), makeCrystal(), makeSpider(), makeIron(), makeTatsu(), makeBall()};
    return *all[static_cast<size_t>(std::clamp(static_cast<int>(_type), 0, ENEMY_TYPE_NUMBER - 1))];
}

const VoxelModel& partner(PARTNER_SPECIES _species)
{
    static const std::array<ModelPtr, PARTNER_SPECIES_COUNT> all = {
        makeLeafFawn(), makeEmberPanda(), makeOtter(), makeThunderOwl(), makeCottonHare()};
    return *all[static_cast<size_t>(std::clamp(static_cast<int>(_species), 0, PARTNER_SPECIES_COUNT - 1))];
}

const VoxelModel& rescueTarget()
{
    static const ModelPtr model = makeRescue();
    return *model;
}

const VoxelModel& item(ITEM_TYPE _type)
{
    static std::array<ModelPtr, ITEM_TYPE_NUMBER> all;
    const size_t i = static_cast<size_t>(std::clamp(static_cast<int>(_type), 0, ITEM_TYPE_NUMBER - 1));
    if (!all[i])
    {
        all[i] = makeItem(static_cast<ITEM_TYPE>(i));
    }
    return *all[i];
}

const VoxelModel& trap(TRAP_TYPE _type)
{
    static std::array<ModelPtr, TRAP_TYPE_NUMBER> all;
    const size_t i = static_cast<size_t>(std::clamp(static_cast<int>(_type), 0, TRAP_TYPE_NUMBER - 1));
    if (!all[i])
    {
        all[i] = makeTrap(static_cast<TRAP_TYPE>(i));
    }
    return *all[i];
}

const VoxelModel& emblem()
{
    static const ModelPtr model = makeEmblem();
    return *model;
}

Vec3 itemGlow(ITEM_TYPE _type) { return srgbToLinear(itemLook(_type).color); }
Vec3 trapGlow(TRAP_TYPE _type) { return srgbToLinear(trapColor(_type)); }
} // namespace models

ModelInstance poseModel(const VoxelModel& _model, const Vec3& _pos, float _yaw, const AnimState& _anim, float _scale)
{
    ModelInstance out;
    out.model = &_model;
    const float t = _anim.time + _anim.seed * 3.7f;
    const float walk = _anim.walk * (1.0f - _anim.sleep);
    const float idle = 1.0f - _anim.sleep * 0.55f;

    // 体全体: 呼吸・歩きの弾み・攻撃の踏み込み・のけぞり
    float y = std::fabs(std::sin(_anim.walkPhase)) * 1.5f * walk;
    float squash = 1.0f + std::sin(t * (_anim.sleep > 0.5f ? 1.6f : 2.6f)) * 0.018f * idle;
    float lean = walk * 0.10f - _anim.hurt * 0.38f;
    float forward = -_anim.hurt * 2.6f;
    float twist = 0.0f;
    if (_model.floats)
    {
        y += 2.0f + std::sin(t * 1.9f) * 1.1f;
    }
    float swing = 0.0f;
    if (_anim.attack >= 0.0f)
    {
        // 溜め → 突進 → 戻り
        const float a = _anim.attack;
        const float wind = smoothstepf(0.0f, 0.25f, a) * (1.0f - smoothstepf(0.25f, 0.42f, a));
        const float hit = smoothstepf(0.25f, 0.45f, a) * (1.0f - smoothstepf(0.55f, 1.0f, a));
        forward += -3.0f * wind + 9.5f * hit;
        lean += -0.22f * wind + 0.42f * hit;
        y += hit * 1.6f;
        squash *= 1.0f - 0.12f * wind + 0.06f * hit;
        swing = -1.0f * wind + 1.9f * hit;
        twist = 0.25f * wind - 0.35f * hit;
    }
    if (_anim.cheer > 0.0f)
    {
        y += std::fabs(std::sin(t * 6.0f)) * 5.0f * _anim.cheer;
        swing -= 2.2f * _anim.cheer;
    }
    y -= _anim.sleep * 1.2f;
    lean += _anim.sleep * 0.16f;

    const float wide = 1.0f / std::sqrt(std::max(0.2f, squash));
    const Mat4 base = Mat4::translate(_pos + Vec3(std::sin(_yaw) * forward, y * _scale, std::cos(_yaw) * forward)) * Mat4::rotY(_yaw + twist) *
                      Mat4::rotX(lean) * Mat4::scale(Vec3(wide, squash, wide) * _scale);

    for (size_t i = 0; i < _model.parts.size() && i < ModelInstance::MAX_PARTS; ++i)
    {
        const ModelPart& part = _model.parts[i];
        Mat4 local;
        const float leg = std::sin(_anim.walkPhase + part.phase);
        switch (part.role)
        {
        case PartRole::HEAD:
            local = Mat4::rotX(std::sin(t * 1.3f + part.phase) * 0.045f + _anim.sleep * 0.42f - _anim.hurt * 0.25f) *
                    Mat4::rotZ(std::sin(t * 0.9f + 1.0f) * 0.035f + std::sin(_anim.walkPhase) * 0.05f * walk);
            break;
        case PartRole::LEG_L:
            local = Mat4::rotX(leg * 0.75f * walk);
            break;
        case PartRole::LEG_R:
            local = Mat4::rotX(-leg * 0.75f * walk);
            break;
        case PartRole::ARM_L:
            local = Mat4::rotX(-leg * 0.45f * walk - swing * 0.6f) * Mat4::rotZ(-std::sin(t * 1.7f) * 0.05f - _anim.cheer * 0.6f);
            break;
        case PartRole::ARM_R:
            local = Mat4::rotX(leg * 0.35f * walk + swing * 0.8f + std::sin(t * 1.7f + 0.4f) * 0.05f) * Mat4::rotZ(_anim.cheer * 0.6f);
            break;
        case PartRole::TAIL:
            local = Mat4::rotY(std::sin(t * 2.6f) * 0.28f * idle + std::sin(_anim.walkPhase) * 0.3f * walk) * Mat4::rotX(-0.42f * walk + std::sin(t * 1.9f) * 0.08f);
            break;
        case PartRole::CLOAK:
            local = Mat4::rotX(0.12f * walk + std::sin(t * 2.0f) * 0.02f) * Mat4::rotZ(std::sin(_anim.walkPhase) * 0.07f * walk);
            break;
        case PartRole::TENTACLE:
            local = Mat4::rotX(std::sin(t * 2.1f + part.phase) * 0.17f * idle + leg * 0.25f * walk) * Mat4::rotZ(std::cos(t * 1.7f + part.phase * 1.3f) * 0.15f * idle);
            break;
        case PartRole::SPIN:
            local = Mat4::rotY(t * (_model.floats ? 1.5f : 1.0f) + part.phase);
            break;
        case PartRole::ORBIT:
            local = Mat4::rotY(t * 1.8f + part.phase) * Mat4::translate(Vec3(0.0f, std::sin(t * 2.4f + part.phase) * 0.9f, 0.0f));
            break;
        case PartRole::FLAME:
        {
            const float f = 1.0f + 0.20f * std::sin(t * 13.0f) + 0.10f * std::sin(t * 23.0f + 1.0f);
            local = Mat4::rotY(t * 3.0f) * Mat4::rotZ(std::sin(t * 9.0f) * 0.12f) * Mat4::scale(Vec3(1.0f, f, 1.0f));
            break;
        }
        default:
            break;
        }
        out.pose[i] = base * Mat4::translate(part.pivot) * local;
    }
    return out;
}
