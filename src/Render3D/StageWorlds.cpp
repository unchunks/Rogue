#include "Render3D/StageWorlds.h"

#include <algorithm>
#include <cmath>
#include <functional>

#include "Render3D/WorldMesher.h"
#include "Render3D/WorldProps.h"

namespace
{
VoxelMaterial mat(uint32_t _rgb, float _emissive = 0.0f, float _gloss = 0.05f, float _reflect = 0.0f, float _grain = 0.10f, int _kind = MAT_PLAIN)
{
    VoxelMaterial m;
    m.rgb = _rgb; m.emissive = _emissive; m.gloss = _gloss; m.reflect = _reflect; m.grain = _grain; m.kind = _kind;
    return m;
}

struct Trio
{
    Mat m[3];
    Mat pick(uint32_t _h) const { return m[_h % 3]; }
};

Trio trio(Palette& _p, uint32_t a, uint32_t b, uint32_t c, float _gloss = 0.05f)
{
    return {{_p.add(mat(a, 0, _gloss)), _p.add(mat(b, 0, _gloss)), _p.add(mat(c, 0, _gloss))}};
}

/// @brief 高さ関数で地形を作る。_surface は (x, z, 高さ, 表面からの深さ) → 素材
void terrain(VoxelWorld& _w, const std::function<int(int, int)>& _height, const std::function<Mat(int, int, int, int)>& _surface)
{
    VoxelGrid& g = _w.grid;
    parallelFor(g.d(), [&](int z) {
        for (int x = 0; x < g.w(); ++x)
        {
            const int h = std::min(_height(x, z), g.h() - 1);
            for (int y = 0; y < h; ++y)
            {
                g.data()[g.index(x, y, z)] = _surface(x, y, z, h - 1 - y);
            }
        }
    });
}

int groundAt(const VoxelGrid& _g, int _x, int _z, int _from = 90)
{
    for (int y = std::min(_from, _g.h() - 1); y > 0; --y)
    {
        if (_g.get(_x, y - 1, _z) != 0)
        {
            return y;
        }
    }
    return 0;
}

/// @brief 不揃いな石畳の区画番号と目地
bool cobbleSeam(int _x, int _z, float _size, uint32_t _seed, uint32_t& _id)
{
    const float px = _x / _size, pz = _z / _size;
    const int ix = static_cast<int>(std::floor(px)), iz = static_cast<int>(std::floor(pz));
    float d1 = 9.0f, d2 = 9.0f;
    for (int j = -1; j <= 1; ++j)
    {
        for (int i = -1; i <= 1; ++i)
        {
            const uint32_t h = hash3(ix + i, 0, iz + j, _seed);
            const float cx = ix + i + 0.5f + ((h & 255) / 255.0f - 0.5f) * 0.75f, cz = iz + j + 0.5f + (((h >> 8) & 255) / 255.0f - 0.5f) * 0.75f;
            const float d = std::sqrt((px - cx) * (px - cx) + (pz - cz) * (pz - cz));
            if (d < d1) { d2 = d1; d1 = d; _id = h >> 16; }
            else if (d < d2) { d2 = d; }
        }
    }
    return (d2 - d1) * _size < 1.0f;
}

/// @brief 逆三角形の浮島。木・遺跡・滝を載せられる
void floatingIsland(VoxelWorld& _w, int _cx, int _cy, int _cz, float _r, const Trio& _rock, const Trio& _grass, uint32_t _seed)
{
    VoxelGrid& g = _w.grid;
    const int R = static_cast<int>(_r) + 2, depth = static_cast<int>(_r * 1.5f);
    for (int y = -depth; y <= 1; ++y)
    {
        const float k = y >= 0 ? 1.0f : std::pow(1.0f + static_cast<float>(y) / depth, 0.62f);
        for (int z = -R; z <= R; ++z)
        {
            for (int x = -R; x <= R; ++x)
            {
                const float d = std::sqrt(static_cast<float>(x * x) + z * z * 1.25f);
                const float n = valueNoise((_cx + x) * 0.16f, y * 0.22f, (_cz + z) * 0.16f, _seed) * 0.55f + 0.62f;
                if (d < _r * k * n)
                {
                    const uint32_t h = hash3(x / 2, y / 2, z / 2, _seed);
                    g.set(_cx + x, _cy + y, _cz + z, y >= -1 ? _grass.pick(h) : _rock.m[((y / 3) % 3 + 3) % 3]);
                }
            }
        }
    }
}
} // namespace

namespace stage3d
{
// ======================================================================= タイトル
std::shared_ptr<VoxelWorld> buildTitle()
{
    auto world = std::make_shared<VoxelWorld>();
    VoxelWorld& w = *world;
    w.grid = VoxelGrid(320, 160, 256);
    VoxelGrid& g = w.grid;
    Palette& p = w.palette;
    const Trio grass = trio(p, 0x4E7638, 0x5E863E, 0x406432), earth = trio(p, 0x6E5442, 0x5C4638, 0x80624C), stone = trio(p, 0x6E7082, 0x5E6072, 0x808294, 0.15f);
    const Trio slab = trio(p, 0x847E72, 0x726C5E, 0x969082, 0.15f), rock = trio(p, 0x6A6478, 0x585266, 0x7C768A), cloud = trio(p, 0xF4DCD8, 0xE8C8CC, 0xFFEEE4);
    const Mat moss = p.add(mat(0x5E8A44)), bed = p.add(mat(0x4A5C54)), gold = p.add(mat(0xE0AC48, 0.15f, 0.9f, 0.2f));
    const Mat rune = p.add(mat(0x5CF0F0, 1.9f, 0.4f, 0, 0.05f, MAT_RUNE)), portal = p.add(mat(0x2AB4D8, 1.25f, 0.2f, 0, 0, MAT_PORTAL));
    const Mat gem = p.add(mat(0x3A8CFF, 2.4f, 0.9f, 0.3f, 0, MAT_CRYSTAL));

    const int gx = static_cast<int>(TitleStage::GATE_X), gz = static_cast<int>(TitleStage::GATE_Z), base = static_cast<int>(TitleStage::GROUND);
    const auto pathX = [](float z) { return 160.0f + 16.0f * std::sin((z - 118.0f) * 0.021f) * smoothstepf(120.0f, 190.0f, z); };
    const auto pond = [](float x, float z) {
        const float dx = (x - 82.0f) / 42.0f, dz = (z - 178.0f) / 26.0f;
        return dx * dx + dz * dz + (valueNoise(x * 0.07f, 0, z * 0.07f, 5) - 0.5f) * 0.7f;
    };
    const auto height = [&](int x, int z) {
        const float fx = static_cast<float>(x), fz = static_cast<float>(z);
        const float edge = 62.0f + (valueNoise(fx * 0.045f, 0, 3.0f, 9) - 0.5f) * 34.0f + (valueNoise(fx * 0.2f, 0, 9.0f, 10) - 0.5f) * 6.0f;
        if (fz < edge) { return 0; } // 崖の先は雲海
        const float d = std::fabs(fx - pathX(fz));
        float h = base + (fbm2(fx * 0.030f, fz * 0.030f, 3) - 0.35f) * 12.0f * smoothstepf(14.0f, 44.0f, d);
        h += smoothstepf(66.0f, 150.0f, std::fabs(fx - 160.0f)) * 17.0f;
        const float pd = pond(fx, fz);
        h = lerp(h, base - 7.0f + pd * 5.0f, 1.0f - smoothstepf(0.7f, 1.35f, pd));
        if (d < 13.0f) { h = static_cast<float>(base); }
        return static_cast<int>(std::floor(h));
    };
    terrain(w, height, [&](int x, int y, int z, int depth) -> Mat {
        const uint32_t h = hash3(x, y, z, 1);
        const float d = std::fabs(x - pathX(static_cast<float>(z)));
        if (depth == 0)
        {
            if (pond(static_cast<float>(x), static_cast<float>(z)) < 1.05f) { return bed; }
            if (d < 11.0f + valueNoise(x * 0.2f, 0, z * 0.2f, 6) * 3.0f)
            {
                uint32_t id = 0;
                const bool seam = cobbleSeam(x, z, 6.5f, 77, id);
                return seam ? (h % 3 == 0 ? moss : earth.m[1]) : slab.pick(id);
            }
            return grass.m[valueNoise(x * 0.06f, 0, z * 0.06f, 12) > 0.56f ? 1 : h % 5 == 0 ? 2 : 0];
        }
        if (depth < 4) { return earth.pick(h); }
        return rock.m[((y / 3 + static_cast<int>(valueNoise(x * 0.08f, 0, z * 0.08f, 14) * 4.0f)) % 3 + 3) % 3];
    });

    w.water.assign(static_cast<size_t>(g.w()) * g.d(), 0);
    w.waterLevel = base - 1.6f;
    w.waterTint = Vec3(0.14f, 0.46f, 0.52f);
    for (int z = 130; z < 225; ++z)
    {
        for (int x = 24; x < 146; ++x)
        {
            if (pond(static_cast<float>(x), static_cast<float>(z)) < 1.3f && groundAt(g, x, z) < base - 1) { w.water[static_cast<size_t>(z) * g.w() + x] = 1; }
        }
    }

    // 雲海
    parallelFor(80, [&](int z) {
        for (int x = 0; x < g.w(); ++x)
        {
            if (g.raw(x, 12, z) != 0) { continue; }
            const float n = fbm2(x * 0.022f, z * 0.030f, 31);
            const int top = static_cast<int>(3.0f + n * 26.0f), low = static_cast<int>(7.0f - n * 7.0f);
            for (int y = std::max(0, low); y < top; ++y) { g.set(x, y, z, cloud.m[y > top - 4 ? 2 : y > top - 9 ? 0 : 1]); }
        }
    });

    // ---- 時の門 ----
    const float R0 = TitleStage::PORTAL_R, R1 = R0 + 12.0f, cy = TitleStage::PORTAL_Y;
    for (int s = 0; s < 5; ++s) // 石段
    {
        g.box(gx - 46 + s * 3, base + s * 2, gz - 16 + s * 2, gx + 46 - s * 3, base + s * 2 + 1, gz + 30 - s * 4, slab.m[s % 3]);
        for (int x = gx - 46 + s * 3; x <= gx + 46 - s * 3; ++x)
        {
            if (hash3(x / 3, s, 1, 5) % 4 == 0) { g.set(x, base + s * 2 + 1, gz + 30 - s * 4, moss); }
            if (x % 9 == 0) { g.set(x, base + s * 2 + 1, gz + 30 - s * 4, 0); }
        }
    }
    const int floorY = base + 10;
    for (int y = floorY; y < static_cast<int>(cy + R1) + 4; ++y)
    {
        for (int x = gx - 44; x <= gx + 44; ++x)
        {
            const float dx = x + 0.5f - gx - 0.5f, dy = y + 0.5f - cy, r = std::sqrt(dx * dx + dy * dy), a = std::atan2(dy, dx);
            const bool ring = r >= R0 && r < R1;
            const float wedge = (a + PI_F) / (2.0f * PI_F) * 26.0f, frac = wedge - std::floor(wedge);
            const int block = static_cast<int>(wedge);
            const bool pillar = std::fabs(dx) > 26.0f && std::fabs(dx) < 40.0f && y < cy + 4;
            for (int z = gz - 7; z <= gz + 7; ++z)
            {
                const int face = std::min(z - (gz - 7), gz + 7 - z);
                if (ring)
                {
                    const bool seam = frac < 0.07f || r < R0 + 1.0f || r > R1 - 1.0f;
                    if (seam && face == 0) { continue; }
                    const uint32_t h = hash3(block, z / 5, static_cast<int>(r) / 6, 8);
                    const bool runeBand = std::fabs(r - (R0 + 5.0f)) < 1.6f && face <= 1 && frac > 0.24f && frac < 0.80f && (static_cast<int>(frac * 12.0f) + static_cast<int>(r) + block) % 3 != 0;
                    if (runeBand) { if (face == 1) g.set(x, y, z, rune); continue; }
                    g.set(x, y, z, (dy > 0 && hash3(x / 2, y / 2, z / 2, 9) % 5 == 0 && r > R1 - 4.0f) ? moss : stone.pick(h));
                }
                else if (pillar)
                {
                    const int row = (y - floorY) / 6;
                    const bool seam = (y - floorY) % 6 == 0 || (x + row * 4) % 8 == 0;
                    if (seam && face == 0) { continue; }
                    g.set(x, y, z, hash3(x / 3, y / 3, z / 3, 10) % 9 == 0 ? moss : stone.pick(hash3((x + row * 4) / 8, row, z / 6, 11)));
                }
                else if (r < R0 && z >= gz - 1 && z <= gz)
                {
                    g.set(x, y, z, portal);
                }
            }
        }
    }
    for (int side : {-1, 1}) // 柱頭と火鉢
    {
        const int px = gx + side * 33;
        g.box(px - 9, static_cast<int>(cy) + 4, gz - 9, px + 9, static_cast<int>(cy) + 6, gz + 9, slab.m[2]);
        g.box(px - 7, static_cast<int>(cy) + 7, gz - 7, px + 7, static_cast<int>(cy) + 9, gz + 7, stone.m[0]);
        props::crystals(w, Vec3(px + 0.5f, cy + 10.0f, gz + 0.5f), 18.0f, 0x4AD8F0, 2.4f, 5, 40 + side);
        w.lights.push_back({Vec3(px + 0.5f, cy + 20.0f, gz + 9.0f), Vec3(0.6f, 2.4f, 3.0f), 56.0f, 0.1f});
        props::brazier(w, gx + side * 40, base + 2, gz + 27, Vec3(6.0f, 2.9f, 1.0f));
        for (int i = 0; i < 9; ++i) { props::hangingVine(w, px - 9 + i * 2, static_cast<int>(cy) + 4, gz + 10, 8 + static_cast<int>(hash3(i, side, 2, 3) % 22), 0x4E8A44, i * 7 + side); }
    }
    // かなめ石の星と宝石
    const int ky = static_cast<int>(cy + R0 + 5);
    for (int y = -9; y <= 10; ++y)
    {
        for (int x = -10; x <= 10; ++x)
        {
            const float r = std::sqrt(static_cast<float>(x * x + y * y)), a = std::atan2(static_cast<float>(x), static_cast<float>(y));
            const float seg = std::fabs(std::remainder(a, 2.0f * PI_F / 5.0f)) / (PI_F / 5.0f);
            if (r < lerp(10.0f, 4.4f, seg)) { g.box(gx + x, ky + y, gz + 8, gx + x, ky + y, gz + (r < 6.0f ? 10 : 9), r < 2.9f ? gem : gold); }
        }
    }
    w.lights.push_back({Vec3(gx + 0.5f, cy, gz + 14.0f), Vec3(0.6f, 3.0f, 3.8f), 120.0f, 0.15f});
    w.lights.push_back({Vec3(gx + 0.5f, cy, gz - 16.0f), Vec3(1.0f, 4.0f, 5.0f), 90.0f, 0.15f});
    w.emitters.push_back({AmbientEmitter::STAR, Vec3(gx + 0.5f, cy - 6.0f, gz + 6.0f), Vec3(17, 14, 5), Vec3(0.35f, 0.95f, 1.0f), 22.0f});

    // ---- 大樹と森 ----
    props::LeafStyle old;
    old.dark = 0x3A6A3C; old.mid = 0x5C9444; old.light = 0xA4C654;
    props::tree(w, Vec3(44, static_cast<float>(groundAt(g, 44, 132)) - 1, 132), 78, 40, 101, old);
    props::LeafStyle autumn;
    autumn.dark = 0xA4552C; autumn.mid = 0xD88A3A; autumn.light = 0xF8C660;
    props::tree(w, Vec3(276, static_cast<float>(groundAt(g, 276, 130)) - 1, 130), 74, 38, 202, autumn);
    props::LeafStyle cherry;
    cherry.dark = 0xB05A7C; cherry.mid = 0xE48AAA; cherry.light = 0xFFC8DC;
    props::tree(w, Vec3(236, static_cast<float>(groundAt(g, 236, 96)) - 1, 96), 44, 21, 303, cherry);
    props::LeafStyle conifer;
    conifer.dark = 0x24503E; conifer.mid = 0x37694A; conifer.light = 0x6C9A5C;
    const int pines[][3] = {{16, 96, 52}, {92, 84, 40}, {304, 92, 56}, {8, 168, 46}, {312, 176, 44}, {72, 100, 34}, {254, 78, 30}};
    for (const auto& t : pines) { props::pine(w, Vec3(static_cast<float>(t[0]), static_cast<float>(groundAt(g, t[0], t[1], 70)) - 1, static_cast<float>(t[1])), static_cast<float>(t[2]), t[2] * 0.28f, 400U + t[0], conifer); }

    // ---- 浮島 ----
    struct Isle { int x, y, z; float r; };
    const Isle isles[] = {{66, 88, 30, 25}, {258, 104, 26, 23}, {116, 120, 16, 13}, {212, 128, 12, 11}, {20, 116, 18, 14}, {304, 74, 20, 17}};
    for (const Isle& i : isles)
    {
        floatingIsland(w, i.x, i.y, i.z, i.r, rock, grass, 900U + i.x);
        if (i.r > 20.0f)
        {
            props::tree(w, Vec3(i.x - i.r * 0.4f, i.y + 1.0f, static_cast<float>(i.z)), 22, 11, 50U + i.x, i.x > 160 ? cherry : old);
            for (int k = 0; k < 3; ++k) // 遺跡の柱
            {
                const int px = i.x + 3 + k * 6, h = 10 - k * 3;
                g.box(px, i.y + 1, i.z + 3, px + 2, i.y + h, i.z + 5, stone.m[k]);
                g.box(px - 1, i.y + h + 1, i.z + 2, px + 3, i.y + h + 1, i.z + 6, slab.m[2]);
            }
            const int fx = i.x - 3;
            int fz = i.z + static_cast<int>(i.r) + 2;
            while (fz > i.z && g.get(fx + 3, i.y, fz) == 0) { --fz; }
            props::waterfall(w, fx, i.y + 1, 22, fz + 1, 7, 0xBFE8F4, 0.35f);
        }
        else
        {
            props::pine(w, Vec3(static_cast<float>(i.x), i.y + 1.0f, static_cast<float>(i.z)), i.r * 1.5f, i.r * 0.42f, 60U + i.x, conifer);
        }
    }

    // ---- 小道の灯りと草花 ----
    for (int k = 0; k < 4; ++k)
    {
        const float z = 142.0f + (k / 2) * 66.0f;
        const int side = k % 2 ? 1 : -1, x = static_cast<int>(pathX(z)) + side * (k < 2 ? 24 : 40), zi = static_cast<int>(z);
        props::standingLantern(w, x, groundAt(g, x, zi, 60), zi, 15, Vec3(4.4f, 2.6f, 0.95f));
    }
    for (int z = 74; z < 252; z += 4)
    {
        for (int x = 4; x < 316; x += 4)
        {
            const uint32_t h = hash3(x, 1, z, 55);
            const int px = x + static_cast<int>(h % 4), pz = z + static_cast<int>((h >> 3) % 4), y = groundAt(g, px, pz, 64);
            const float d = std::fabs(px - pathX(static_cast<float>(pz)));
            if (y < base - 3 || y > 62 || d < 13.0f || pond(static_cast<float>(px), static_cast<float>(pz)) < 1.35f || (std::abs(px - gx) < 50 && std::abs(pz - gz) < 36)) { continue; }
            const Mat top = g.get(px, y - 1, pz);
            if (top != grass.m[0] && top != grass.m[1] && top != grass.m[2]) { continue; }
            if (h % 7 < 4) { props::grassTuft(w, px, y, pz, 0x74A24A, h); }
            if (h % 11 == 0)
            {
                const uint32_t petals[4] = {0xFFFFFF, 0xFFD24A, 0xFF9AC0, 0xB49AFF};
                props::flower(w, px, y, pz, petals[(h >> 9) % 4], h);
            }
            if (h % 61 == 0) { props::bush(w, Vec3(static_cast<float>(px), static_cast<float>(y), static_cast<float>(pz)), 4.0f + (h >> 7) % 4, h, h % 2 ? old : autumn); }
            if (h % 83 == 0) { props::rock(w, Vec3(static_cast<float>(px), static_cast<float>(y), static_cast<float>(pz)), 3.0f + (h >> 7) % 4, 0x8A8898, h); }
        }
    }
    for (int i = 0; i < 12; ++i) // 池の石と睡蓮
    {
        const uint32_t h = hash3(i, 7, 7, 66);
        const int x = 54 + static_cast<int>(h % 56), z = 162 + static_cast<int>((h >> 6) % 32);
        if (w.water[static_cast<size_t>(z) * g.w() + x] == 0) { continue; }
        if (i % 3 == 0) { props::rock(w, Vec3(static_cast<float>(x), base - 6.0f, static_cast<float>(z)), 5.0f, 0x7A7C8E, h); continue; }
        const Mat pad = p.add(mat(0x5AA050, 0, 0.3f, 0, 0.1f, MAT_LEAF));
        for (int dz = -3; dz <= 3; ++dz) { for (int dx = -3; dx <= 3; ++dx) { if (dx * dx + dz * dz < 11 && !(dx > 0 && std::abs(dz) < dx * 0.5f)) { g.setIfEmpty(x + dx, base - 1, z + dz, pad); } } }
        props::flower(w, x, base, z, 0xFFC4DC, h);
    }

    Atmosphere& a = w.atmosphere;
    a.sunDir = normalize(Vec3(-0.66f, 0.40f, 0.42f));
    a.sunColor = Vec3(3.1f, 1.55f, 0.75f); a.ambient = Vec3(0.075f, 0.085f, 0.185f);
    a.skyTop = Vec3(0.045f, 0.075f, 0.27f); a.skyBottom = Vec3(0.78f, 0.30f, 0.20f); a.skyKind = 2;
    a.fogColor = Vec3(0.14f, 0.075f, 0.095f); a.fogDensity = 0.0004f; a.fogHeight = 34.0f; a.distanceFog = 0.0007f; a.shafts = 0.5f;
    a.exposure = 0.92f; a.contrast = 1.14f; a.saturation = 1.06f; a.bloom = 0.8f;
    w.touch();
    return world;
}

// ======================================================================= 灯守の宿
Atmosphere homeDay()
{
    Atmosphere a;
    a.sunDir = normalize(Vec3(-0.52f, 0.60f, 0.52f));
    a.sunColor = Vec3(2.7f, 2.0f, 1.15f); a.ambient = Vec3(0.090f, 0.125f, 0.190f);
    a.skyTop = Vec3(0.12f, 0.34f, 0.82f); a.skyBottom = Vec3(0.40f, 0.62f, 0.86f); a.skyKind = 1;
    a.fogColor = Vec3(0.08f, 0.10f, 0.12f); a.fogDensity = 0.0004f; a.distanceFog = 0.0004f; a.shafts = 0.3f; a.exposure = 0.80f; a.contrast = 1.12f; a.bloom = 0.8f; a.lamp = 0.30f;
    return a;
}

Atmosphere homeVictory()
{
    Atmosphere a = homeDay();
    a.sunDir = normalize(Vec3(-0.70f, 0.36f, 0.30f));
    a.sunColor = Vec3(3.1f, 1.7f, 0.75f); a.skyTop = Vec3(0.24f, 0.36f, 0.72f); a.skyBottom = Vec3(1.0f, 0.60f, 0.34f); a.skyKind = 2;
    a.ambient = Vec3(0.17f, 0.15f, 0.20f); a.fogColor = Vec3(0.14f, 0.09f, 0.06f); a.shafts = 0.5f; a.exposure = 0.80f; a.bloom = 0.9f; a.lamp = 0.35f;
    return a;
}

Atmosphere homeDefeat()
{
    Atmosphere a;
    a.sunDir = normalize(Vec3(-0.40f, 0.74f, 0.36f));
    a.sunColor = Vec3(0.16f, 0.24f, 0.46f); a.ambient = Vec3(0.026f, 0.038f, 0.076f);
    a.skyTop = Vec3(0.012f, 0.020f, 0.050f); a.skyBottom = Vec3(0.030f, 0.042f, 0.080f); a.skyKind = 0;
    a.fogColor = Vec3(0.016f, 0.024f, 0.045f); a.fogDensity = 0.0030f; a.shafts = 0.8f; a.exposure = 1.0f; a.saturation = 0.88f; a.lamp = 0.62f;
    return a;
}

std::shared_ptr<VoxelWorld> buildHome()
{
    auto world = std::make_shared<VoxelWorld>();
    VoxelWorld& w = *world;
    w.grid = VoxelGrid(320, 144, 256);
    VoxelGrid& g = w.grid;
    Palette& p = w.palette;
    const int base = static_cast<int>(HomeStage::GROUND);
    const Trio grass = trio(p, 0x507A3A, 0x608C40, 0x426A32), earth = trio(p, 0x7C6048, 0x6A513E, 0x8E7054), sand = trio(p, 0xB49A70, 0xA48A62, 0xC4AA80);
    const Trio wood = trio(p, 0x8E6440, 0x7A5434, 0xA2764C, 0.1f), thatch = trio(p, 0xC49A4A, 0xAE863E, 0xD8AE5A), plaster = trio(p, 0xE4D4B4, 0xD6C4A2, 0xEEE0C4), stone = trio(p, 0x8C8E98, 0x7A7C88, 0x9EA0AA, 0.15f);
    const Mat dark = p.add(mat(0x4A3324)), bed = p.add(mat(0x6C6A58)), glass = p.add(mat(0xFFC860, 3.4f)), paper = p.add(mat(0xF4ECD4, 0.05f)), red = p.add(mat(0xC2453C)), blue = p.add(mat(0x3C6CB0)), gold = p.add(mat(0xE0AC48, 0.1f, 0.9f)), soil = p.add(mat(0x5A3E2C)), leaf = p.add(mat(0x6CB048, 0, 0.1f, 0, 0.1f, MAT_LEAF)), white = p.add(mat(0xF2F0EA)), pumpkin = p.add(mat(0xE07A2A, 0, 0.3f));

    const auto streamX = [](float z) { return 196.0f + 24.0f * std::sin(z * 0.021f + 0.6f) - z * 0.10f; };
    const auto height = [&](int x, int z) {
        const float fx = static_cast<float>(x), fz = static_cast<float>(z), d = std::fabs(fx - streamX(fz));
        float h = base + (fbm2(fx * 0.028f, fz * 0.028f, 21) - 0.42f) * 5.0f * smoothstepf(46.0f, 90.0f, std::sqrt((fx - 112) * (fx - 112) + (fz - 140) * (fz - 140)));
        h += smoothstepf(84.0f, 24.0f, fz) * 16.0f + smoothstepf(26.0f, 16.0f, fz + (valueNoise(fx * 0.08f, 0, 1.0f, 25) - 0.5f) * 12.0f) * 26.0f + smoothstepf(232.0f, 312.0f, fx) * 18.0f + smoothstepf(34.0f, 0.0f, fx) * 14.0f;
        h = lerp(base - 8.0f + d * 0.25f, h, fz < 18.0f ? 1.0f : smoothstepf(9.0f, 19.0f, d));
        return static_cast<int>(std::floor(h));
    };
    const auto onPath = [&](float x, float z) {
        const float n = (valueNoise(x * 0.13f, 0, z * 0.13f, 23) - 0.5f) * 5.0f;
        const float a = std::fabs(z - 176.0f - std::sin(x * 0.03f) * 5.0f) + n;                               // 東西の道
        const float b = x > 86 && x < 106 && z > 118 && z < 178 ? std::fabs(x - 96.0f) + n : 99.0f;           // 家の前
        const float c = std::sqrt((x - HomeStage::FIRE_X) * (x - HomeStage::FIRE_X) + (z - HomeStage::FIRE_Z) * (z - HomeStage::FIRE_Z)) - 14.0f + n;
        return std::min(a, std::min(b, c)) < 8.0f;
    };
    terrain(w, height, [&](int x, int y, int z, int depth) -> Mat {
        const uint32_t h = hash3(x, y, z, 2);
        const float d = std::fabs(x - streamX(static_cast<float>(z)));
        if (depth == 0)
        {
            if (d < 15.0f) { return d < 12.0f ? bed : sand.pick(h); }
            if (onPath(static_cast<float>(x), static_cast<float>(z)))
            {
                uint32_t id = 0;
                const bool seam = cobbleSeam(x, z, 8.0f, 88, id);
                return !seam && id % 3 == 0 ? stone.pick(id / 3) : sand.m[h % 7 == 0 ? 1 : 0];
            }
            return grass.m[valueNoise(x * 0.055f, 0, z * 0.055f, 24) > 0.55f ? 1 : h % 5 == 0 ? 2 : 0];
        }
        return depth < 5 ? earth.pick(h) : stone.m[(y / 3) % 3];
    });
    w.water.assign(static_cast<size_t>(g.w()) * g.d(), 0);
    w.waterLevel = base - 2.4f;
    w.waterTint = Vec3(0.12f, 0.52f, 0.58f);
    for (int z = 0; z < g.d(); ++z)
    {
        for (int x = 0; x < g.w(); ++x)
        {
            if (std::fabs(x - streamX(static_cast<float>(z))) < 17.0f && groundAt(g, x, z, 70) < base - 2) { w.water[static_cast<size_t>(z) * g.w() + x] = 1; }
        }
    }

    // ---- 大樹 ----
    props::LeafStyle great;
    great.dark = 0x35703A; great.mid = 0x569A42; great.light = 0x9CC84E;
    props::tree(w, Vec3(70, base - 1.0f, 70), 96, 50, 777, great);

    // ---- 家 ----
    const int hx = 96, hz = 98, half = 26, depthHalf = 17, wall = 22;
    g.box(hx - half - 2, base, hz - depthHalf - 2, hx + half + 2, base + 2, hz + depthHalf + 2, stone.m[1]);
    for (int y = base + 3; y < base + 3 + wall; ++y)
    {
        for (int z = hz - depthHalf; z <= hz + depthHalf; ++z)
        {
            for (int x = hx - half; x <= hx + half; ++x)
            {
                const bool edgeX = x == hx - half || x == hx + half, edgeZ = z == hz - depthHalf || z == hz + depthHalf;
                if (!edgeX && !edgeZ) { continue; }
                const int along = edgeZ ? x - (hx - half) : z - (hz - depthHalf), up = y - base - 3;
                const bool beam = along % 13 < 2 || up < 2 || up > wall - 3 || up == 11;
                g.set(x, y, z, beam ? wood.pick(hash3(x / 2, y / 5, z / 2, 3)) : plaster.pick(hash3(x, y, z, 4)));
            }
        }
    }
    const int fz = hz + depthHalf;
    g.box(hx - 6, base + 3, fz, hx + 6, base + 18, fz, dark);                       // 扉
    g.box(hx - 5, base + 3, fz + 1, hx + 5, base + 17, fz + 1, wood.m[1]);
    for (int y = base + 4; y < base + 17; y += 4) { g.box(hx - 5, y, fz + 2, hx + 5, y, fz + 2, dark); }
    g.set(hx + 3, base + 10, fz + 2, gold);
    for (int side : {-1, 1})                                                        // 窓
    {
        const int cx = hx + side * 17;
        g.box(cx - 5, base + 9, fz, cx + 5, base + 18, fz, glass);
        g.box(cx - 6, base + 8, fz + 1, cx + 6, base + 8, fz + 3, wood.m[2]);
        g.box(cx, base + 9, fz + 1, cx, base + 18, fz + 1, wood.m[1]); g.box(cx - 5, base + 13, fz + 1, cx + 5, base + 13, fz + 1, wood.m[1]);
        for (int i = -5; i <= 5; i += 2) { props::flower(w, cx + i, base + 9, fz + 2, i % 4 == 1 ? 0xFF7A8C : 0xFFD24A, 30U + i); }
        w.lights.push_back({Vec3(cx + 0.5f, base + 14.0f, fz + 6.0f), Vec3(4.0f, 2.4f, 0.8f), 48.0f, 0.1f});
    }
    for (int s = 0; s < 2; ++s) { g.box(hx - 9 + s, base + s, fz + 3, hx + 9 - s, base + s, fz + 8 - s * 3, stone.m[2]); }
    for (int i = 0; i <= 24; ++i) // 茅葺き屋根
    {
        const int y = base + wall + 3 + i, over = 5, zr = depthHalf + over - i;
        if (zr < 0) { break; }
        for (int x = hx - half - over + i / 5; x <= hx + half + over - i / 5; ++x)
        {
            for (int side : {-1, 1})
            {
                for (int t = 0; t < 4; ++t)
                {
                    const int z = hz + side * (zr - t);
                    const uint32_t h = hash3(x / 2, i, z, 6);
                    g.set(x, y, z, i > 14 && h % 6 == 0 ? grass.m[1] : thatch.m[(i % 4 == 0) ? 1 : h % 5 == 0 ? 2 : 0]);
                    if (i % 4 == 0 && t == 0 && h % 3 != 0) { g.set(x, y - 1, z, thatch.m[1]); }
                }
            }
            if (x == hx - half || x == hx + half) { for (int z = hz - zr + 3; z <= hz + zr - 3; ++z) { g.set(x, y, z, plaster.m[1]); } }
        }
    }
    g.box(hx - half - 3, base + wall + 26, hz - 2, hx + half + 3, base + wall + 28, hz + 2, wood.m[1]);
    g.box(hx + 14, base + wall + 10, hz - 9, hx + 20, base + wall + 36, hz - 3, stone.m[0]); // 煙突
    g.box(hx + 15, base + wall + 34, hz - 8, hx + 19, base + wall + 36, hz - 4, 0);
    w.emitters.push_back({AmbientEmitter::SMOKE, Vec3(hx + 17.5f, base + wall + 38.0f, hz - 5.5f), Vec3(1.5f, 0.5f, 1.5f), Vec3(0.75f, 0.75f, 0.8f), 5.0f});
    // 灯守の宿の旗。朝日の輪の中に灯籠
    g.box(hx + half + 7, base, fz - 2, hx + half + 8, base + 50, fz - 1, wood.m[2]);
    for (int x = 0; x < 20; ++x)
    {
        for (int y = 0; y < 13; ++y)
        {
            const int wave = static_cast<int>(std::sin(x * 0.42f) * 1.6f);
            const float dx = x - 9.0f, dy = y - 6.0f, r = std::sqrt(dx * dx + dy * dy), ax = std::fabs(dx);
            const bool roof = dy >= 1.5f && dy < 4.0f && ax < 4.2f - dy, body = dy > -2.5f && dy < 1.5f && ax < 1.6f, foot = dy >= -3.5f && dy <= -2.5f && ax < 2.6f;
            const bool sun = r > 4.4f && r < 5.6f;
            g.set(hx + half + 9 + x, base + 36 + y, fz - 1 + wave, body ? white : roof || foot || sun ? gold : y == 0 || y == 12 ? white : blue);
        }
    }

    // ---- 依頼の掲示板 ----
    const int bx = 156, bz = 142;
    g.box(bx - 15, base, bz, bx - 13, base + 28, bz + 2, wood.m[1]); g.box(bx + 13, base, bz, bx + 15, base + 28, bz + 2, wood.m[1]);
    g.box(bx - 14, base + 9, bz, bx + 14, base + 26, bz + 1, wood.m[0]);
    for (int i = 0; i < 5; ++i) { g.box(bx - 18 + i, base + 28 + i, bz - 4 + i, bx + 18 - i, base + 28 + i, bz + 6 - i, red); }
    const int notes[][4] = {{-12, 18, 7, 7}, {-3, 17, 6, 8}, {5, 19, 7, 6}, {-11, 10, 6, 6}, {-2, 10, 8, 5}, {7, 10, 5, 7}};
    for (const auto& n : notes)
    {
        g.box(bx + n[0], base + n[1], bz + 2, bx + n[0] + n[2] - 1, base + n[1] + n[3] - 1, bz + 2, paper);
        for (int y = n[1] + 1; y < n[1] + n[3] - 2; y += 2) { g.box(bx + n[0] + 1, base + y, bz + 2, bx + n[0] + n[2] - 3, base + y, bz + 2, dark); }
        g.set(bx + n[0] + n[2] / 2, base + n[1] + n[3] - 1, bz + 3, red);
    }
    props::hangingLantern(w, bx - 19, base + 28, bz + 3, 5, Vec3(4.6f, 2.8f, 1.0f));

    // ---- 焚き火 ----
    const int fx = static_cast<int>(HomeStage::FIRE_X), fzz = static_cast<int>(HomeStage::FIRE_Z);
    const int fy = groundAt(g, fx, fzz, 60);
    for (int i = 0; i < 11; ++i)
    {
        const float a = i * 2.0f * PI_F / 11.0f;
        props::rock(w, Vec3(fx + std::cos(a) * 8.0f, static_cast<float>(fy), fzz + std::sin(a) * 8.0f), 2.0f, 0x7A7C88, 60U + i);
    }
    const Mat fire = p.addClear(mat(0xFF7A20, 3.4f, 0, 0, 0.35f));
    for (int i = 0; i < 5; ++i)
    {
        const float a = i * 1.256f;
        g.limb(Vec3(fx + std::cos(a) * 5.5f, fy + 0.5f, fzz + std::sin(a) * 5.5f), Vec3(fx + 0.5f, fy + 6.0f, fzz + 0.5f), 1.2f, 0.8f, [&](int x, int y, int z) { return wood.pick(hash3(x, y, z, 9)); });
    }
    g.ellipsoid(Vec3(fx + 0.5f, fy + 3.5f, fzz + 0.5f), Vec3(2.6f, 4.6f, 2.6f), fire);
    g.ellipsoid(Vec3(fx + 0.5f, fy + 7.5f, fzz + 0.5f), Vec3(1.5f, 3.6f, 1.5f), fire);
    w.lights.push_back({Vec3(fx + 0.5f, fy + 10.0f, fzz + 0.5f), Vec3(6.4f, 2.9f, 0.9f), 96.0f, 0.9f});
    w.emitters.push_back({AmbientEmitter::FLAME, Vec3(fx + 0.5f, fy + 6.0f, fzz + 0.5f), Vec3(2.0f, 1.5f, 2.0f), Vec3(1.0f, 0.62f, 0.18f), 26.0f});
    w.emitters.push_back({AmbientEmitter::EMBER, Vec3(fx + 0.5f, fy + 9.0f, fzz + 0.5f), Vec3(2, 1, 2), Vec3(1.0f, 0.5f, 0.12f), 7.0f});
    for (int side : {-1, 1}) // 丸太の椅子
    {
        const Vec3 a = side < 0 ? Vec3(fx - 11.0f, fy + 2.5f, fzz - 21.0f) : Vec3(fx + 24.0f, fy + 2.5f, fzz - 9.0f), b = side < 0 ? Vec3(fx + 11.0f, fy + 2.5f, fzz - 22.0f) : Vec3(fx + 22.0f, fy + 2.5f, fzz + 11.0f);
        g.limb(a, b, 2.9f, 2.9f, [&](int x, int y, int z) { return wood.pick(hash3(x / 2, y, z / 6, 9)); });
    }
    // 主人公の寝床
    g.box(fx - 38, fy, fzz - 6, fx - 19, fy, fzz + 12, blue); g.box(fx - 38, fy, fzz - 6, fx - 19, fy + 1, fzz - 3, white);
    for (int x = fx - 38; x <= fx - 19; ++x) { if (x % 4 == 0) { g.box(x, fy, fzz - 2, x, fy, fzz + 12, gold); } }

    // ---- 小川の橋 ----
    const int brz = 176;
    const int bcx = static_cast<int>(streamX(static_cast<float>(brz)));
    for (int x = bcx - 24; x <= bcx + 24; ++x)
    {
        const float t = (x - bcx) / 24.0f;
        const int y = base - 1 + static_cast<int>((1.0f - t * t) * 6.0f);
        for (int z = brz - 8; z <= brz + 8; ++z)
        {
            g.set(x, y, z, (x % 4 == 0) ? wood.m[1] : wood.pick(hash3(x / 4, 0, 0, 8)));
            g.set(x, y - 1, z, dark);
        }
        for (int z : {brz - 8, brz + 8})
        {
            g.set(x, y + 6, z, wood.m[2]);
            if ((x - bcx) % 8 == 0) { g.box(x, y, z, x, y + 7, z, wood.m[1]); }
        }
    }

    // ---- 畑と柵 ----
    const int gx0 = 22, gz0 = 146, gx1 = 66, gz1 = 196;
    for (int z = gz0; z <= gz1; ++z)
    {
        for (int x = gx0; x <= gx1; ++x)
        {
            const int y = groundAt(g, x, z, 60);
            const bool edge = x == gx0 || x == gx1 || z == gz0 || z == gz1;
            if (edge)
            {
                const int along = x == gx0 || x == gx1 ? z : x;
                if (z == gz1 && std::abs(x - 44) < 6) { continue; }
                if (along % 8 < 2) { g.box(x, y, z, x, y + 8, z, wood.m[2]); }
                else { g.set(x, y + 3, z, wood.m[0]); g.set(x, y + 6, z, wood.m[0]); }
            }
            else if ((z - gz0) % 9 > 2)
            {
                g.set(x, y - 1, z, soil);
                if ((z - gz0) % 9 == 5 && x % 7 == 3)
                {
                    const int crop = (z - gz0) / 9 % 3;
                    if (crop == 0) { g.ellipsoid(Vec3(x + 0.5f, y + 1.8f, z + 0.5f), Vec3(2.6f, 2.0f, 2.6f), pumpkin); g.set(x, y + 4, z, leaf); }
                    else if (crop == 1) { g.box(x, y, z, x, y + 5, z, leaf); g.box(x - 1, y + 3, z, x + 1, y + 3, z, leaf); g.set(x + 1, y + 4, z, red); g.set(x - 1, y + 2, z, red); }
                    else { g.ellipsoid(Vec3(x + 0.5f, y + 1.0f, z + 0.5f), Vec3(2.4f, 1.8f, 2.4f), leaf); }
                }
            }
        }
    }
    // 荷物・灯籠・井戸まわり
    props::crate(w, hx - half - 12, base, fz - 4, 8, 0xA2764C); props::crate(w, hx - half - 10, base + 8, fz - 3, 6, 0x8E6440); props::crate(w, hx - half - 21, base, fz - 2, 7, 0x8E6440);
    props::pot(w, hx + half + 2, base, fz + 6, 3.4f, 0xB4643C); props::pot(w, hx + half - 5, base, fz + 7, 2.6f, 0x4A7A8C);
    for (const auto& l : {std::pair<int, int>{74, 164}, {140, 196}, {176, 196}, {236, 166}, {120, 136}}) { props::standingLantern(w, l.first, groundAt(g, l.first, l.second, 60), l.second, 15, Vec3(5.4f, 3.2f, 1.1f)); }

    // ---- まわりの森と草花 ----
    props::LeafStyle cherry;
    cherry.dark = 0xB05A7C; cherry.mid = 0xE48AAA; cherry.light = 0xFFC8DC;
    props::LeafStyle conifer;
    conifer.dark = 0x2A5A40; conifer.mid = 0x3E7450; conifer.light = 0x74A462;
    const int trees[][4] = {{150, 50, 40, 0}, {184, 34, 50, 2}, {222, 60, 44, 0}, {262, 42, 54, 2}, {286, 92, 46, 1}, {250, 116, 34, 1}, {300, 150, 48, 0}, {14, 120, 40, 0}, {10, 40, 52, 2}, {130, 22, 48, 2}, {304, 40, 52, 0}, {28, 22, 46, 2}, {290, 214, 40, 0}, {266, 196, 30, 2}, {10, 214, 36, 1}, {210, 8, 46, 2}, {240, 10, 40, 1}, {60, 8, 44, 2}, {90, 12, 50, 0}, {116, 8, 44, 2}, {160, 10, 50, 2}, {184, 6, 42, 0}, {268, 8, 48, 2}, {290, 12, 44, 1}, {6, 90, 46, 2}, {312, 100, 50, 2}, {308, 186, 44, 1}};
    for (const auto& t : trees)
    {
        const Vec3 at(static_cast<float>(t[0]), static_cast<float>(groundAt(g, t[0], t[1], 64)) - 1.0f, static_cast<float>(t[1]));
        if (t[3] == 2) { props::pine(w, at, static_cast<float>(t[2]), t[2] * 0.28f, 500U + t[0], conifer); }
        else { props::tree(w, at, static_cast<float>(t[2]), t[2] * 0.42f, 500U + t[0], t[3] == 1 ? cherry : great); }
    }
    for (int z = 6; z < 250; z += 4)
    {
        for (int x = 4; x < 316; x += 4)
        {
            const uint32_t h = hash3(x, 1, z, 56);
            const int px = x + static_cast<int>(h % 4), pz = z + static_cast<int>((h >> 3) % 4), y = groundAt(g, px, pz, 56);
            const Mat top = g.get(px, y - 1, pz);
            if (top != grass.m[0] && top != grass.m[1] && top != grass.m[2]) { continue; }
            if (px > gx0 - 2 && px < gx1 + 2 && pz > gz0 - 2 && pz < gz1 + 2) { continue; }
            if (h % 5 < 2) { props::grassTuft(w, px, y, pz, 0x78AC4C, h); }
            if (h % 9 == 0) { const uint32_t petals[4] = {0xFFFFFF, 0xFFD24A, 0xFF9AC0, 0xB49AFF}; props::flower(w, px, y, pz, petals[(h >> 9) % 4], h); }
            if (h % 71 == 0) { props::bush(w, Vec3(static_cast<float>(px), static_cast<float>(y), static_cast<float>(pz)), 4.0f + (h >> 7) % 3, h, great); }
            if (h % 97 == 0) { props::rock(w, Vec3(static_cast<float>(px), static_cast<float>(y), static_cast<float>(pz)), 3.0f + (h >> 7) % 3, 0x8A8C98, h); }
        }
    }
    // 奥の丘から落ちる滝
    const int wx = static_cast<int>(streamX(16.0f)) - 5;
    const int fallTop = groundAt(g, wx + 5, 8, 100);
    for (int i = 0; i < 26; ++i) { const uint32_t h = hash3(i, 3, 3, 70); const int side = i % 2 ? 1 : -1; props::rock(w, Vec3(wx + 5.0f + side * (9.0f + h % 14), base - 2.0f + (h >> 6) % 34, 20.0f), 4.0f + (h >> 12) % 3, 0x7E808C, h); }
    g.box(wx, base - 3, 18, wx + 10, base + 60, 34, 0); g.box(wx - 1, base - 3, 10, wx + 11, fallTop - 1, 17, stone.m[1]);
    props::waterfall(w, wx, fallTop, base - 3, 18, 11, 0xA8E0F0, 0.2f);

    w.atmosphere = homeDay();
    w.touch();
    return world;
}

// ======================================================================= 出撃前の洞窟
std::shared_ptr<VoxelWorld> buildDepart()
{
    auto world = std::make_shared<VoxelWorld>();
    VoxelWorld& w = *world;
    w.grid = VoxelGrid(256, 144, 224);
    VoxelGrid& g = w.grid;
    Palette& p = w.palette;
    const int base = static_cast<int>(DepartStage::GROUND), sx = static_cast<int>(DepartStage::STAIR_X), sz = static_cast<int>(DepartStage::STAIR_Z);
    const Trio rock = trio(p, 0x4A5068, 0x3C4258, 0x5A607A), slab = trio(p, 0x868CA0, 0x747A90, 0x989EB0, 0.35f), brick = trio(p, 0x6A7088, 0x5A6078, 0x7C829A, 0.15f);
    const Mat moss = p.add(mat(0x4E7A48)), mossL = p.add(mat(0x689A54)), bed = p.add(mat(0x20384A)), trim = p.add(mat(0xB8B09C, 0, 0.4f)), gold = p.add(mat(0xD8A448, 0.15f, 0.9f, 0.2f));
    const Mat rune = p.add(mat(0x4AE8F0, 2.4f, 0.4f, 0, 0.05f, MAT_RUNE)), abyss = p.add(mat(0x2AAAD0, 1.15f, 0, 0, 0, MAT_PORTAL)), groove = p.add(mat(0x2A3044));

    const auto pool = [&](float x, float z) {
        const float dx = std::fabs(x - 128.0f) - 78.0f, dz = z - 186.0f;
        return std::sqrt(dx * dx * 0.55f + dz * dz * 1.4f) / 30.0f + (valueNoise(x * 0.06f, 0, z * 0.06f, 15) - 0.5f) * 0.5f;
    };
    // 岩盤と床
    terrain(w, [&](int x, int z) {
        const float pd = pool(static_cast<float>(x), static_cast<float>(z));
        return pd < 1.0f ? static_cast<int>(base - 9.0f + pd * 5.0f) : base;
    }, [&](int x, int y, int z, int depth) -> Mat {
        const uint32_t h = hash3(x, y, z, 3);
        if (depth == 0)
        {
            const float pd = pool(static_cast<float>(x), static_cast<float>(z)), n = valueNoise(x * 0.05f, 0, z * 0.05f, 16);
            if (pd < 1.0f) { return bed; }
            if (n > 0.62f || pd < 1.12f) { return h % 3 ? moss : mossL; }
            uint32_t id = 0;
            return cobbleSeam(x, z, 10.0f, 99, id) ? groove : slab.pick(id);
        }
        return depth < 12 ? brick.m[(y / 3) % 3] : rock.m[(y / 4) % 3];
    });
    // 洞窟の壁と天井（手前は開け、天井には光の差す穴をあける）
    parallelFor(g.d(), [&](int z) {
        for (int y = base; y < g.h(); ++y)
        {
            for (int x = 0; x < g.w(); ++x)
            {
                const float dx = (x - 128.0f) / 118.0f, dz = (z - 150.0f) / 128.0f, dy = std::max(0.0f, (y - 76.0f) / 58.0f);
                const float n = (valueNoise(x * 0.045f, y * 0.055f, z * 0.045f, 17) - 0.5f) * 0.34f + (valueNoise(x * 0.14f, y * 0.16f, z * 0.14f, 18) - 0.5f) * 0.10f;
                const float d = std::sqrt(dx * dx * 1.05f + dz * dz + dy * dy);
                const float hx = x - 146.0f, hz = z - 84.0f;
                const bool hole = y > 90 && hx * hx + hz * hz < 30.0f * 30.0f + n * 1500.0f;
                if (d + n > 0.98f && !hole && z < 186)
                {
                    const uint32_t h = hash3(x / 2, y / 2, z / 2, 19);
                    const bool topMoss = valueNoise(x * 0.07f, y * 0.12f, z * 0.07f, 20) > 0.66f;
                    g.data()[g.index(x, y, z)] = topMoss ? (h % 3 ? moss : mossL) : rock.m[((y / 5 + static_cast<int>(valueNoise(x * 0.05f, 0, z * 0.05f, 21) * 5.0f)) % 3 + 3) % 3];
                }
            }
        }
    });
    w.water.assign(static_cast<size_t>(g.w()) * g.d(), 0);
    w.waterLevel = base - 2.2f;
    w.waterTint = Vec3(0.08f, 0.46f, 0.60f);
    for (int z = 0; z < g.d(); ++z) { for (int x = 0; x < g.w(); ++x) { if (pool(static_cast<float>(x), static_cast<float>(z)) < 1.0f && g.get(x, base - 1, z) == 0) { w.water[static_cast<size_t>(z) * g.w() + x] = 1; } } }

    // ---- 大階段 ----
    const int halfW = 24, steps = 12, tread = 6, rise = 2;
    for (int s = 0; s < steps; ++s)
    {
        const int z1 = sz + 26 - s * tread, y1 = base - 1 - s * rise;
        for (int z = z1 - tread + 1; z <= z1; ++z)
        {
            for (int x = sx - halfW; x <= sx + halfW; ++x)
            {
                for (int y = std::max(0, y1); y < base; ++y) { g.set(x, y, z, 0); }
                const bool nose = z == z1;
                g.set(x, y1 - 1, z, nose ? trim : slab.pick(hash3(x / 9, s, 0, 22)));
                if (hash3(x / 2, s, z / 2, 23) % 11 == 0) { g.set(x, y1 - 1, z, moss); }
            }
        }
    }
    const int endZ = sz + 26 - steps * tread;
    // 奥の門（青く光る入口）
    for (int y = 0; y < base + 34; ++y)
    {
        for (int x = sx - halfW - 12; x <= sx + halfW + 12; ++x)
        {
            const float dx = static_cast<float>(x - sx), dy = std::max(0.0f, static_cast<float>(y - base + 2)), r = std::sqrt(dx * dx + dy * dy * 1.1f);
            for (int z = endZ - 8; z <= endZ; ++z)
            {
                if (r < halfW) { g.set(x, y, z, z == endZ - 8 ? abyss : 0); }
                else if (r < halfW + 9.0f)
                {
                    const float a = std::atan2(dy, dx) / PI_F * 13.0f;
                    const bool seam = a - std::floor(a) < 0.10f;
                    const bool mark = std::fabs(r - halfW - 4.5f) < 1.3f && !seam && y > base - 4;
                    g.set(x, y, z, z == endZ && mark ? rune : z == endZ && seam ? 0 : brick.pick(hash3(static_cast<int>(a), z / 4, 0, 24)));
                }
            }
        }
    }
    for (int side : {-1, 1}) // 階段の袖壁と柱
    {
        const int x0 = sx + side * (halfW + 1), x1 = sx + side * (halfW + 6);
        for (int z = endZ; z <= sz + 30; ++z)
        {
            for (int x = std::min(x0, x1); x <= std::max(x0, x1); ++x)
            {
                g.box(x, 4, z, x, base + 3, z, brick.pick(hash3(x / 3, z / 7, 1, 25)));
                g.set(x, base + 4, z, x == x0 || x == x1 ? gold : trim);
            }
        }
        for (int k = 0; k < 3; ++k)
        {
            const int cz = sz + 28 - k * 27, cx = sx + side * (halfW + 4), top = base + 26 + k * 6;
            for (int y = base; y < top; ++y)
            {
                const int r = y < base + 5 || y > top - 4 ? 5 : 4;
                for (int z = -r; z <= r; ++z) { for (int x = -r; x <= r; ++x) { if (x * x + z * z <= r * r + 2 && !(r == 4 && (x + z) % 3 == 0 && x * x + z * z > 12)) { g.set(cx + x, y, cz + z, r == 5 ? trim : slab.pick(hash3(0, y / 7, k, 26))); } } }
            }
            if (k == 0) { props::brazier(w, cx, top, cz, Vec3(6.4f, 3.1f, 1.1f)); }
            else { props::crystals(w, Vec3(cx + 0.5f, static_cast<float>(top), cz + 0.5f), 13.0f, k == 1 ? 0x4AD8F0 : 0xB07AFF, 2.4f, 5, 70U + k * 3 + side); w.lights.push_back({Vec3(cx + 0.5f, top + 8.0f, cz + 6.0f), k == 1 ? Vec3(0.6f, 2.6f, 3.2f) : Vec3(2.4f, 1.2f, 4.0f), 70.0f, 0.1f}); }
        }
    }
    w.lights.push_back({Vec3(static_cast<float>(sx), 24.0f, endZ + 16.0f), Vec3(0.5f, 2.6f, 3.3f), 80.0f, 0.12f});
    w.lights.push_back({Vec3(static_cast<float>(sx), base + 12.0f, endZ + 14.0f), Vec3(0.4f, 1.9f, 2.4f), 80.0f, 0.12f});
    w.emitters.push_back({AmbientEmitter::STAR, Vec3(static_cast<float>(sx), 20.0f, endZ + 22.0f), Vec3(20, 12, 20), Vec3(0.35f, 0.95f, 1.0f), 24.0f});
    w.emitters.push_back({AmbientEmitter::MIST, Vec3(static_cast<float>(sx), 14.0f, endZ + 20.0f), Vec3(20, 6, 18), Vec3(0.20f, 0.60f, 0.70f), 7.0f});

    // ---- 立体地図の台座 ----
    for (float pxf : {DepartStage::PEDESTAL_LX, DepartStage::PEDESTAL_RX})
    {
        const int px = static_cast<int>(pxf), pz = static_cast<int>(DepartStage::PEDESTAL_Z), top = static_cast<int>(DepartStage::PEDESTAL_TOP);
        for (int y = base; y < top; ++y)
        {
            const int step = (y - base) / 3;
            const float r = 27.0f - step * 3.0f;
            for (int z = -28; z <= 28; ++z)
            {
                for (int x = -28; x <= 28; ++x)
                {
                    const float d = std::sqrt(static_cast<float>(x * x + z * z));
                    if (d > r) { continue; }
                    const float a = std::atan2(static_cast<float>(z), static_cast<float>(x)) / PI_F * 16.0f;
                    const bool side = d > r - 1.2f, seam = a - std::floor(a) < 0.12f;
                    Mat m = side ? (seam ? groove : brick.pick(hash3(static_cast<int>(a), step, 0, 27))) : slab.pick(hash3(x / 5, step, z / 5, 28));
                    if (y == top - 1 && (std::fabs(d - 13.0f) < 1.0f || std::fabs(d - 16.5f) < 0.7f)) { m = rune; }
                    if (y == top - 1 && d < 9.0f && (std::abs(x) == std::abs(z) || x == 0 || z == 0)) { m = rune; }
                    if ((y - base) % 3 == 2 && side) { m = trim; }
                    g.set(px + x, y, pz + z, m);
                }
            }
        }
        w.lights.push_back({Vec3(px + 0.5f, top + 8.0f, pz + 0.5f), Vec3(0.6f, 2.8f, 3.3f), 60.0f, 0.1f});
        w.emitters.push_back({AmbientEmitter::STAR, Vec3(px + 0.5f, top + 1.0f, pz + 0.5f), Vec3(15, 1, 15), Vec3(0.35f, 0.95f, 1.0f), 12.0f});
    }

    // ---- 結晶・根・たいまつ ----
    const int cs[][5] = {{26, 96, 30, 0, 7}, {42, 74, 22, 1, 6}, {232, 92, 32, 1, 7}, {214, 70, 24, 0, 6}, {16, 156, 24, 1, 6}, {242, 158, 26, 0, 6}, {76, 60, 20, 0, 5}, {178, 58, 20, 1, 5}, {52, 196, 13, 0, 5}, {206, 194, 14, 1, 5}};
    for (const auto& c : cs)
    {
        const int y = groundAt(g, c[0], c[1], 70);
        props::crystals(w, Vec3(c[0] + 0.5f, static_cast<float>(std::min(y, base + 6)) - 1.0f, c[1] + 0.5f), static_cast<float>(c[2]), c[3] ? 0xA878FF : 0x46D8F0, 2.3f, c[4], 80U + c[0]);
        w.lights.push_back({Vec3(c[0] + 0.5f, base + 14.0f, c[1] + 12.0f), c[3] ? Vec3(2.9f, 1.4f, 4.9f) : Vec3(0.7f, 3.5f, 4.4f), 84.0f, 0.1f});
        w.emitters.push_back({AmbientEmitter::MOTE, Vec3(c[0] + 0.5f, base + 16.0f, c[1] + 6.0f), Vec3(12, 12, 10), c[3] ? Vec3(0.7f, 0.45f, 1.0f) : Vec3(0.35f, 0.95f, 1.0f), 3.0f});
    }
    for (int i = 0; i < 70; ++i) // 天井から下がる根と蔦
    {
        const uint32_t h = hash3(i, 4, 4, 91);
        const int x = 20 + static_cast<int>(h % 216), z = 40 + static_cast<int>((h >> 8) % 120);
        int y = g.h() - 1;
        while (y > base + 40 && g.get(x, y, z) != 0) { --y; }
        if (y > base + 44 && y < g.h() - 1 && std::abs(x - sx) > 20) { props::hangingVine(w, x, y + 1, z, 10 + static_cast<int>((h >> 16) % 30), i % 3 ? 0x4E7A48 : 0x6A5440, h); }
    }
    for (int i = 0; i < 26; ++i)
    {
        const uint32_t h = hash3(i, 5, 5, 92);
        const int x = 14 + static_cast<int>(h % 228), z = 80 + static_cast<int>((h >> 8) % 128);
        if (std::abs(x - sx) < 40 || pool(static_cast<float>(x), static_cast<float>(z)) < 1.1f || std::abs(x - 66) < 32 || std::abs(x - 190) < 32) { continue; }
        if (i % 3 == 0) { props::mushroom(w, Vec3(x + 0.5f, static_cast<float>(base), z + 0.5f), 6.0f + h % 6, 4.0f, i % 2 ? 0x3CC8E8 : 0xA87AFF, 1.5f, h); }
        else if (i % 3 == 1) { props::rock(w, Vec3(static_cast<float>(x), static_cast<float>(base), static_cast<float>(z)), 4.0f + h % 4, 0x5A607A, h); }
        else { props::grassTuft(w, x, base, z, 0x5E9A58, h); }
    }
    for (int side : {-1, 1}) { props::statue(w, sx + side * 46, base, sz + 14, 0x8A90A4, 0x5AF0F0); props::standingLantern(w, sx + side * 38, base, sz + 62, 15, Vec3(5.4f, 3.2f, 1.2f)); }

    Atmosphere& a = w.atmosphere;
    a.sunDir = normalize(Vec3(0.24f, 0.92f, -0.20f));
    a.sunColor = Vec3(2.4f, 2.5f, 2.2f); a.ambient = Vec3(0.040f, 0.060f, 0.095f);
    a.skyTop = Vec3(0.40f, 0.60f, 0.80f); a.skyBottom = Vec3(0.012f, 0.022f, 0.036f); a.skyKind = 0;
    a.fogColor = Vec3(0.014f, 0.028f, 0.040f); a.fogDensity = 0.0020f; a.fogHeight = 60.0f; a.shafts = 1.4f; a.exposure = 0.98f; a.bloom = 0.85f; a.contrast = 1.12f;
    w.touch();
    return world;
}
} // namespace stage3d
