#include "Render3D/CreatureTools.h"

namespace
{
using namespace creature;

/// @brief しずく形の炎を描く
void flameShape(ModelBuilder& _b, const Vec3& _base, float _radius, float _height, Mat _outer, Mat _inner)
{
    _b.fill(_base - Vec3(_radius + 1, 0, _radius + 1), _base + Vec3(_radius + 1, _height, _radius + 1), [=](Vec3 p) {
        const float t = (p.y - _base.y) / _height;
        const float sway = std::sin(t * 5.0f) * _radius * 0.18f * t;
        const float d = std::sqrt(sq(p.x - _base.x - sway) + sq(p.z - _base.z));
        const float r = _radius * std::sin(clamp01(t * 0.72f + 0.24f) * PI_F);
        return t >= 0.0f && t <= 1.0f && d < r ? static_cast<int>(d < r * 0.52f && t < 0.62f ? _inner : _outer) : 0;
    });
}

/// @brief 煤だま。ひび割れた炭のかたまりで、割れ目に残り火がある
ModelPtr makeSoot()
{
    const Mat coal = modelMat(0x2A272C, 0.0f, 0.05f), ash = modelMat(0x4A464C), ember = modelMat(0xFF6A1E, 4.0f), eye = modelMat(0xFFE6A8, 5.0f), smoke = modelMat(0x6A6670);
    ModelBuilder b("soot");
    b.part(Role::BODY, {0, 0, 0}).fill({-7, 0, -7}, {7, 14, 7}, [&](Vec3 p) {
        const float n = valueNoise(p.x * 0.55f + 9, p.y * 0.55f + 9, p.z * 0.55f + 9, 31);
        const float crack = std::fabs(valueNoise(p.x * 0.42f + 40, p.y * 0.42f + 40, p.z * 0.42f + 40, 5) - 0.5f);
        const float e = ellipse(p, {0, 6.0f, 0}, {5.2f, 5.6f, 5.0f});
        if (e > 0.62f + n * 0.7f)
        {
            return 0;
        }
        return static_cast<int>(crack < 0.030f ? ember : n > 0.62f ? ash : coal);
    });
    b.paint({-5, 5, 1}, {5, 10, 9}, [&](Vec3 p, Mat m) { // 左右で大きさの違う目
        const bool left = sq((p.x + 2.0f) / 1.5f) + sq((p.y - 7.2f) / 1.3f) < 1.0f, right = sq((p.x - 2.0f) / 1.0f) + sq((p.y - 6.8f) / 0.8f) < 1.0f;
        return m != 0 && (left || right) ? static_cast<int>(eye) : 0;
    });
    for (const float s : {-1.0f, 1.0f})
    {
        b.part(s < 0 ? Role::LEG_L : Role::LEG_R, {2.4f * s, 1.6f, 0.4f}).ellipsoid({2.6f * s, 0.9f, 1.4f}, {1.5f, 1.0f, 2.0f}, coal);
        b.part(Role::ORBIT, {0, 7, 0}, s * 1.6f).ellipsoid({7.6f * s, 7.0f + s, 0}, {1.3f, 1.2f, 1.3f}, coal).box({7.6f * s - 0.4f, 6.8f + s, 0.9f}, {7.6f * s + 0.4f, 7.6f + s, 1.4f}, ember);
    }
    b.part(Role::TENTACLE, {0, 11, 0}).ellipsoid({0, 12.4f, -0.6f}, {1.9f, 1.5f, 1.8f}, smoke).ellipsoid({0.8f, 15.0f, -1.0f}, {1.4f, 1.2f, 1.3f}, smoke).ellipsoid({0, 17.2f, -1.4f}, {0.9f, 0.9f, 0.9f}, smoke);
    return b.build();
}

/// @brief 笠きのこ。唐傘のような骨のある笠
ModelPtr makeKasa()
{
    const Mat cap = modelMat(0x8E3A62), capDark = modelMat(0x5E2446), rib = modelMat(0xD8A878), spot = modelMat(0x9CF0D8, 2.6f), gill = modelMat(0xF0D8E0), stem = modelMat(0xE8DCC8), ink = modelMat(0x1A1620), cheek = modelMat(0xE88AA0);
    ModelBuilder b("kasa");
    for (const float s : {-1.0f, 1.0f})
    {
        b.part(s < 0 ? Role::LEG_L : Role::LEG_R, {1.7f * s, 1.6f, 0}).ellipsoid({1.8f * s, 1.0f, 0.8f}, {1.4f, 1.1f, 2.0f}, capDark);
    }
    b.part(Role::BODY, {0, 1, 0}).fill({-5, 1, -5}, {5, 12, 5}, [&](Vec3 p) {
        const float t = clamp01((p.y - 1.0f) / 10.0f), r = lerp(4.0f, 2.4f, t);
        return std::sqrt(p.x * p.x + p.z * p.z) < r ? static_cast<int>(stem) : 0;
    });
    b.paint({-4, 4, 1}, {4, 8, 6}, [&](Vec3 p, Mat m) { // 眠たげな目
        const float ax = std::fabs(p.x);
        if (m == 0) { return 0; }
        if (ax > 0.7f && ax < 2.3f && std::fabs(p.y - 6.3f + std::fabs(ax - 1.5f) * 0.6f) < 0.45f) { return static_cast<int>(ink); }
        return ax > 1.9f && ax < 3.2f && std::fabs(p.y - 5.0f) < 0.5f ? static_cast<int>(cheek) : 0;
    });
    b.part(Role::HEAD, {0, 9, 0}).fill({-11, 7, -11}, {11, 19, 11}, [&](Vec3 p) {
        const float d = std::sqrt(p.x * p.x + p.z * p.z), a = std::atan2(p.x, p.z);
        const float scallop = 0.7f * std::fabs(std::cos(a * 4.0f)); // 骨と骨のあいだがたわむ
        const float top = 17.4f - d * 0.36f - sq(d / 9.6f) * 4.6f;
        if (d > 9.6f + scallop || p.y > top || p.y < top - 1.5f)
        {
            return d < 1.0f && p.y >= top && p.y < 19.0f ? static_cast<int>(rib) : 0;
        }
        if (p.y < top - 0.9f)
        {
            return static_cast<int>(gill);
        }
        if (std::fabs(std::remainder(a, PI_F / 4.0f)) * d < 0.40f || d > 9.0f + scallop)
        {
            return static_cast<int>(rib);
        }
        const float ring = std::remainder(a - PI_F / 8.0f, PI_F / 4.0f) * d;
        return static_cast<int>(sq(ring) + sq((d - 5.6f) * 1.0f) < 1.5f ? spot : static_cast<int>(d) % 4 == 3 ? capDark : cap);
    });
    return b.build();
}

/// @brief 面わらし。祭りの面をかぶった、蓑の小さな影
ModelPtr makeMaskling()
{
    const Mat straw = modelMat(0xC8A25A), strawDark = modelMat(0x94743A), mask = modelMat(0xF6EEDC, 0.0f, 0.5f), red = modelMat(0xD83A30, 0.0f, 0.5f), blue = modelMat(0x3A6AB0), ink = modelMat(0x1A1620), dark = modelMat(0x2A2436);
    const Mat gold = modelMat(0xF2C24A, 0.4f, 0.8f), glow = modelMat(0xFF5A4A, 4.0f);
    ModelBuilder b("maskling");
    for (const float s : {-1.0f, 1.0f})
    {
        b.part(s < 0 ? Role::LEG_L : Role::LEG_R, {1.7f * s, 3, 0}).box({1.7f * s - 0.8f, 0, -0.8f}, {1.7f * s + 0.8f, 3.4f, 1.0f}, dark).box({1.7f * s - 1.1f, 0, -1.0f}, {1.7f * s + 1.1f, 0.6f, 2.2f}, red);
    }
    b.part(Role::CLOAK, {0, 9, 0}).fill({-7, 2, -7}, {7, 11, 7}, [&](Vec3 p) { // 蓑
        const float a = std::atan2(p.x, p.z), t = clamp01((p.y - 2.0f) / 8.4f), d = std::sqrt(p.x * p.x + p.z * p.z);
        const float r = lerp(6.0f, 2.6f, t) + (static_cast<int>(p.y * 0.7f) % 2 == 0 ? 0.6f : 0.0f);
        const float hem = 2.4f + 1.6f * static_cast<float>(cellHash({a * 6.0f, 0, 0}, 3) % 100) / 100.0f;
        return d < r && p.y > hem ? static_cast<int>(cellHash({a * 7.0f, p.y * 0.5f, 0}, 9) % 3 == 0 ? strawDark : straw) : 0;
    });
    b.part(Role::HEAD, {0, 9.6f, 0}).ellipsoid({0, 13.0f, -0.6f}, {4.2f, 4.0f, 3.8f}, dark);
    b.fill({-6, 8, 1}, {6, 19, 6}, [&](Vec3 p) { // 面。片目だけ赤く光る
        const float ax = std::fabs(p.x), y = p.y - 13.0f;
        const float shape = sq(p.x / 5.0f) + sq(y / 5.0f);
        const float front = 5.0f - shape * 2.0f;
        if (shape > 1.0f || p.z > front || p.z < front - 1.3f)
        {
            return 0;
        }
        const float smile = -1.9f + sq(p.x) * 0.16f; // 口は大きく笑っている
        if (ax < 3.2f && std::fabs(y - smile) < 0.55f) { return static_cast<int>(ink); }
        const float eyeY = 1.0f - (ax - 1.9f) * 0.30f;
        if (ax > 0.8f && ax < 3.2f && std::fabs(y - eyeY) < 0.65f) { return static_cast<int>(p.x > 0 ? glow : ink); }
        if (sq(ax - 3.3f) + sq(y + 0.9f) < 0.9f) { return static_cast<int>(red); }
        if (y > 2.6f && y < 3.6f && ax > 0.6f && ax < 3.0f) { return static_cast<int>(blue); }
        return static_cast<int>(ax < 0.7f && y > 3.0f ? gold : mask);
    });
    for (const float s : {-1.0f, 1.0f})
    {
        b.limb({4.2f * s, 14.6f, 2.0f}, {5.4f * s, 12.0f, -1.6f}, 0.5f, 0.5f, red).limb({4.6f * s, 12.6f, -1.6f}, {5.8f * s, 8.6f, -3.0f}, 0.5f, 0.4f, red); // ひも
    }
    b.part(Role::ARM_R, {3.6f, 8, 1}).limb({3.6f, 8, 1}, {6.6f, 8.6f, 3.0f}, 0.9f, 0.7f, dark).limb({6.6f, 5.6f, 3.4f}, {6.6f, 14.4f, 3.4f}, 0.4f, 0.4f, strawDark);
    b.fill({3, 11, 3.6f}, {10.4f, 18.4f, 5.0f}, [&](Vec3 p) { // 風車
        const float x = p.x - 6.6f, y = p.y - 14.6f, d = std::sqrt(x * x + y * y);
        if (d < 0.8f) { return static_cast<int>(gold); }
        const float a = std::atan2(y, x), seg = std::remainder(a + d * 0.10f, PI_F * 0.5f);
        return d < 3.7f && seg > -0.05f && seg < 0.75f - d * 0.08f && p.z < 4.6f ? static_cast<int>(static_cast<int>(std::floor((a + PI_F) / (PI_F * 0.5f))) % 2 == 0 ? red : blue) : 0;
    });
    return b.build();
}

/// @brief 鎌虫。月の形の大鎌を持つ
ModelPtr makeSickle()
{
    const Mat green = modelMat(0x5E9A6A), dark = modelMat(0x33604A), pale = modelMat(0xB8D8A0), blade = modelMat(0xE8F0FF, 0.6f, 0.95f), edge = modelMat(0xFFF6C8, 2.4f), eye = modelMat(0xFFB83A, 3.6f), wing = modelMat(0x9AD8C8, 0.2f, 0.5f), ink = modelMat(0x1A1620);
    ModelBuilder b("sickle");
    int i = 0;
    for (const float s : {-1.0f, 1.0f})
    {
        for (const float z : {-3.4f, 0.4f})
        {
            b.part(s < 0 ? Role::LEG_L : Role::LEG_R, {1.4f * s, 5.4f, z}, i++ * 2.1f);
            tube(b, {{1.2f * s, 5.4f, z}, {4.6f * s, 7.6f, z - 0.6f}, {6.4f * s, 0.4f, z - 1.4f}}, 0.6f, 0.4f, dark);
        }
    }
    b.part(Role::BODY, {0, 5, 0}).fill({-4, 3, -12}, {4, 13, 3}, [&](Vec3 p) {
        const float e = ellipse(p, {0, 6.0f + (p.z + 4) * -0.12f, -5.0f}, {2.6f, 2.2f, 6.0f});
        return e <= 1.0f ? static_cast<int>(static_cast<int>(p.z + 20.0f) % 3 == 0 ? dark : p.y < 5.6f ? pale : green) : 0;
    });
    tube(b, {{0, 6.0f, -0.8f}, {0, 9.6f, 1.4f}, {0, 13.0f, 2.2f}}, 1.7f, 1.2f, green);
    for (const float s : {-1.0f, 1.0f})
    {
        b.fill({s < 0 ? -4.0f : 0.2f, 6, -13}, {s < 0 ? -0.2f : 4.0f, 12, -1}, [&](Vec3 p) { // 羽
            const float t = (-1.6f - p.z) / 11.0f;
            return t > 0 && t < 1 && std::fabs(p.y - 8.8f - t * 0.8f) < 0.4f && std::fabs(std::fabs(p.x) - 1.4f - t * 0.8f) < 1.1f * std::sin(clamp01(t + 0.15f) * PI_F) + 0.3f ? static_cast<int>(wing) : 0;
        });
        b.part(s < 0 ? Role::ARM_L : Role::ARM_R, {1.4f * s, 11.4f, 2.0f});
        b.limb({1.4f * s, 11.4f, 2.0f}, {5.4f * s, 9.6f, 4.6f}, 0.8f, 0.7f, dark).limb({5.4f * s, 9.6f, 4.6f}, {6.2f * s, 13.8f, 7.0f}, 0.8f, 0.7f, green);
        b.fill({6.2f * s - 1.0f, 3, 4}, {6.2f * s + 1.0f, 20, 16}, [&](Vec3 p) { // 三日月の刃
            const float y = p.y - 11.6f, z = p.z - 7.0f;
            const bool outer = y * y + z * z < sq(6.6f), inner = sq(y + 1.4f) + sq(z + 2.8f) < sq(6.3f);
            return outer && !inner && z > -1.0f && std::fabs(p.x - 6.2f * s) < 0.55f ? static_cast<int>(sq(y) + sq(z) > sq(5.8f) ? edge : blade) : 0;
        });
    }
    b.part(Role::HEAD, {0, 13, 2}).fill({-5, 12, 0}, {5, 18, 7}, [&](Vec3 p) { // 三角の頭
        const float t = (p.y - 12.4f) / 4.4f;
        return t > 0 && t < 1 && std::fabs(p.x) < 0.8f + t * 3.4f && std::fabs(p.z - 3.2f) < 1.0f + t * 0.8f ? static_cast<int>(green) : 0;
    });
    for (const float s : {-1.0f, 1.0f})
    {
        b.ellipsoid({3.5f * s, 15.8f, 3.6f}, {1.6f, 1.7f, 1.6f}, eye).box({3.6f * s - 0.4f, 15.4f, 4.8f}, {3.6f * s + 0.4f, 16.4f, 5.4f}, ink);
        tube(b, {{1.0f * s, 16.8f, 3.6f}, {2.2f * s, 20.0f, 5.0f}, {4.2f * s, 21.6f, 7.6f}}, 0.35f, 0.3f, dark);
    }
    return b.build();
}

/// @brief 鬼火。こわれたランタンからあふれた青い火
ModelPtr makeWisp()
{
    const Mat blue = modelMat(0x3AA8FF, 3.6f), core = modelMat(0xD8F6FF, 6.0f), iron = modelMat(0x3E3A48, 0.0f, 0.6f), rust = modelMat(0x6E4A3A, 0.0f, 0.4f), glass = modelMat(0x7AB8D8, 0.4f, 0.9f), ink = modelMat(0x0E1A3A);
    ModelBuilder b("wisp");
    b.model().floats = true;
    b.part(Role::BODY, {0, 5, 0}).fill({-5, 0, -5}, {5, 9, 5}, [&](Vec3 p) { // 傾いて割れた灯籠
        const float x = p.x + (p.y - 4.0f) * 0.14f, ax = std::fabs(x), az = std::fabs(p.z), e = std::max(ax, az);
        if (p.y < 1.8f) { return e < 3.8f ? static_cast<int>(iron) : 0; }
        if (p.y < 2.6f) { return e < 3.2f ? static_cast<int>(rust) : 0; }
        const bool post = ax > 2.4f && az > 2.4f && e < 3.2f;
        const float broken = 7.6f - 1.6f * std::fabs(std::sin(x * 1.7f + p.z)) - (x > 0 ? 1.4f : 0.0f);
        if (post) { return p.y < (x > 0 && p.z > 0 ? 6.0f : 8.8f) ? static_cast<int>(iron) : 0; }
        return e > 2.6f && e < 3.0f && p.y < broken * 0.7f ? static_cast<int>(glass) : 0;
    });
    b.part(Role::FLAME, {0, 3, 0});
    flameShape(b, {0, 2.6f, 0}, 2.2f, 7.0f, core, core);
    b.part(Role::HEAD, {0, 8, 0});
    flameShape(b, {0, 6.4f, 0}, 5.4f, 14.0f, blue, core);
    b.paint({-5, 8, 1}, {5, 14, 8}, [&](Vec3 p, Mat m) { // 泣いているような目と口
        const float ax = std::fabs(p.x);
        if (m == 0) { return 0; }
        const bool eye = sq((ax - 1.9f) / 0.9f) + sq((p.y - 11.4f + (ax - 1.9f) * 0.5f) / 1.5f) < 1.0f, mouth = sq(p.x / 0.8f) + sq((p.y - 8.8f) / 0.9f) < 1.0f;
        return eye || mouth ? static_cast<int>(ink) : 0;
    });
    for (int k = 0; k < 3; ++k)
    {
        b.part(Role::ORBIT, {0, 9, 0}, k * 2.1f);
        flameShape(b, {8.0f, 8.0f + k, 0}, 1.4f, 4.0f, blue, core);
    }
    return b.build();
}

/// @brief うつろ鎧。中身がなく、部品が宙に浮いている
ModelPtr makeHusk()
{
    const Mat steel = modelMat(0x8A94AC, 0.0f, 0.85f), dark = modelMat(0x4E566E, 0.0f, 0.85f), trim = modelMat(0xC09A4A, 0.0f, 0.8f), empty = modelMat(0x120E1E), soul = modelMat(0xA45AFF, 4.2f), cloth = modelMat(0x5A2A48);
    ModelBuilder b("husk");
    for (const float s : {-1.0f, 1.0f})
    {
        b.part(s < 0 ? Role::LEG_L : Role::LEG_R, {2.2f * s, 5, 0}).box({2.2f * s - 1.5f, 0, -1.6f}, {2.2f * s + 1.5f, 1.8f, 2.8f}, dark).box({2.2f * s - 1.3f, 1.8f, -1.3f}, {2.2f * s + 1.3f, 5.0f, 1.3f}, steel);
        b.box({2.2f * s - 1.5f, 3.6f, -1.5f}, {2.2f * s + 1.5f, 4.4f, 1.7f}, trim);
    }
    b.part(Role::BODY, {0, 5, 0}).fill({-6, 5, -5}, {6, 15, 5}, [&](Vec3 p) {
        const float t = (p.y - 5.4f) / 8.8f;
        if (t < 0 || t > 1) { return 0; }
        const float w = lerp(3.4f, 4.8f, t), d = lerp(2.6f, 3.4f, t), e = sq(p.x / w) + sq(p.z / d);
        if (e > 1.0f) { return 0; }
        if (e < 0.55f && p.y > 6.0f) { return p.y > 12.8f ? 0 : static_cast<int>(empty); }
        if (p.z > 0 && std::fabs(p.x) < 0.5f) { return static_cast<int>(trim); }
        return static_cast<int>(p.y < 7.0f ? cloth : static_cast<int>(p.y * 0.8f) % 3 == 0 ? dark : steel);
    });
    b.part(Role::FLAME, {0, 12.6f, 0});
    flameShape(b, {0, 11.6f, 0}, 1.7f, 5.0f, soul, soul); // 首もとからもれる魂の火
    b.part(Role::HEAD, {0, 15, 0}).fill({-5, 15, -5}, {5, 24, 6}, [&](Vec3 p) {
        const float e = ellipse(p, {0, 18.6f, 0.2f}, {3.7f, 3.9f, 3.9f});
        if (std::fabs(p.x) < 0.6f && p.y > 20.0f && p.y < 23.4f && p.z < 2.4f && p.z > -4.0f) { return static_cast<int>(cloth); } // 飾り房
        if (e > 1.0f || p.y < 15.6f) { return 0; }
        if (e < 0.55f) { return static_cast<int>(empty); }
        const bool slit = p.z > 1.0f && std::fabs(p.y - 18.6f) < 0.75f && std::fabs(p.x) < 3.0f, breath = p.z > 1.0f && p.y < 17.4f && std::fabs(std::sin(p.x * 2.4f)) < 0.35f;
        return static_cast<int>(slit ? soul : breath ? empty : std::fabs(p.x) < 0.5f && p.z > 0 ? trim : steel);
    });
    for (const float s : {-1.0f, 1.0f})
    {
        b.part(s < 0 ? Role::ARM_L : Role::ARM_R, {6.0f * s, 12.4f, 0});
        b.fill({6.2f * s - 3.0f, 10, -3}, {6.2f * s + 3.0f, 15.4f, 3}, [&](Vec3 p) { return p.y > 10.8f && ellipse(p, {6.2f * s, 11.4f, 0}, {2.7f, 3.2f, 2.8f}) <= 1.0f ? static_cast<int>(p.y < 11.6f ? trim : steel) : 0; });
        b.box({6.8f * s - 1.2f, 5.6f, -0.8f}, {6.8f * s + 1.2f, 8.8f, 1.8f}, dark); // 腕とのあいだは空いている
        if (s > 0)
        {
            b.limb({6.8f, 6.6f, 1.0f}, {6.8f, 7.6f, 8.6f}, 0.5f, 0.5f, trim).ellipsoid({6.8f, 7.8f, 10.0f}, {2.3f, 2.3f, 2.3f}, dark);
            for (int k = 0; k < 6; ++k)
            {
                const float a = k * PI_F / 3.0f;
                b.limb({6.8f, 7.8f, 10.0f}, {6.8f + std::cos(a) * 3.4f, 7.8f + std::sin(a) * 3.4f, 10.0f}, 0.7f, 0.3f, steel);
            }
        }
    }
    return b.build();
}

/// @brief のぞき眼。宙に浮いた窓から、大きな目がのぞいている
ModelPtr makeGazer()
{
    const Mat wood = modelMat(0x5A4034), woodLight = modelMat(0x7E5C48), dark = modelMat(0x0E0A1A), white = modelMat(0xEFE8F6, 0.5f, 0.6f), iris = modelMat(0x3AE0C0, 3.6f, 0.8f), ink = modelMat(0x06040E), vein = modelMat(0xE05A7A), hand = modelMat(0x2E2648), nail = modelMat(0xB8A8E0);
    ModelBuilder b("gazer");
    b.model().floats = true;
    b.part(Role::BODY, {0, 9, 0}).fill({-9, 0, -3}, {9, 20, 3}, [&](Vec3 p) { // 上の丸い窓枠
        const float ax = std::fabs(p.x), y = p.y - 2.0f;
        const auto inside = [&](float _m) { return ax < 7.6f - _m && y > _m && (y < 9.0f || sq(p.x) + sq(y - 9.0f) < sq(7.6f - _m)); };
        if (!inside(0.0f)) { return 0; }
        if (!inside(1.5f)) { return std::fabs(p.z) < 1.6f ? static_cast<int>(cellHash({p.x * 0.5f, p.y * 0.25f, 0}, 4) % 3 == 0 ? woodLight : wood) : 0; }
        return p.z < -0.2f && p.z > -1.2f ? static_cast<int>(dark) : 0;
    });
    b.part(Role::HEAD, {0, 10, 0}).fill({-7, 4, -3}, {7, 17, 5}, [&](Vec3 p) {
        const Vec3 c(0, 10.2f, -0.6f);
        const float d = length(p - c);
        if (d > 4.9f || p.z < -0.8f) { return 0; }
        const float lid = 2.9f - sq(p.x) * 0.06f; // 少し細めたまぶた
        if (p.y - c.y > lid || p.y - c.y < -lid - 0.8f) { return static_cast<int>(hand); }
        const float r = std::sqrt(sq(p.x) + sq(p.y - c.y));
        if (std::fabs(p.x) < 0.55f && r < 2.0f) { return static_cast<int>(ink); }
        if (r < 2.6f) { return static_cast<int>(iris); }
        return static_cast<int>(r > 3.4f && std::fabs(std::sin(std::atan2(p.y - c.y, p.x) * 5.0f)) > 0.93f ? vein : white);
    });
    for (const float s : {-1.0f, 1.0f})
    {
        b.part(s < 0 ? Role::ARM_L : Role::ARM_R, {5.6f * s, 4, 1}); // 窓枠にかけた指
        for (int k = 0; k < 4; ++k)
        {
            const float y = 5.0f + k * 1.7f;
            b.limb({5.4f * s, y, 0.6f}, {7.8f * s, y + 0.3f, 2.2f}, 0.75f, 0.7f, hand).limb({7.8f * s, y + 0.3f, 2.2f}, {9.0f * s, y - 0.2f, 0.6f}, 0.65f, 0.4f, nail);
        }
    }
    for (int k = 0; k < 3; ++k)
    {
        b.part(Role::TENTACLE, {(k - 1) * 3.6f, 2.4f, 0}, k * 1.4f); // 下からたれる闇
        tube(b, {{(k - 1) * 3.6f, 2.2f, 0}, {(k - 1) * 4.0f, -0.2f, 0.3f}, {(k - 1) * 3.6f, -2.0f, 0}}, 1.1f, 0.4f, hand);
    }
    return b.build();
}

/// @brief 熔岩さそり
ModelPtr makeScorpion()
{
    const Mat rock = modelMat(0x3A2E36, 0.0f, 0.3f), rockLight = modelMat(0x5E4A50, 0.0f, 0.3f), lava = modelMat(0xFF5A14, 4.6f), hot = modelMat(0xFFC83A, 6.0f), eye = modelMat(0xFFF0B8, 5.0f);
    const auto shell = [&](const Vec3& p) {
        const float c = std::fabs(valueNoise(p.x * 0.5f + 30, p.y * 0.5f + 30, p.z * 0.5f + 30, 13) - 0.5f);
        return c < 0.035f ? lava : cellHash(p, 6) % 5 == 0 ? rockLight : rock;
    };
    ModelBuilder b("scorpion");
    int i = 0;
    for (const float s : {-1.0f, 1.0f})
    {
        for (const float z : {-3.4f, -0.4f, 2.4f})
        {
            b.part(s < 0 ? Role::LEG_L : Role::LEG_R, {3.0f * s, 3.4f, z}, i++ * 1.7f);
            tube(b, {{2.8f * s, 3.4f, z}, {6.0f * s, 5.4f, z}, {8.0f * s, 0.4f, z - 0.4f}}, 0.9f, 0.45f, rock);
        }
        b.part(s < 0 ? Role::ARM_L : Role::ARM_R, {3.0f * s, 4, 4.4f});
        b.limb({2.8f * s, 4, 4.4f}, {6.8f * s, 5, 7.0f}, 1.2f, 1.2f, rock);
        b.fill({3.6f * s - 4, 1.6f, 6}, {6.4f * s + 4, 9, 15}, [&](Vec3 p) {
            const float e = ellipse(p, {6.6f * s, 5.0f, 9.8f}, {2.7f, 2.4f, 4.0f});
            const bool gap = p.z > 10.0f && std::fabs(p.x - 6.4f * s) < (p.z - 10.0f) * 0.36f;
            return e <= 1.0f && !gap ? static_cast<int>(e < 0.6f ? hot : shell(p)) : 0;
        });
    }
    b.part(Role::BODY, {0, 3, 0}).fill({-6, 1.6f, -8}, {6, 9, 7}, [&](Vec3 p) {
        const float e = ellipse(p, {0, 4.2f, -0.4f}, {4.4f, 3.2f, 6.4f});
        const bool seam = std::fabs(std::remainder(p.z + 0.4f, 2.6f)) < 0.35f;
        return e <= 1.0f && !(seam && e > 0.86f) ? static_cast<int>(seam ? lava : shell(p)) : 0;
    });
    b.part(Role::HEAD, {0, 4, 5}).ellipsoid({0, 4.8f, 5.6f}, {2.9f, 2.2f, 2.4f}, rockLight);
    eyes(b, 1.2f, 5.4f, 6.0f, 0.6f, 0.7f, eye);
    b.part(Role::TAIL, {0, 5, -6});
    const Vec3 joints[6] = {{0, 5.0f, -6.4f}, {0, 7.6f, -9.4f}, {0, 11.4f, -10.4f}, {0, 15.0f, -8.8f}, {0, 17.0f, -5.4f}, {0, 16.4f, -1.8f}};
    for (int k = 0; k < 5; ++k)
    {
        const Vec3 c = joints[k];
        const float r = 2.1f - k * 0.18f;
        b.fill(c - Vec3(r, r, r), c + Vec3(r, r, r), [&](Vec3 p) { return length(p - c) <= r ? static_cast<int>(shell(p)) : 0; });
        b.limb(joints[k], joints[k + 1], 0.8f, 0.8f, lava);
    }
    b.ellipsoid(joints[5], {1.9f, 1.9f, 1.9f}, rock).limb({0, 15.8f, -0.8f}, {0, 13.0f, 1.8f}, 1.2f, 0.3f, hot);
    return b.build();
}

/// @brief 氷柱狼。背中に氷柱が並ぶ
ModelPtr makeRimeHound()
{
    const Mat fur = modelMat(0x9FB8DC, 0.0f, 0.2f), pale = modelMat(0xE8F2FF, 0.0f, 0.2f), dark = modelMat(0x4E6490), ice = modelMat(0x8FE8FF, 1.8f, 0.95f), iceTip = modelMat(0xE8FCFF, 2.8f, 0.95f), eye = modelMat(0x5AF0FF, 5.0f), ink = modelMat(0x141A2E);
    ModelBuilder b("rimehound");
    beastBody(b, {fur, pale, dark, eye}, 6.4f, 3.5f, 5.4f);
    b.fill({-5, 5, -1}, {5, 14, 8}, [&](Vec3 p) { // 胸の毛
        const float n = valueNoise(p.x + 9, p.y * 0.7f + 9, p.z + 9, 15);
        return ellipse(p, {0, 8.6f, 4.2f}, {4.2f, 4.0f, 3.4f}) <= 0.7f + n * 0.5f ? static_cast<int>(p.y < 8.0f ? pale : fur) : 0;
    });
    for (int k = 0; k < 5; ++k)
    {
        const float z = 3.4f - k * 2.1f, h = 4.6f - std::fabs(k - 1.6f) * 0.7f;
        b.limb({0, 10.4f, z}, {0, 10.6f + h, z - 2.2f}, 1.1f, 0.3f, ice).limb({0, 10.6f + h * 0.7f, z - 1.6f}, {0, 11.0f + h, z - 2.4f}, 0.5f, 0.25f, iceTip);
        for (const float s : {-1.0f, 1.0f})
        {
            b.limb({1.9f * s, 9.8f, z - 0.4f}, {3.4f * s, 9.8f + h * 0.62f, z - 2.0f}, 0.8f, 0.25f, ice);
        }
    }
    b.part(Role::HEAD, {0, 11, 5}).ellipsoid({0, 13.4f, 7.2f}, {3.6f, 3.2f, 3.4f}, fur).fill({-3, 10, 8}, {3, 15, 15}, [&](Vec3 p) { // 長い鼻先
        const float t = (p.z - 8.0f) / 6.0f;
        const float w = lerp(2.3f, 1.3f, clamp01(t));
        if (t < 0 || t > 1 || std::fabs(p.x) > w) { return 0; }
        if (p.y > 11.9f && p.y < 13.8f - t * 0.6f) { return static_cast<int>(t > 0.86f && p.y > 12.6f ? ink : p.y < 12.4f ? pale : fur); }
        if (p.y > 10.4f && p.y < 11.3f - (1.0f - t) * 0.2f && t < 0.85f) { return static_cast<int>(pale); }
        return p.y >= 11.2f && p.y <= 12.0f && t > 0.25f && std::fabs(std::sin(p.z * 2.6f)) > 0.75f && std::fabs(p.x) > w - 0.6f ? static_cast<int>(iceTip) : 0; // 牙
    });
    b.paint({-4, 13, 8}, {4, 15.4f, 11}, [&](Vec3 p, Mat m) { return m != 0 && std::fabs(std::fabs(p.x) - 2.2f) < 0.9f && std::fabs(p.y - 14.2f - (std::fabs(p.x) - 2.2f) * 0.5f) < 0.55f ? static_cast<int>(eye) : 0; });
    for (const float s : {-1.0f, 1.0f})
    {
        b.limb({2.2f * s, 15.6f, 6.4f}, {3.2f * s, 19.0f, 5.0f}, 1.4f, 0.4f, dark).limb({2.2f * s, 15.8f, 7.0f}, {3.0f * s, 18.0f, 5.8f}, 0.7f, 0.3f, pale);
    }
    b.part(Role::TAIL, {0, 9, -6}).fill({-4, 4, -17}, {4, 15, -5}, [&](Vec3 p) {
        const float t = (-5.4f - p.z) / 10.0f;
        if (t < 0 || t > 1) { return 0; }
        const float r = 0.9f + 2.3f * std::sin(clamp01(t * 1.05f) * PI_F) + valueNoise(p.x + 9, p.y + 9, p.z + 9, 3) * 0.6f;
        return std::sqrt(sq(p.x) + sq(p.y - 9.4f - t * 2.2f)) < r ? static_cast<int>(t > 0.72f ? ice : t > 0.5f ? pale : fur) : 0;
    });
    return b.build();
}
} // namespace

namespace creature
{
std::vector<ModelPtr> makeShadows()
{
    const PalettePage page(2);
    return {makeSoot(), makeKasa(), makeMaskling(), makeSickle(), makeWisp(), makeHusk(), makeGazer(), makeScorpion(), makeRimeHound()};
}
} // namespace creature
