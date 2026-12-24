#include <array>

#include "Render3D/CreatureTools.h"

namespace
{
using namespace creature;

/// @brief 正面を向いた歯車。回転は部位の動きにまかせる
bool gearShape(float _x, float _y, float _radius, int _teeth)
{
    const float d = std::sqrt(_x * _x + _y * _y), a = std::atan2(_y, _x);
    return d < _radius + (std::sin(a * _teeth) > 0.0f ? 1.3f : 0.0f) && d > _radius * 0.34f;
}

/// @brief 小さな提灯。枝や角につるす
void hangLantern(ModelBuilder& _b, const Vec3& _top, float _size, Mat _frame, Mat _glow)
{
    _b.limb(_top, _top - Vec3(0, 1.6f * _size, 0), 0.3f, 0.3f, _frame);
    const Vec3 c = _top - Vec3(0, 3.4f * _size, 0);
    _b.fill(c - Vec3(2, 2.4f, 2) * _size, c + Vec3(2, 2.4f, 2) * _size, [=](Vec3 p) {
        const Vec3 q = p - c;
        const float d = std::sqrt(q.x * q.x + q.z * q.z);
        if (std::fabs(q.y) > 1.5f * _size) { return d < 1.1f * _size ? static_cast<int>(_frame) : 0; }
        return d < 1.7f * _size * (1.0f - 0.12f * sq(q.y / _size)) ? static_cast<int>(_glow) : 0;
    });
}

/// @brief 枯れ角の主。枯れ木でできた大鹿。角に灯がともっている
ModelPtr makeAntler()
{
    const Mat bark = modelMat(0x5E4A3C, 0.0f, 0.05f), barkDark = modelMat(0x3A2C28, 0.0f, 0.05f), barkLight = modelMat(0x8A705A, 0.0f, 0.05f), moss = modelMat(0x5E7E3A, 0, 0.1f, MAT_LEAF), dead = modelMat(0xA8743A, 0, 0.1f, MAT_LEAF);
    const Mat bone = modelMat(0xD8CDB4, 0.0f, 0.3f), eye = modelMat(0x7AFFC8, 5.5f), glow = modelMat(0xFFB04A, 5.0f), ink = modelMat(0x14101A);
    const auto wood = [&](const Vec3& p) {
        const float n = valueNoise(p.x * 1.1f + 40, p.y * 0.35f + 40, p.z * 1.1f + 40, 19);
        return n > 0.64f ? barkLight : n < 0.34f ? barkDark : bark;
    };
    ModelBuilder b("boss_antler");
    int i = 0;
    for (const float z : {6.0f, -7.0f})
    {
        for (const float s : {-1.0f, 1.0f})
        {
            b.part(s < 0 ? Role::LEG_L : Role::LEG_R, {4.4f * s, 14, z}, i++ % 3 == 0 ? 0.0f : PI_F);
            tube(b, {{4.0f * s, 15, z}, {5.4f * s, 8.5f, z - 1.4f}, {5.2f * s, 1.4f, z + 0.6f}}, 2.6f, 1.5f, bark);
            b.paint({-9, 0, -12}, {9, 17, 12}, [&](Vec3 p, Mat m) { return m == bark ? static_cast<int>(wood(p)) : 0; });
            for (int k = 0; k < 4; ++k) // 根のような足先
            {
                const float a = k * PI_F * 0.5f + 0.5f;
                b.limb({5.2f * s, 1.2f, z + 0.6f}, {5.2f * s + std::cos(a) * 3.2f, 0.4f, z + 0.6f + std::sin(a) * 3.2f}, 0.9f, 0.4f, barkDark);
            }
        }
    }
    b.part(Role::BODY, {0, 14, 0}).fill({-9, 9, -14}, {9, 27, 13}, [&](Vec3 p) {
        const float n = valueNoise(p.x * 0.4f + 9, p.y * 0.4f + 9, p.z * 0.4f + 9, 23);
        const float e = ellipse(p, {0, 17.6f, -1.0f}, {6.6f, 6.2f, 11.4f});
        if (e > 0.82f + n * 0.36f) { return 0; }
        const bool ribs = p.y < 17.0f && std::fabs(std::sin(p.z * 1.15f)) < 0.34f && std::fabs(p.x) > 3.0f; // あばらのような隙間
        return ribs ? (e > 0.7f ? 0 : static_cast<int>(ink)) : static_cast<int>(p.y > 21.0f && n > 0.42f ? moss : wood(p));
    });
    b.fill({-9, 12, 3}, {9, 32, 15}, [&](Vec3 p) { // 枯れ葉のたてがみ
        const float n = valueNoise(p.x * 0.8f + 9, p.y * 0.8f + 9, p.z * 0.8f + 9, 41);
        const float t = (p.y - 14.0f) / 15.0f, cz = 7.0f + t * 3.0f;
        return t > 0 && t < 1 && sq(p.x / (5.6f - t * 1.6f)) + sq((p.z - cz) / 4.4f) < 0.55f + n * 0.8f ? static_cast<int>(n > 0.58f ? dead : n > 0.40f ? moss : barkDark) : 0;
    });
    b.part(Role::HEAD, {0, 27, 10});
    b.limb({0, 25, 8.6f}, {0, 30, 11.0f}, 3.2f, 2.8f, bark);
    b.fill({-5, 22, 8}, {5, 35, 22}, [&](Vec3 p) { // 骨のような長い顔
        const float t = (p.z - 9.0f) / 11.0f;
        if (t < 0 || t > 1) { return 0; }
        const float w = lerp(3.8f, 1.7f, t), cy = 31.0f - t * 5.0f, h = lerp(3.4f, 1.8f, t);
        const float e = sq(p.x / w) + sq((p.y - cy) / h);
        if (e > 1.0f) { return 0; }
        const bool socket = std::fabs(std::fabs(p.x) - 2.7f) < 1.1f && std::fabs(p.y - cy - 0.9f) < 1.1f && std::fabs(t - 0.32f) < 0.13f;
        const bool nostril = t > 0.88f && std::fabs(std::fabs(p.x) - 0.8f) < 0.45f && std::fabs(p.y - cy) < 0.6f;
        return static_cast<int>(socket ? eye : nostril ? ink : cellHash(p, 8) % 7 == 0 ? barkLight : bone);
    });
    for (const float s : {-1.0f, 1.0f})
    {
        b.limb({3.0f * s, 31.4f, 10.0f}, {7.2f * s, 31.0f, 8.6f}, 1.2f, 0.6f, bark);
        tube(b, {{2.0f * s, 33.0f, 10.6f}, {4.6f * s, 37.0f, 9.0f}, {9.6f * s, 39.6f, 7.4f}, {13.6f * s, 43.6f, 6.0f}, {13.8f * s, 48.0f, 6.6f}}, 1.4f, 0.6f, bone);
        tube(b, {{5.0f * s, 37.4f, 8.8f}, {4.8f * s, 42.0f, 7.0f}, {7.0f * s, 46.6f, 6.4f}}, 1.0f, 0.5f, bone);
        tube(b, {{9.6f * s, 39.6f, 7.4f}, {14.0f * s, 38.6f, 9.4f}, {18.0f * s, 40.6f, 10.6f}}, 0.9f, 0.45f, bone);
        tube(b, {{12.0f * s, 42.0f, 6.6f}, {17.0f * s, 44.6f, 4.4f}}, 0.8f, 0.4f, bone);
        hangLantern(b, {17.4f * s, 40.0f, 10.4f}, 1.25f, barkDark, glow);
        hangLantern(b, {9.4f * s, 38.8f, 7.4f}, 0.95f, barkDark, glow);
        hangLantern(b, {16.4f * s, 44.0f, 4.6f}, 0.85f, barkDark, glow);
    }
    b.part(Role::TAIL, {0, 19, -12}).limb({0, 19, -12}, {0, 14, -16}, 1.6f, 0.8f, dead);
    return b.build();
}

/// @brief 霧の提灯魚。額の提灯で迷い子をさそう大魚
ModelPtr makeAngler()
{
    const Mat skin = modelMat(0x23484E, 0.0f, 0.5f), skinDark = modelMat(0x142C36, 0.0f, 0.5f), belly = modelMat(0x7AA8A0, 0.0f, 0.4f), fin = modelMat(0x3AA8A0, 0.5f, 0.6f), finEdge = modelMat(0x9CFFE8, 2.2f);
    const Mat tooth = modelMat(0xF2F4E4, 0.1f, 0.6f), mouth = modelMat(0x5A1830), eye = modelMat(0xE8FFD0, 4.0f), ink = modelMat(0x0A1016), paper = modelMat(0xFFC06A, 5.0f), hot = modelMat(0xFFF0C0, 6.5f), frame = modelMat(0x4A2E2A), spot = modelMat(0x6AF0E0, 3.4f);
    ModelBuilder b("boss_angler");
    b.model().floats = true;
    b.part(Role::BODY, {0, 16, -2}).fill({-14, 2, -16}, {14, 32, 16}, [&](Vec3 p) {
        const float n = valueNoise(p.x * 0.35f + 9, p.y * 0.35f + 9, p.z * 0.35f + 9, 37);
        const float taper = p.z < 0 ? 1.0f - sq(p.z / 17.0f) * 0.75f : 1.0f - sq(p.z / 18.0f) * 0.35f;
        const float e = sq(p.x / (11.4f * taper)) + sq((p.y - 16.0f) / (11.6f * taper)) + sq(p.z / 15.0f);
        if (e > 1.0f) { return 0; }
        // 大きく裂けた口
        const float jaw = 13.0f - sq(p.x) * 0.030f;
        if (p.z > 1.0f && std::fabs(p.y - jaw) < (p.z - 0.4f) * 0.36f)
        {
            return e < 0.55f ? static_cast<int>(mouth) : 0;
        }
        if (p.y < 9.4f + n * 3.0f) { return static_cast<int>(belly); }
        if (cellHash(p, 12) % 61 == 0 && p.y > 15.0f) { return static_cast<int>(spot); }
        return static_cast<int>(n > 0.56f ? skinDark : skin);
    });
    for (int k = -4; k <= 4; ++k) // 上下のとがった歯
    {
        const float x = k * 2.0f, z = 13.6f - sq(x) * 0.075f, len = 3.0f + (k % 2 == 0 ? 1.7f : 0.0f);
        const float gap = (z - 0.4f) * 0.36f, jaw = 13.0f - sq(x) * 0.030f;
        b.limb({x, jaw + gap + 0.4f, z - 0.6f}, {x, jaw + gap - len, z + 0.4f}, 0.8f, 0.25f, tooth);
        b.limb({x + 1.0f, jaw - gap - 0.4f, z - 0.6f}, {x + 1.0f, jaw - gap + len * 0.8f, z + 0.4f}, 0.75f, 0.25f, tooth);
    }
    for (const float s : {-1.0f, 1.0f})
    {
        b.ellipsoid({8.2f * s, 21.4f, 8.0f}, {2.5f, 2.7f, 2.5f}, eye).ellipsoid({9.4f * s, 21.4f, 9.8f}, {1.2f, 1.4f, 1.0f}, ink);
        b.limb({5.0f * s, 25.0f, 8.6f}, {10.6f * s, 23.8f, 7.6f}, 1.2f, 0.9f, skinDark); // まゆのような出っぱり
        b.part(s < 0 ? Role::ARM_L : Role::TENTACLE, {10.0f * s, 14, -2}, s).fill({s < 0 ? -23.0f : 9.0f, 5, -10}, {s < 0 ? -9.0f : 23.0f, 21, 3}, [&](Vec3 p) { // 胸びれ
            const float t = (std::fabs(p.x) - 9.4f) / 12.0f;
            if (t < 0 || t > 1) { return 0; }
            const float z = -2.0f - t * 4.0f, y = 14.0f - t * 3.4f, h = 1.6f + t * 5.2f;
            if (std::fabs(p.z - z) > 0.7f || std::fabs(p.y - y) > h - 0.8f * std::fabs(std::sin(p.y * 1.4f)) * t * 3.0f) { return 0; }
            return static_cast<int>(t > 0.88f || std::fabs(p.y - y) > h - 1.0f ? finEdge : static_cast<int>(p.y + 30.0f) % 3 == 0 ? skin : fin);
        });
    }
    b.part(Role::TAIL, {0, 16, -13}).fill({-2, 4, -28}, {2, 29, -11}, [&](Vec3 p) { // 尾びれ
        const float t = (-12.0f - p.z) / 14.0f;
        if (t < 0 || t > 1) { return 0; }
        const float h = t < 0.35f ? 3.4f : lerp(3.4f, 11.6f, (t - 0.35f) / 0.65f), dy = std::fabs(p.y - 16.4f);
        if (std::fabs(p.x) > (t < 0.35f ? 2.0f : 0.8f) || dy > h || (t > 0.75f && dy < (t - 0.75f) * 14.0f)) { return 0; }
        return static_cast<int>(t < 0.35f ? skin : dy > h - 1.0f ? finEdge : static_cast<int>(p.y * 0.7f) % 2 == 0 ? fin : skin);
    });
    b.part(Role::CLOAK, {0, 26, -2}).fill({-1, 24, -12}, {1, 36, 5}, [&](Vec3 p) { // 背びれ
        const float t = (4.0f - p.z) / 15.0f;
        const float top = 26.0f + 7.6f * std::sin(clamp01(t) * PI_F) - 1.2f * std::fabs(std::sin(p.z * 1.2f));
        return t > 0 && t < 1 && p.y < top && std::fabs(p.x) < 0.7f ? static_cast<int>(p.y > top - 1.0f ? finEdge : static_cast<int>(p.z + 30.0f) % 3 == 0 ? skin : fin) : 0;
    });
    b.part(Role::HEAD, {0, 27, 5}); // 額からのびる竿と提灯
    tube(b, {{0, 26.4f, 4.6f}, {0, 34.0f, 6.0f}, {0, 38.0f, 12.0f}, {0, 35.0f, 18.0f}}, 1.1f, 0.5f, skinDark);
    b.fill({-5, 22, 13}, {5, 35, 23}, [&](Vec3 p) {
        const Vec3 q = p - Vec3(0, 28.6f, 18.0f);
        const float d = std::sqrt(q.x * q.x + q.z * q.z), ay = std::fabs(q.y);
        if (ay > 4.2f && ay < 5.4f) { return d < 2.4f ? static_cast<int>(frame) : 0; }
        const float r = 4.2f * std::sqrt(std::max(0.0f, 1.0f - sq(q.y / 5.4f))) + (static_cast<int>(q.y + 40.0f) % 2 == 0 ? 0.25f : 0.0f);
        return ay <= 4.2f && d < r ? static_cast<int>(ay < 1.6f && d > r - 0.8f ? hot : paper) : 0;
    });
    b.box({-0.4f, 34, 17.6f}, {0.4f, 36, 18.4f}, frame).box({-0.4f, 20.4f, 17.6f}, {0.4f, 23.4f, 18.4f}, finEdge);
    return b.build();
}

/// @brief 石仮面の番人。砂の都を守る石像
ModelPtr makeGolem()
{
    const Mat sand = modelMat(0xC8A46A, 0.0f, 0.08f), sandDark = modelMat(0x94733E, 0.0f, 0.08f), sandLight = modelMat(0xE8CC94, 0.0f, 0.08f), gold = modelMat(0xF0B83A, 0.3f, 0.9f), turq = modelMat(0x2AB8A8, 0.4f, 0.7f), eye = modelMat(0x6AFFE8, 5.5f), ink = modelMat(0x2A1E14), lapis = modelMat(0x2A4AA0, 0.1f, 0.7f);
    const auto stone = [&](const Vec3& p) {
        const bool joint = std::fabs(std::remainder(p.y, 5.0f)) < 0.35f; // 石積みの目地
        const int h = cellHash({p.x * 0.35f, p.y * 0.35f, p.z * 0.35f}, 51) % 9;
        return joint ? sandDark : h == 0 ? sandDark : h < 3 ? sandLight : sand;
    };
    const auto block = [&](ModelBuilder& _b, const Vec3& _lo, const Vec3& _hi) {
        const Vec3 c = (_lo + _hi) * 0.5f, r = (_hi - _lo) * 0.5f;
        _b.fill(_lo, _hi, [&](Vec3 p) { // 角を落とした石
            const float ax = r.x - std::fabs(p.x - c.x), ay = r.y - std::fabs(p.y - c.y), az = r.z - std::fabs(p.z - c.z);
            return (ax < 0.7f) + (ay < 0.7f) + (az < 0.7f) >= 2 ? 0 : static_cast<int>(stone(p));
        });
    };
    ModelBuilder b("boss_golem");
    for (const float s : {-1.0f, 1.0f})
    {
        b.part(s < 0 ? Role::LEG_L : Role::LEG_R, {5.4f * s, 9, 0});
        block(b, {5.4f * s - 4.0f, 0, -4.4f}, {5.4f * s + 4.0f, 4.6f, 6.4f});
        block(b, {5.4f * s - 3.2f, 4.6f, -3.4f}, {5.4f * s + 3.2f, 10.4f, 3.6f});
        b.box({5.4f * s - 3.5f, 8.2f, -3.7f}, {5.4f * s + 3.5f, 9.4f, 3.9f}, gold);
    }
    b.part(Role::BODY, {0, 10, 0});
    block(b, {-7.6f, 10, -4.8f}, {7.6f, 16, 4.8f});
    block(b, {-11.0f, 15.6f, -6.0f}, {11.0f, 27, 6.0f});
    b.fill({-9, 16, 5}, {9, 27, 8}, [&](Vec3 p) { // 胸の飾り（日輪と羽）
        const float x = p.x, y = p.y - 21.4f, d = std::sqrt(x * x + y * y);
        if (p.z > 6.9f) { return 0; }
        if (d < 2.4f) { return static_cast<int>(d < 1.4f ? eye : gold); }
        if (d < 3.6f) { return static_cast<int>(lapis); }
        const float w = std::fabs(x);
        return w < 8.8f && w > 3.0f && y < 2.0f - (w - 3.0f) * 0.14f && y > -2.4f + (w - 3.0f) * 0.32f ? static_cast<int>(static_cast<int>(w * 0.9f) % 3 == 0 ? gold : static_cast<int>(w * 0.9f) % 3 == 1 ? turq : lapis) : 0;
    });
    b.box({-8.0f, 14.6f, -5.2f}, {8.0f, 16.2f, 5.2f}, gold);
    b.fill({-3, 6, 4.4f}, {3, 15, 6}, [&](Vec3 p) { return std::fabs(p.x) < 2.6f - (15.0f - p.y) * 0.06f ? static_cast<int>(static_cast<int>(p.y) % 3 == 0 ? gold : lapis) : 0; }); // 前垂れ
    b.part(Role::HEAD, {0, 27, 0});
    b.fill({-12, 26, -7}, {12, 45, 11}, [&](Vec3 p) { // 顔だけが大きな石仮面
        const float ax = std::fabs(p.x), y = p.y - 27.0f;
        const float half = y < 4.0f ? 5.6f + y * 0.7f : 8.4f;
        if (y < 0 || y > 16.0f || ax > half) { return 0; }
        const float front = 8.6f - sq(ax / 8.4f) * 3.4f;
        if (p.z > front || p.z < (y > 13.0f ? -2.0f : -5.0f)) { return 0; }
        const bool surface = p.z > front - 1.3f;
        if (surface)
        {
            if (y > 12.4f) { return static_cast<int>(std::fabs(std::remainder(p.x, 3.0f)) < 0.7f ? gold : y > 14.8f ? gold : lapis); } // 冠
            if (sq((ax - 3.9f) / 2.0f) + sq((y - 8.8f + (ax - 3.9f) * -0.18f) / 1.15f) < 1.0f) { return p.z > front - 0.8f ? 0 : static_cast<int>(eye); }
            if (std::fabs(y - 10.9f - (ax - 3.9f) * 0.15f) < 0.6f && ax > 1.4f && ax < 6.8f) { return static_cast<int>(ink); }
            if (std::fabs(y - 3.2f) < 0.9f && ax < 3.6f) { return static_cast<int>(static_cast<int>(ax * 1.0f) % 2 == 0 ? ink : sandLight); }
            if (ax > 4.6f && ax < 5.8f && y < 7.2f && y > 2.0f) { return static_cast<int>(turq); } // ほおの線
        }
        return static_cast<int>(stone(p));
    });
    b.box({-1.1f, 31.6f, 8.0f}, {1.1f, 37.0f, 10.0f}, sandLight); // 鼻すじ
    b.fill({-2.4f, 21.6f, 5.6f}, {2.4f, 28.4f, 8.6f}, [&](Vec3 p) { return std::fabs(p.x) < 1.0f + (p.y - 21.6f) * 0.14f ? static_cast<int>(static_cast<int>(p.y) % 2 == 0 ? gold : lapis) : 0; }); // あごひげ飾り
    for (const float s : {-1.0f, 1.0f})
    {
        b.part(s < 0 ? Role::ARM_L : Role::ARM_R, {13.4f * s, 24.6f, 0});
        block(b, {14.0f * s - 3.8f, 20.4f, -4.6f}, {14.0f * s + 3.8f, 28.4f, 4.6f});
        b.box({14.0f * s - 4.1f, 21.4f, -4.9f}, {14.0f * s + 4.1f, 22.6f, 4.9f}, gold);
        block(b, {14.6f * s - 3.0f, 12.4f, -2.8f}, {14.6f * s + 3.0f, 20.4f, 3.6f});
        block(b, {14.6f * s - 4.2f, 5.0f, -3.6f}, {14.6f * s + 4.2f, 12.6f, 5.4f});
        b.box({14.6f * s - 3.4f, 12.8f, -3.2f}, {14.6f * s + 3.4f, 14.2f, 4.0f}, turq);
    }
    return b.build();
}

/// @brief 炉心の巨人。胸が炉になっている鉄の巨人
ModelPtr makeFurnace()
{
    const Mat iron = modelMat(0x3E3C48, 0.0f, 0.7f), ironDark = modelMat(0x26242E, 0.0f, 0.7f), ironLight = modelMat(0x6A6878, 0.0f, 0.8f), rust = modelMat(0x8A4A2C, 0.0f, 0.3f), rivet = modelMat(0xB8905A, 0.0f, 0.8f);
    const Mat lava = modelMat(0xFF5A14, 4.8f), hot = modelMat(0xFFD23A, 6.5f), eye = modelMat(0xFFB03A, 5.5f), smoke = modelMat(0x5A565E);
    const auto plate = [&](const Vec3& p) { const float n = valueNoise(p.x * 0.3f + 9, p.y * 0.3f + 9, p.z * 0.3f + 9, 61); return n > 0.66f ? rust : n < 0.32f ? ironDark : iron; };
    ModelBuilder b("boss_furnace");
    for (const float s : {-1.0f, 1.0f})
    {
        b.part(s < 0 ? Role::LEG_L : Role::LEG_R, {5.0f * s, 9, 0}).fill({5.0f * s - 5, 0, -5}, {5.0f * s + 5, 10, 8}, [&](Vec3 p) {
            const float x = p.x - 5.0f * s;
            if (p.y < 3.6f) { return std::fabs(x) < 4.0f && p.z > -4.0f && p.z < 6.4f - p.y * 0.5f ? static_cast<int>(plate(p)) : 0; }
            return sq(x) + sq(p.z) < sq(p.y > 7.0f && p.y < 8.4f ? 3.6f : 2.8f) ? static_cast<int>(p.y > 7.0f && p.y < 8.4f ? ironLight : plate(p)) : 0;
        });
    }
    b.part(Role::BODY, {0, 9, 0}).fill({-14, 8, -11}, {14, 33, 13}, [&](Vec3 p) { // 樽のような胴
        const Vec3 c(0, 20.0f, 0);
        const float e = ellipse(p, c, {12.4f, 12.0f, 9.6f});
        if (e > 1.0f || p.y < 8.6f) { return 0; }
        const float x = p.x, y = p.y - 18.6f, door = std::sqrt(sq(x) + sq(y));
        if (p.z > 3.0f && door < 7.0f)
        {
            if (door > 5.8f) { return static_cast<int>(cellHash({std::atan2(x, y) * 1.2f, 0, 0}, 2) % 3 == 0 ? rivet : ironLight); }
            const bool bar = std::fabs(std::remainder(x, 2.8f)) < 0.55f || std::fabs(y) < 0.5f; // 炉の格子
            if (bar) { return e > 0.72f ? static_cast<int>(ironDark) : static_cast<int>(lava); }
            return e > 0.62f ? 0 : static_cast<int>(y < -1.0f + 2.0f * valueNoise(x * 0.6f + 9, 3, p.z * 0.6f + 9, 4) ? hot : lava);
        }
        if (std::fabs(p.y - 27.0f) < 0.8f || std::fabs(p.y - 11.6f) < 0.8f) { return static_cast<int>(static_cast<int>(std::atan2(p.x, p.z) * 5.0f + 40.0f) % 2 == 0 ? rivet : ironLight); }
        return static_cast<int>(plate(p));
    });
    for (const float s : {-1.0f, 1.0f}) // 背中の煙突
    {
        b.fill({7.0f * s - 3, 26, -9}, {7.0f * s + 3, 42, -2}, [&](Vec3 p) {
            const float d = std::sqrt(sq(p.x - 7.0f * s) + sq(p.z + 5.4f));
            const float r = p.y > 39.0f ? 2.9f : 2.3f;
            if (d > r) { return 0; }
            return static_cast<int>(p.y > 40.0f && d < 1.5f ? lava : p.y > 39.0f ? ironLight : static_cast<int>(p.y) % 5 == 0 ? rivet : ironDark);
        });
    }
    b.part(Role::HEAD, {0, 31, 2}).fill({-6, 29, -4}, {6, 40, 10}, [&](Vec3 p) { // 溶接面のような顔
        const float ax = std::fabs(p.x);
        if (ellipse(p, {0, 33.4f, 2.0f}, {5.0f, 5.0f, 5.0f}) > 1.0f) { return 0; }
        const bool visor = p.z > 3.6f && std::fabs(p.y - 34.4f) < 1.1f && ax < 3.8f;
        const bool vent = p.z > 3.6f && p.y < 32.2f && p.y > 29.6f && std::fabs(std::remainder(p.x, 1.6f)) < 0.4f;
        return static_cast<int>(visor ? eye : vent ? lava : p.y > 37.0f ? rivet : plate(p));
    });
    for (const float s : {-1.0f, 1.0f})
    {
        b.part(s < 0 ? Role::ARM_L : Role::ARM_R, {13.0f * s, 25, 0});
        b.ellipsoid({14.0f * s, 25.6f, 0}, {4.6f, 4.6f, 4.6f}, iron).fill({14.0f * s - 5, 20, -5}, {14.0f * s + 5, 31, 5}, [&](Vec3 p) { const float e = ellipse(p, {14.0f * s, 25.6f, 0}, {4.6f, 4.6f, 4.6f}); return e <= 1.0f && std::fabs(p.y - 25.6f) < 0.8f ? static_cast<int>(rivet) : 0; });
        b.limb({15.0f * s, 22.0f, 0.6f}, {16.6f * s, 14.6f, 3.0f}, 2.4f, 2.6f, ironDark);
        b.fill({17.0f * s - 6, 4, -2}, {17.0f * s + 6, 15, 11}, [&](Vec3 p) { // 大きな拳。指のあいだが赤く光る
            const Vec3 q = p - Vec3(17.0f * s, 9.6f, 4.4f);
            if (std::fabs(q.x) > 4.6f || std::fabs(q.y) > 4.4f || std::fabs(q.z) > 5.0f) { return 0; }
            const int edge = (std::fabs(q.x) > 3.8f) + (std::fabs(q.y) > 3.6f) + (std::fabs(q.z) > 4.2f);
            if (edge >= 2) { return 0; }
            return static_cast<int>(q.z > 1.4f && std::fabs(std::remainder(q.x + 1.2f, 2.4f)) < 0.35f ? lava : plate(p));
        });
    }
    for (const float s : {-1.0f, 1.0f})
    {
        b.part(Role::TENTACLE, {7.0f * s, 42, -5.4f}, s).ellipsoid({7.0f * s, 43.6f, -5.6f}, {2.2f, 1.8f, 2.2f}, smoke).ellipsoid({7.6f * s, 47.0f, -6.4f}, {1.6f, 1.4f, 1.6f}, smoke);
    }
    return b.build();
}

/// @brief 氷衣の女王。氷の羽と衣をまとう蛾
ModelPtr makeIceMoth()
{
    const Mat gown = modelMat(0xD8ECFF, 0.05f, 0.6f), gownBlue = modelMat(0x8EB8EA, 0.05f, 0.7f), fur = modelMat(0xF6FAFF, 0.1f), skin = modelMat(0xB8CCF0, 0.0f, 0.5f), ink = modelMat(0x18204A);
    const Mat ice = modelMat(0x6AD8FF, 1.0f, 0.95f), iceDeep = modelMat(0x3A7AD0, 0.7f, 0.95f), rim = modelMat(0xE8FFFF, 1.5f, 0.95f), violet = modelMat(0xA88AFF, 1.6f, 0.9f), eye = modelMat(0xFF9AE0, 5.0f), gold = modelMat(0xE8D8A0, 0.6f, 0.9f);
    ModelBuilder b("boss_moth");
    b.model().floats = true;
    b.part(Role::CLOAK, {0, 18, 0}).fill({-10, 0, -10}, {10, 20, 10}, [&](Vec3 p) { // 氷柱のすそを引く衣
        const float t = clamp01((p.y - 1.0f) / 18.0f), a = std::atan2(p.x, p.z), d = std::sqrt(p.x * p.x + p.z * p.z);
        const float r = lerp(8.6f, 2.6f, std::pow(t, 0.62f)) + 0.5f * std::sin(a * 9.0f) * (1.0f - t);
        const float hem = 0.6f + 3.2f * std::fabs(std::sin(a * 4.5f));
        if (d > r || p.y < hem) { return 0; }
        return static_cast<int>(p.y < hem + 1.6f ? ice : std::sin(a * 9.0f) > 0.45f ? gownBlue : gown);
    });
    b.part(Role::BODY, {0, 18, 0}).limb({0, 18, 0}, {0, 25, 0.4f}, 2.6f, 3.2f, gownBlue);
    b.fill({-7, 22, -5}, {7, 30, 6}, [&](Vec3 p) { // 毛皮のえり
        const float n = valueNoise(p.x + 9, p.y + 9, p.z + 9, 71);
        return ellipse(p, {0, 26.0f, 0}, {5.8f, 2.8f, 4.4f}) <= 0.66f + n * 0.55f ? static_cast<int>(fur) : 0;
    });
    b.ellipsoid({0, 24.6f, 4.2f}, {1.3f, 1.5f, 0.9f}, eye);
    b.part(Role::HEAD, {0, 28, 0}).ellipsoid({0, 31.6f, 0.4f}, {3.9f, 4.2f, 3.9f}, skin);
    b.fill({-6, 28, -6}, {6, 38, 4}, [&](Vec3 p) { return ellipse(p, {0, 32.4f, -0.8f}, {4.7f, 4.6f, 4.2f}) <= 1.0f && (p.z < 1.0f || p.y > 34.2f) ? static_cast<int>(fur) : 0; });
    b.paint({-4, 29.4f, 1}, {4, 33.6f, 6}, [&](Vec3 p, Mat m) { // つりあがった目
        const float ax = std::fabs(p.x);
        if (m != skin) { return 0; }
        return std::fabs(p.y - 31.8f - (ax - 2.0f) * 0.55f) < 0.75f && ax > 0.9f && ax < 3.2f ? static_cast<int>(eye) : std::fabs(p.y - 30.0f) < 0.4f && ax < 0.8f ? static_cast<int>(ink) : 0;
    });
    for (int k = -2; k <= 2; ++k) // 氷の冠
    {
        b.limb({k * 1.9f, 35.4f, 1.2f - std::fabs(k * 0.6f)}, {k * 2.9f, 40.8f - std::fabs(k * 1.5f), 1.0f}, 0.9f, 0.3f, k == 0 ? rim : ice);
    }
    b.fill({-5, 34.6f, -4}, {5, 36, 5}, [&](Vec3 p) { const float d = std::sqrt(sq(p.x) + sq(p.z + 0.2f)); return d < 4.5f && d > 3.2f ? static_cast<int>(gold) : 0; });
    for (const float s : {-1.0f, 1.0f})
    {
        tube(b, {{1.8f * s, 35.4f, 1.6f}, {5.4f * s, 39.6f, 3.4f}, {10.4f * s, 40.6f, 5.0f}, {13.4f * s, 38.0f, 6.0f}}, 0.6f, 0.4f, fur); // 羽のような触角
        for (int k = 0; k < 6; ++k)
        {
            const float t = 0.25f + k * 0.13f;
            const Vec3 c(lerp(2.0f, 13.0f, t) * s, 36.0f + std::sin(t * PI_F * 0.72f) * 5.0f, 2.0f + t * 4.0f);
            b.limb(c, c + Vec3(0.6f * s, 2.0f, 0), 0.35f, 0.3f, fur).limb(c, c - Vec3(0, 1.6f, 0), 0.35f, 0.3f, fur);
        }
        b.part(s < 0 ? Role::ARM_L : Role::ARM_R, {4.0f * s, 25, 1.4f});
        tube(b, {{3.8f * s, 25.0f, 1.0f}, {7.4f * s, 21.0f, 3.4f}, {9.0f * s, 23.4f, 7.6f}}, 1.1f, 0.8f, skin);
        b.limb({9.0f * s, 23.6f, 7.8f}, {9.4f * s, 26.4f, 9.4f}, 0.9f, 0.3f, ice);
        // 大きな氷の羽（上下2枚）
        b.part(Role::TENTACLE, {2.4f * s, 25, -2.4f}, s * 1.2f).fill({s < 0 ? -27.5f : 1.0f, 2, -7}, {s < 0 ? -1.0f : 27.5f, 47, 0}, [&](Vec3 p) {
            const float ax = std::fabs(p.x);
            if (std::fabs(p.z + 2.6f + ax * 0.09f) > 0.75f) { return 0; }
            const float ua = std::atan2(p.y - 25.0f, ax - 1.0f), ud = std::sqrt(sq(p.y - 25.0f) + sq(ax - 1.0f));
            // 角度ごとの長さで輪郭をつくる
            const float upper = ua > -0.12f && ua < 1.34f ? 25.6f * std::pow(std::sin(clamp01((ua + 0.12f) / 1.46f) * PI_F), 0.42f) + 1.4f * std::sin(ua * 21.0f) : 0.0f;
            const float lower = ua > -1.42f && ua <= -0.12f ? 20.0f * std::pow(std::sin(clamp01((ua + 1.42f) / 1.30f) * PI_F), 0.5f) + 1.6f * std::sin(ua * 24.0f) : 0.0f;
            const float edge = std::max(upper, lower);
            if (ud > edge) { return 0; }
            if (ud > edge - 1.3f) { return static_cast<int>(rim); }
            if (std::fabs(std::remainder(ua, 0.26f)) * ud < 0.42f) { return static_cast<int>(rim); } // 葉脈のような氷の筋
            const float ringX = (ax - (upper > 0 ? 14.6f : 9.6f)), ringY = p.y - (upper > 0 ? 35.4f : 15.0f), rd = std::sqrt(sq(ringX) + sq(ringY));
            if (rd < 4.4f) { return static_cast<int>(rd < 1.6f ? eye : rd < 2.9f ? violet : iceDeep); } // 目玉模様
            return static_cast<int>(ud > edge * 0.66f ? ice : cellHash({p.x * 0.4f, p.y * 0.4f, 0}, 5) % 4 == 0 ? ice : iceDeep);
        });
    }
    return b.build();
}

/// @brief 大時計の主。文字盤の顔と、長針・短針の腕を持つ
ModelPtr makeClock()
{
    const Mat wood = modelMat(0x5A3226, 0.0f, 0.5f), woodDark = modelMat(0x371E1C, 0.0f, 0.5f), woodLight = modelMat(0x8A5638, 0.0f, 0.5f), brass = modelMat(0xE0A83E, 0.15f, 0.95f), brassDark = modelMat(0x9A6A2A, 0.0f, 0.9f);
    const Mat face = modelMat(0xFFF2D0, 1.0f, 0.4f), ink = modelMat(0x1E1620), eye = modelMat(0xFF4A3A, 5.5f), dark = modelMat(0x120C16), glow = modelMat(0xFFC85A, 4.6f), steel = modelMat(0xB8C4D8, 0.1f, 0.95f);
    ModelBuilder b("boss_clock");
    int i = 0;
    for (const float x : {-6.0f, 6.0f})
    {
        for (const float z : {-3.4f, 3.4f})
        {
            b.part(x < 0 ? Role::LEG_L : Role::LEG_R, {x, 5, z}, i++ * PI_F);
            tube(b, {{x, 5.6f, z}, {x * 1.3f, 3.0f, z * 1.3f}, {x * 1.2f, 0.9f, z * 1.5f}}, 1.7f, 1.2f, woodDark); // 猫足
            b.ellipsoid({x * 1.2f, 1.0f, z * 1.6f}, {1.6f, 1.1f, 1.6f}, brass);
        }
    }
    b.part(Role::BODY, {0, 5, 0}).fill({-10, 4, -6}, {10, 29, 7}, [&](Vec3 p) { // 箱の胴。ガラス戸の中に振り子
        const float ax = std::fabs(p.x);
        const bool plinth = p.y < 8.0f, cornice = p.y > 26.6f;
        const float hx = plinth || cornice ? 9.0f : 7.6f, hz = plinth || cornice ? 5.6f : 4.6f;
        if (p.y < 4.6f || ax > hx || std::fabs(p.z) > hz) { return 0; }
        if (!plinth && !cornice)
        {
            const bool window = ax < 5.2f && p.y > 9.6f && p.y < 25.0f + std::sqrt(std::max(0.0f, 1.0f - sq(p.x / 5.2f))) * 1.2f;
            if (window && p.z > -2.6f) { return 0; }
            if (window) { return static_cast<int>(dark); }
            if (p.z > hz - 1.0f && ax < 5.9f && p.y > 9.0f) { return static_cast<int>(brass); }
        }
        const float grain = valueNoise(p.x * 1.2f + 40, p.y * 0.2f + 40, p.z * 1.2f + 40, 83);
        return static_cast<int>(plinth && p.y > 7.0f ? brass : cornice && p.y < 27.6f ? brass : grain > 0.62f ? woodLight : grain < 0.36f ? woodDark : wood);
    });
    b.part(Role::TENTACLE, {0, 25, 1}, 0.0f); // 振り子
    b.limb({0, 25.0f, 1.0f}, {0, 14.4f, 1.0f}, 0.45f, 0.45f, brass).fill({-4, 9.6f, 0}, {4, 17, 2}, [&](Vec3 p) { const float d = std::sqrt(sq(p.x) + sq(p.y - 13.2f)); return d < 3.2f ? static_cast<int>(d < 1.4f ? glow : d > 2.6f ? brassDark : brass) : 0; });
    b.part(Role::HEAD, {0, 28, 0}).fill({-13, 28, -6}, {13, 54, 8}, [&](Vec3 p) {
        const float x = p.x, y = p.y - 38.4f, d = std::sqrt(x * x + y * y), ax = std::fabs(x);
        // 屋根と飾り
        if (p.y > 48.0f && p.y < 48.0f + 5.4f * (1.0f - ax / 8.0f) && ax < 8.0f && std::fabs(p.z) < 3.4f) { return static_cast<int>(ax < 1.2f && p.y > 51.2f ? glow : wood); }
        if (d > 11.0f || p.y < 28.4f)
        {
            return p.y < 31.0f && p.y > 28.0f && ax < 8.0f && std::fabs(p.z) < 4.6f ? static_cast<int>(woodDark) : 0;
        }
        const float front = 4.6f;
        if (p.z > front + (d > 9.4f ? 1.2f : 0.0f) || p.z < -4.6f) { return 0; }
        if (d > 9.4f) { return static_cast<int>(p.z > 3.4f ? brass : wood); }
        if (p.z < front - 1.0f) { return static_cast<int>(wood); }
        // 文字盤。12の目盛り、にらむ目、口のように開いた歯車窓
        const float a = std::atan2(x, y);
        if (d > 7.2f && d < 9.0f && std::fabs(std::remainder(a, PI_F / 6.0f)) * d < 0.55f) { return static_cast<int>(ink); }
        if (std::fabs(ax - 3.4f) < 2.0f && std::fabs(y - 1.6f + (ax - 3.4f) * -0.42f) < 1.0f) { return static_cast<int>(eye); }
        if (std::fabs(ax - 3.4f) < 2.5f && std::fabs(y - 3.2f + (ax - 3.4f) * -0.42f) < 0.5f) { return static_cast<int>(ink); }
        if (sq(x / 4.4f) + sq((y + 4.2f) / 1.9f) < 1.0f) { return static_cast<int>(static_cast<int>(ax * 1.0f + 0.5f) % 2 == 0 ? ink : brassDark); }
        return static_cast<int>(face);
    });
    for (const float s : {-1.0f, 1.0f}) // 針の腕
    {
        const bool longHand = s > 0;
        const float len = longHand ? 19.0f : 13.0f;
        b.part(s < 0 ? Role::ARM_L : Role::ARM_R, {9.6f * s, 25, 2});
        b.fill({9.6f * s - 3, 22, 0}, {9.6f * s + 3, 28, 5}, [&](Vec3 p) { return gearShape(p.x - 9.6f * s, p.y - 25.0f, 2.2f, 8) && std::fabs(p.z - 2.4f) < 1.0f ? static_cast<int>(brass) : 0; });
        const Vec3 a(9.6f * s, 25, 2.4f), tip(9.6f * s + (longHand ? 12.0f : -9.0f), 25.0f - len * 0.36f, 2.4f + len * 0.62f);
        b.limb(a, tip, 0.7f, 0.7f, longHand ? steel : brassDark);
        const Vec3 dir = normalize(tip - a);
        b.fill(tip - Vec3(5, 5, 5), tip + Vec3(5, 5, 5), [&](Vec3 p) { // 剣先のような針の先
            const float t = dot(p - tip, dir);
            const Vec3 off = (p - tip) - dir * t;
            const float w = t < 0 ? 2.6f + t * 0.5f : 2.6f - t * 0.55f;
            return t > -4.4f && t < 4.6f && length(Vec3(off.x, off.y, off.z)) < w && std::fabs(off.y) < 0.9f ? static_cast<int>(longHand ? steel : brass) : 0;
        });
    }
    for (int k = 0; k < 3; ++k) // まわりを巡る歯車
    {
        b.part(Role::ORBIT, {0, 34, 0}, k * 2.1f).fill({14, 30, -4}, {23, 39, 4}, [&](Vec3 p) { return std::fabs(p.x - 18.0f) < 0.8f && gearShape(p.z, p.y - 34.0f - k, 2.4f, 8) ? static_cast<int>(k == 1 ? steel : brass) : 0; });
    }
    return b.build();
}

/// @brief ヨナカ。夜そのもの。胸の奥に、消えかけた大きな灯がある
ModelPtr makeYonaka()
{
    const Mat night = modelMat(0x120E2C, 0.02f, 0.2f), nightBlue = modelMat(0x241C58, 0.05f, 0.2f), hem = modelMat(0x4A34A0, 0.5f), star = modelMat(0xFFF6D8, 5.0f), starBlue = modelMat(0x8FB0FF, 3.6f);
    const Mat moon = modelMat(0xFFF0C0, 3.2f, 0.5f), glass = modelMat(0x5A5478, 0.05f, 0.9f), frame = modelMat(0x8A7A5A, 0.0f, 0.8f), ember = modelMat(0xFF7A2A, 5.0f), hot = modelMat(0xFFD88A, 6.5f), hand = modelMat(0xE8E0F6, 0.5f, 0.3f), voidMat = modelMat(0x04030A), eye = modelMat(0xFFD88A, 5.5f);
    const auto sky = [&](const Vec3& p) {
        const int h = cellHash(p, 91) % 140;
        return h == 0 ? star : h == 1 ? starBlue : valueNoise(p.x * 0.18f + 9, p.y * 0.18f + 9, p.z * 0.18f + 9, 93) > 0.54f ? nightBlue : night;
    };
    ModelBuilder b("boss_yonaka");
    b.model().floats = true;
    b.part(Role::CLOAK, {0, 30, 0}).fill({-18, 0, -14}, {18, 34, 14}, [&](Vec3 p) { // 夜空の外套。胸もとが割れている
        const float t = clamp01(p.y / 32.0f), a = std::atan2(p.x, p.z * 1.25f);
        const float d = std::sqrt(p.x * p.x + sq(p.z * 1.25f));
        const float r = lerp(16.4f, 6.6f, std::pow(t, 0.75f)) + 1.1f * std::sin(a * 7.0f + p.y * 0.12f) * (1.0f - t * 0.6f);
        const float bottom = 1.4f + 4.6f * std::fabs(std::sin(a * 3.5f)) + 1.0f * std::sin(a * 11.0f);
        if (d > r || p.y < bottom || p.y > 32.4f) { return 0; }
        const float open = 0.62f * std::sin(clamp01((p.y - 9.0f) / 20.0f) * PI_F);
        if (std::fabs(a) < open)
        {
            return d < r * 0.42f ? static_cast<int>(voidMat) : 0; // 中は空洞で、灯籠が浮かぶ
        }
        if (std::fabs(a) < open + 0.09f || p.y < bottom + 1.0f) { return static_cast<int>(hem); }
        return d > r - 2.6f ? static_cast<int>(sky(p)) : static_cast<int>(voidMat);
    });
    b.part(Role::BODY, {0, 19, 5}).fill({-5, 10, 1}, {5, 28, 11}, [&](Vec3 p) { // ひびの入った古い灯籠
        const Vec3 q = p - Vec3(0, 19.0f, 6.0f);
        const float ax = std::fabs(q.x), az = std::fabs(q.z), e = std::max(ax, az), ay = std::fabs(q.y);
        if (ay > 5.2f) { return ay < 7.0f && e < 4.4f - (ay - 5.2f) * 1.5f ? static_cast<int>(frame) : 0; }
        if (e > 3.7f) { return 0; }
        if (ax > 2.8f && az > 2.8f) { return static_cast<int>(frame); }
        if (e > 3.0f)
        {
            const float crack = std::fabs(q.y - 1.6f * std::sin(q.x * 1.5f + q.z) - q.x * 0.4f);
            return crack < 0.45f ? static_cast<int>(ember) : (cellHash(p, 14) % 3 == 0 ? static_cast<int>(glass) : 0);
        }
        return length(Vec3(q.x, (q.y + 1.0f) * 0.7f, q.z)) < 1.9f ? static_cast<int>(length(q) < 1.5f ? hot : ember) : 0;
    });
    b.part(Role::HEAD, {0, 32, 0}).fill({-9, 30, -8}, {9, 46, 9}, [&](Vec3 p) { // 頭巾の奥に光る目
        const float e = ellipse(p, {0, 36.6f, 0}, {6.8f, 7.4f, 6.4f});
        const float peak = p.y > 40.0f ? sq(p.x / (4.6f - (p.y - 40.0f) * 0.9f)) + sq((p.z + (p.y - 40.0f) * 0.5f) / 4.0f) : 9.0f;
        if (e > 1.0f && (peak > 1.0f || p.y > 44.8f)) { return 0; }
        const float face = sq(p.x / 4.7f) + sq((p.y - 35.6f) / 5.2f);
        if (p.z > 1.6f && face < 1.0f)
        {
            if (e > 0.60f) { return 0; }
            const float ax = std::fabs(p.x);
            const bool slit = std::fabs(p.y - 36.4f - (ax - 2.0f) * 0.30f) < 0.6f && ax > 0.9f && ax < 3.4f;
            return static_cast<int>(slit ? eye : voidMat);
        }
        if (p.z > 1.0f && face < 1.32f) { return static_cast<int>(hem); }
        return static_cast<int>(sky(p));
    });
    b.fill({-13, 38, -3}, {13, 56, 0}, [&](Vec3 p) { // 三日月の角
        const float x = p.x, y = p.y - 47.0f;
        return std::fabs(p.z + 1.4f) < 1.1f && sq(x) + sq(y) < sq(8.6f) && sq(x) + sq(y - 4.0f) > sq(7.9f) ? static_cast<int>(moon) : 0;
    });
    for (const float s : {-1.0f, 1.0f})
    {
        b.part(s < 0 ? Role::ARM_L : Role::ARM_R, {15.0f * s, 24, 6}); // 宙に浮く白い手
        b.fill({17.0f * s - 4, 19, 6}, {17.0f * s + 4, 28, 13}, [&](Vec3 p) { return ellipse(p, {17.0f * s, 23.6f, 9.0f}, {2.6f, 3.0f, 1.7f}) <= 1.0f ? static_cast<int>(hand) : 0; });
        for (int k = 0; k < 4; ++k)
        {
            const float x = 17.0f * s + (k - 1.5f) * 1.7f;
            tube(b, {{x, 25.6f, 9.0f}, {x + (k - 1.5f) * 0.5f, 29.4f, 10.0f}, {x + (k - 1.5f) * 0.6f, 32.2f, 12.0f}}, 0.8f, 0.4f, hand);
        }
        b.limb({17.0f * s - 2.0f * s, 23.0f, 9.4f}, {17.0f * s - 5.0f * s, 25.4f, 11.0f}, 0.9f, 0.45f, hand);
        b.ellipsoid({17.0f * s, 20.4f, 8.4f}, {2.2f, 1.2f, 1.8f}, hem);
    }
    for (int k = 0; k < 4; ++k)
    {
        b.part(Role::ORBIT, {0, 40, 0}, k * PI_F * 0.5f).fill({17, 36, -3}, {23, 44, 3}, [&](Vec3 p) { // 巡る星
            const float z = p.z, y = p.y - 40.0f - (k % 2) * 1.4f, d = std::sqrt(z * z + y * y);
            const float seg = std::fabs(std::remainder(std::atan2(z, y), PI_F * 0.5f)) / (PI_F * 0.25f);
            return std::fabs(p.x - 20.0f) < 0.6f && d < lerp(2.8f, 0.8f, seg) ? static_cast<int>(k % 2 == 0 ? star : starBlue) : 0;
        });
    }
    return b.build();
}
} // namespace

namespace creature
{
std::vector<ModelPtr> makeBosses()
{
    const PalettePage page(3);
    return {makeAntler(), makeAngler(), makeGolem(), makeFurnace(), makeIceMoth(), makeClock(), makeYonaka()};
}
} // namespace creature
