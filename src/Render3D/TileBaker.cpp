#include "Render3D/TileBaker.h"

#include "Render3D/WorldMesher.h"

namespace
{
constexpr int T = dungeon3d::TILE;
constexpr int N = DungeonPlan::TILES;
constexpr int W = T * N;                                        // 地形の一辺（ボクセル）
constexpr int ROWS = W * 2;                                     // 絵の縦は半ボクセル単位で扱う
constexpr int ROW_PX = TileSheet::VOXEL_PX / 2;
constexpr int GROUND = static_cast<int>(dungeon3d::FLOOR_Y);

/// @brief 絵の1点に見えている面
struct Seen
{
    enum Face : uint8_t { NOTHING, TOP, FRONT, WATER };
    int16_t z = 0;
    int8_t y = 0;
    Face face = NOTHING;
};

struct Lit
{
    Vec3 color;     // 照らされて見える色
    Vec3 glow;      // 自分で光っている色。明るさの調整を受けない
};

/// @brief 3D表示の仕上げ（post.frag）と同じ、彩度を保ちながら白へ抜ける色調
Vec3 tonemap(const Vec3& _c)
{
    const auto curve = [](float v) { return v * (2.51f * v + 0.03f) / (v * (2.43f * v + 0.59f) + 0.14f); };
    const float peak = std::max(_c.x, std::max(_c.y, _c.z));
    return lerp(Vec3(curve(_c.x), curve(_c.y), curve(_c.z)), _c * (curve(peak) / std::max(peak, 1e-4f)), 0.45f);
}

float luma(const Vec3& _c) { return dot(_c, Vec3(0.2126f, 0.7152f, 0.0722f)); }

class Baker
{
public:
    Baker(const DungeonPlan& _plan, const VoxelWorld& _world)
        : mPlan(_plan), mWorld(_world), mGrid(_world.grid), mAir(_world.atmosphere), mLighting(_plan, _world), mWaterY(static_cast<int>(_world.waterLevel))
    {
        for (int i = 0; i < 256; ++i)
        {
            const uint32_t rgb = mWorld.palette.get(i).rgb;
            mColor[i] = srgbToLinear(rgb);
            mShade[i] = Vec3(static_cast<float>(rgb >> 16 & 255), static_cast<float>(rgb >> 8 & 255), static_cast<float>(rgb & 255)) / 255.0f;
        }
        for (size_t i = 0; i < mGamma.size(); ++i)
        {
            const float v = std::pow(static_cast<float>(i) / static_cast<float>(mGamma.size() - 1), 1.0f / 2.2f);
            mGamma[i] = static_cast<uint8_t>(std::lround(v * 31.0f) * 255 / 31);
        }
    }

    TileSheet run()
    {
        measure();
        std::vector<Lit> lit(mSeen.size());
        parallelFor(W, [&](int x) { look(x); });
        parallelFor(W, [&](int x) {
            for (int r = 0; r < ROWS; ++r)
            {
                const Seen& s = mSeen[at(x, r)];
                const bool same = r > 0 && s.face == Seen::TOP && mSeen[at(x, r - 1)].face == s.face && mSeen[at(x, r - 1)].z == s.z && mSeen[at(x, r - 1)].y == s.y;
                lit[at(x, r)] = same ? lit[at(x, r - 1)] : shade(x, s);
            }
        });
        return develop(lit);
    }

private:
    const DungeonPlan& mPlan;
    const VoxelWorld& mWorld;
    const VoxelGrid& mGrid;
    const Atmosphere& mAir;
    TileLighting mLighting;
    int mWaterY;
    std::array<Vec3, 256> mColor{};             // 素材の色（計算用の線形RGB）
    std::array<Vec3, 256> mShade{};             // 素材の色（見た目の明るさ）
    std::array<uint8_t, 8192> mGamma{};         // 線形の明るさ → 32段階に丸めた画素の値
    std::vector<uint8_t> mTop;                  // 列ごとの一番上のボクセル + 1
    std::vector<float> mAway;                   // 歩ける床からの距離
    std::vector<Seen> mSeen;

    static size_t at(int _x, int _row) { return static_cast<size_t>(_x) * ROWS + _row; }
    static size_t col(int _x, int _z) { return static_cast<size_t>(_z) * W + _x; }
    bool solid(int _x, int _y, int _z) const { return mGrid.get(_x, _y, _z) != 0; }
    static bool inside(int _x, int _z) { return _x >= 0 && _z >= 0 && _x < W && _z < W; }
    bool walk(int _x, int _z) const { return inside(_x, _z) && mPlan.cell[_z / T][_x / T] >= CELL_TYPE::FLOOR; }
    bool stairs(int _x, int _z) const { return inside(_x, _z) && mPlan.cell[_z / T][_x / T] == CELL_TYPE::STEP; }
    bool wet(int _x, int _z) const { return !mWorld.water.empty() && mWorld.water[col(_x, _z)] != 0; }

    void measure()
    {
        mTop.assign(static_cast<size_t>(W) * W, 0);
        mAway.assign(mTop.size(), 1e6f);
        mSeen.assign(static_cast<size_t>(W) * ROWS, Seen());
        parallelFor(W, [&](int z) {
            for (int y = 0; y < mGrid.h(); ++y)
            {
                for (int x = 0; x < W; ++x)
                {
                    if (mGrid.raw(x, y, z) != 0) { mTop[col(x, z)] = static_cast<uint8_t>(y + 1); }
                }
            }
        });
        const auto relax = [&](int _x, int _z, int _dx, int _dz, float _step) {
            const int x = _x + _dx, z = _z + _dz;
            if (x >= 0 && z >= 0 && x < W && z < W) { mAway[col(_x, _z)] = std::min(mAway[col(_x, _z)], mAway[col(x, z)] + _step); }
        };
        for (int z = 0; z < W; ++z)
        {
            for (int x = 0; x < W; ++x)
            {
                if (walk(x, z)) { mAway[col(x, z)] = 0.0f; }
                relax(x, z, -1, 0, 1.0f); relax(x, z, 0, -1, 1.0f); relax(x, z, -1, -1, 1.41f); relax(x, z, 1, -1, 1.41f);
            }
        }
        for (int z = W - 1; z >= 0; --z)
        {
            for (int x = W - 1; x >= 0; --x)
            {
                relax(x, z, 1, 0, 1.0f); relax(x, z, 0, 1, 1.0f); relax(x, z, 1, 1, 1.41f); relax(x, z, -1, 1, 1.41f);
            }
        }
    }

    /// @brief 縦1列に見えている面を、奥から手前へ、下から上へ重ねて決める
    void look(int _x)
    {
        const auto put = [&](int _row, const Seen& _s) { if (_row >= 0 && _row < ROWS) { mSeen[at(_x, _row)] = _s; } };
        for (int z = 0; z < W; ++z)
        {
            const bool water = wet(_x, z);
            const int top = std::max<int>(mTop[col(_x, z)], water ? mWaterY + 1 : 0);
            for (int y = 0; y < top; ++y)
            {
                const int row = z * 2 - (y + 1 - GROUND); // 高さ1つで半ボクセルぶん上にずれる
                Seen s;
                s.z = static_cast<int16_t>(z); s.y = static_cast<int8_t>(y);
                if (mGrid.raw(_x, y, z) == 0)
                {
                    if (water && y == mWaterY) { s.face = Seen::WATER; put(row, s); put(row + 1, s); }
                    continue;
                }
                if (!solid(_x, y, z + 1)) { s.face = Seen::FRONT; put(row + 2, s); }
                if (!solid(_x, y + 1, z)) { s.face = Seen::TOP; put(row, s); put(row + 1, s); }
            }
        }
    }

    bool blocked(Vec3 _p, const Vec3& _step, int _count) const
    {
        for (int i = 0; i < _count; ++i)
        {
            _p += _step;
            const int x = static_cast<int>(_p.x), y = static_cast<int>(_p.y), z = static_cast<int>(_p.z);
            if (_p.x < 0.0f || _p.z < 0.0f || x >= W || z >= W || y >= mGrid.h()) { return false; }
            const Mat m = y < mTop[col(x, z)] ? mGrid.raw(x, y, z) : 0;
            if (m != 0 && m < Palette::CLEAR_FIRST) { return true; }
        }
        return false;
    }

    /// @brief 面に届く光の量
    Vec3 light(const Vec3& _p, const Vec3& _n, float _occlusion) const
    {
        const Vec3 sky = mAir.ambient + mAir.skyTop * 0.10f;
        Vec3 sum = sky * ((0.72f + 0.28f * _n.y) * _occlusion);
        const float facing = dot(_n, mAir.sunDir);
        const bool steps = stairs(static_cast<int>(_p.x), static_cast<int>(_p.z)); // 段が影や光に埋もれないよう、そろった明るさにする
        if (facing > 0.0f)
        {
            // 歩く床に落ちる影は薄くする。濃いと、歩けない所と見分けにくい
            const float shadow = _n.y > 0.5f && _p.y < GROUND + 1.0f && walk(static_cast<int>(_p.x), static_cast<int>(_p.z)) ? 0.5f : 0.0f;
            sum += mAir.sunColor * (facing * (steps || !blocked(_p, mAir.sunDir, 70) ? 1.0f : shadow));
        }
        sum += mAir.sunColor * (0.12f * _occlusion); // まわりからの照り返し
        const int tx = std::clamp(static_cast<int>(_p.x) / T, 0, N - 1), tz = std::clamp(static_cast<int>(_p.z) / T, 0, N - 1);
        for (const int i : mLighting.lights[static_cast<size_t>(tz) * N + tx])
        {
            const PointLight& l = mWorld.lights[static_cast<size_t>(i)];
            const Vec3 to = l.pos - _p;
            const float d = length(to);
            if (d >= l.radius) { continue; }
            const float near2 = d * d / (l.radius * l.radius), k = clamp01(1.0f - near2 * near2), fade = k * k / (1.0f + d * d * 0.0055f);
            const float direct = std::max(0.0f, dot(_n, to) / std::max(d, 0.001f));
            if (steps && d < T * 0.8f) { continue; }
            const bool hidden = blocked(_p, to * (2.0f / std::max(d, 2.0f)), static_cast<int>(d * 0.5f) - 2);
            sum += l.color * (fade * ((hidden ? 0.0f : direct) + 0.14f * _occlusion));
        }
        return sum;
    }

    Lit shade(int _x, const Seen& _s) const
    {
        if (_s.face == Seen::NOTHING) { return {}; }
        return _s.face == Seen::WATER ? shadeWater(_x, _s) : shadeVoxel(_x, _s.y, _s.z, _s.face == Seen::TOP);
    }

    Lit shadeVoxel(int _x, int _y, int _z, bool _top) const
    {
        const Mat id = mGrid.raw(_x, _y, _z);
        const VoxelMaterial& m = mWorld.palette.get(id);
        const float r = rand01(_x, _y, _z, 91);
        const bool ground = _top && _y >= GROUND - 2 && _y < GROUND && walk(_x, _z);
        Vec3 color = (ground ? lerp(mColor[id], mLighting.floorColor, 0.18f) : mColor[id]) * (1.0f + (std::floor(r * 5.0f) / 4.0f - 0.5f) * 2.0f * m.grain * (ground ? 0.6f : 1.0f));

        if (ground && m.reflect > 0.8f)
        {
            // 水たまり。映り込みの代わりに、水の色と波の筋を入れて、穴に見えないようにする
            color = lerp(color, mWorld.waterTint * 0.32f, 0.75f);
            if (ripple(_x, _z)) { color *= 1.9f; }
        }

        // 出っぱった角を明るく、くぼみの縁を暗く（world.frag と同じ考え方）
        const auto side = [&](int _u, int _v, int _out) { return _top ? solid(_x + _u, _y + _out, _z + _v) : solid(_x + _u, _y + _v, _z + _out); };
        int convex = 0;
        float occ = 0.0f;
        for (const auto& o : {std::pair<int, int>{1, 0}, {-1, 0}, {0, 1}, {0, -1}})
        {
            convex += side(o.first, o.second, 0) ? 0 : 1;
            occ += (side(o.first, o.second, 1) ? 1.0f : 0.0f) + (side(o.first * 2, o.second * 2, 1) ? 0.55f : 0.0f);
        }
        for (const auto& o : {std::pair<int, int>{1, 1}, {-1, 1}, {1, -1}, {-1, -1}}) { occ += side(o.first, o.second, 1) ? 0.7f : 0.0f; }
        color *= 1.0f + 0.13f * std::min(convex, 2);
        float open = 1.0f - 0.68f * clamp01(occ / 5.6f);
        if (_top)
        {
            int walls = 0;
            for (const auto& o : {std::pair<int, int>{5, 0}, {-5, 0}, {0, 5}, {0, -5}, {10, 0}, {-10, 0}, {0, 10}, {0, -10}}) { walls += solid(_x + o.first, _y + 5, _z + o.second) ? 1 : 0; }
            open *= 1.0f - 0.05f * walls;
        }

        float power = m.emissive;
        if (m.kind == MAT_LAVA)
        {
            // 冷えた殻と光る割れ目
            const float n = valueNoise(_x * 0.085f, 0.0f, _z * 0.085f, mPlan.seed) * 0.65f + valueNoise(_x * 0.23f, 3.0f, _z * 0.23f, mPlan.seed) * 0.35f;
            const float k = std::floor(clamp01(n * 1.5f - 0.22f) * 6.0f) / 6.0f;
            const Vec3 crust(0.10f, 0.022f, 0.012f), hot(1.0f, 0.26f, 0.03f), white(1.0f, 0.72f, 0.22f);
            color = k < 0.5f ? lerp(crust, hot, k * 2.0f) : lerp(hot, white, k * 2.0f - 1.0f);
            power *= 0.12f + 1.15f * k * k;
            power *= 0.5f;
        }
        else if (m.kind == MAT_CRYSTAL) { power *= 0.5f + 0.4f * r; }
        else if (m.kind == MAT_RUNE) { power *= 0.55f; }
        else if (m.kind == MAT_PORTAL)
        {
            // 階段の奥の光。その土地の色で、下ほど明るい
            for (const PointLight& l : mWorld.lights)
            {
                if (static_cast<int>(l.pos.x) / T == _x / T && static_cast<int>(l.pos.z) / T == _z / T) { color = l.color * (1.0f / std::max(l.color.x, std::max(l.color.y, l.color.z))); break; }
            }
            power = lerp(2.6f, 0.15f, clamp01(_y / 8.0f));
        }
        if (ground) { power *= 0.35f; } // 上に立つものが見えるよう、光る目地は抑える
        if (stairs(_x, _z) && _y < GROUND - 1) { open *= lerp(0.05f, 0.95f, _y / static_cast<float>(GROUND)); } // 下の段ほど暗く

        Vec3 glow = color * (power * 0.55f);
        if (_top && !ground)
        {
            // 灯りの笠は、上から見ても光って見えるようにする
            for (int below = 1; below <= 3; ++below)
            {
                const Mat lamp = mGrid.get(_x, _y - below, _z);
                const VoxelMaterial& flame = mWorld.palette.get(lamp);
                if (lamp != 0 && flame.kind == MAT_PLAIN && flame.emissive > 1.0f) { glow += mColor[lamp] * 0.55f; break; }
            }
        }

        const Vec3 p = _top ? Vec3(_x + 0.5f, _y + 1.05f, _z + 0.5f) : Vec3(_x + 0.5f, _y + 0.5f, _z + 1.05f);
        const Vec3 lit = m.kind == MAT_LAVA ? Vec3() : color * light(p, _top ? Vec3(0, 1, 0) : Vec3(0, 0, 1), open);
        return {lit, glow};
    }

    /// @brief 水面の波の筋にあたるか
    bool ripple(int _x, int _z) const
    {
        const float wave = valueNoise(_x * 0.13f, 1.0f, _z * 0.30f, mPlan.seed + 71) * 0.6f + valueNoise(_x * 0.31f, 2.0f, _z * 0.62f, mPlan.seed + 72) * 0.4f;
        return std::fabs(wave - 0.5f) < 0.028f;
    }

    Lit shadeWater(int _x, const Seen& _s) const
    {
        int bed = _s.y - 1;
        while (bed > 0 && !solid(_x, bed, _s.z)) { --bed; }
        const Lit under = solid(_x, bed, _s.z) ? shadeVoxel(_x, bed, _s.z, true) : Lit{};
        const Vec3 tint = mWorld.waterTint;
        const float depth = (_s.y - bed) * 1.4f;
        const Vec3 clear(std::exp((tint.x - 1.0f) * depth * 0.17f), std::exp((tint.y - 1.0f) * depth * 0.17f), std::exp((tint.z - 1.0f) * depth * 0.17f));
        const Vec3 around = light(Vec3(_x + 0.5f, _s.y + 1.0f, _s.z + 0.5f), Vec3(0, 1, 0), 1.0f);
        Vec3 color = under.color * clear + tint * around * (Vec3(1.0f, 1.0f, 1.0f) - clear) * 0.55f + mAir.skyTop * 0.05f;

        // 波の筋と、岸の泡
        if (ripple(_x, _s.z)) { color += (tint * 0.5f + Vec3(0.10f, 0.10f, 0.10f)) * around * 0.55f; }
        bool shore = false;
        for (const auto& o : {std::pair<int, int>{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) { shore = shore || solid(_x + o.first, _s.y, _s.z + o.second); }
        if (shore && rand01(_x, 5, _s.z, mPlan.seed) > 0.35f) { color = lerp(color, (around + Vec3(0.03f, 0.03f, 0.03f)) * Vec3(0.85f, 0.95f, 1.0f), 0.45f); }
        return {color, under.glow * clear * 0.8f};
    }

    /// @brief 明るさをそろえ、歩けない所を沈めて、画素にする
    TileSheet develop(const std::vector<Lit>& _lit) const
    {
        double total = 0.0;
        int count = 0;
        for (int x = 1; x < W; x += 3)
        {
            for (int r = 1; r < ROWS; r += 5)
            {
                const Seen& s = mSeen[at(x, r)];
                if (s.face == Seen::TOP && s.y < GROUND && walk(x, s.z)) { total += std::sqrt(luma(_lit[at(x, r)].color)); ++count; }
            }
        }
        const float mean = count > 0 ? static_cast<float>(total / count) : 0.3f;
        // どの土地でも見やすい明るさへ寄せつつ、昼の森は明るく、炉心や夜の底は暗く残す
        const float raw = std::max(0.0004f, mean * mean), target = TileLighting::FLOOR * std::pow(raw * mAir.exposure / TileLighting::RAW, 0.3f), exposure = target / raw;

        TileSheet sheet;
        sheet.pixels.assign(static_cast<size_t>(TileSheet::SIZE) * TileSheet::SIZE, 0xFF000000U);
        parallelFor(ROWS, [&](int r) {
            for (int x = 0; x < W; ++x)
            {
                const Vec3 c = finish(x, r, _lit[at(x, r)], exposure, target);
                // 画素ごとの計算を減らすため、縁の明るさは4段階だけにする
                const std::array<uint32_t, 4> tones = {pixel(c), pixel(c * 0.94f), pixel(c * 1.22f), pixel(c * 0.68f)};
                // 石や段差の境目に線を入れる。左上からの光で、左と上を明るく、右と下を暗くする
                const bool left = joined(x, r, -1, 0), right = joined(x, r, 1, 0), up = joined(x, r, 0, -1), down = joined(x, r, 0, 1);
                const bool lastRow = mSeen[at(x, r)].face != Seen::TOP || r + 1 >= ROWS || mSeen[at(x, r + 1)].z != mSeen[at(x, r)].z;
                for (int k = 0; k < ROW_PX; ++k)
                {
                    uint32_t* line = sheet.pixels.data() + static_cast<size_t>(r * ROW_PX + k) * TileSheet::SIZE + x * TileSheet::VOXEL_PX;
                    for (int i = 0; i < TileSheet::VOXEL_PX; ++i)
                    {
                        const bool onRight = i == TileSheet::VOXEL_PX - 1, onDown = k == ROW_PX - 1;
                        size_t tone = (onRight || (onDown && lastRow)) ? 1 : 0;
                        if ((i == 0 && !left) || (k == 0 && !up)) { tone = 2; }
                        if ((onRight && !right) || (onDown && !down)) { tone = 3; }
                        line[i] = tones[tone];
                    }
                }
            }
        });
        return sheet;
    }

    /// @brief となりの点が、同じ素材でひと続きの面か
    bool joined(int _x, int _row, int _dx, int _dr) const
    {
        const int nx = _x + _dx, nr = _row + _dr;
        if (nx < 0 || nr < 0 || nx >= W || nr >= ROWS) { return true; }
        const Seen &a = mSeen[at(_x, _row)], &b = mSeen[at(nx, nr)];
        if (a.face != b.face) { return false; }
        if (a.face == Seen::NOTHING || a.face == Seen::WATER) { return true; }
        const bool plane = a.face == Seen::TOP ? a.y == b.y : a.z == b.z;
        if (!plane) { return false; }
        // 草や雪の細かい色むらには、線を引かない
        const Vec3 d = mShade[mGrid.raw(_x, a.y, a.z)] - mShade[mGrid.raw(nx, b.y, b.z)];
        return std::max(std::fabs(d.x), std::max(std::fabs(d.y), std::fabs(d.z))) < 0.13f;
    }

    Vec3 finish(int _x, int _row, const Lit& _lit, float _exposure, float _target) const
    {
        const Seen& s = mSeen[at(_x, _row)];
        Vec3 c = _lit.color * _exposure, glow = _lit.glow;
        const float l = luma(c);
        c = lerp(c, Vec3(l, l, l), 0.05f);
        if (l > _target) { c *= std::pow(_target / l, 0.55f); } // 灯りのそばだけが飛ばないよう、明るい所をなだらかにする
        if (!walk(_x, s.z))
        {
            // 床から離れるほど暗くして、歩ける所を目立たせる
            const float keep = lerp(1.0f, 0.22f, smoothstepf(2.0f, 44.0f, mAway[col(_x, s.z)])) * (s.face == Seen::FRONT ? 0.85f : 0.52f);
            c *= keep;
            glow *= 0.35f + 0.65f * keep;
            const auto floorAt = [&](int _dx, int _dr) {
                const int nx = _x + _dx, nr = _row + _dr;
                return nx >= 0 && nr >= 0 && nx < W && nr < ROWS && mSeen[at(nx, nr)].face == Seen::TOP && walk(nx, mSeen[at(nx, nr)].z);
            };
            if (floorAt(1, 0) || floorAt(-1, 0) || floorAt(0, 1) || floorAt(0, -1)) { c *= 0.30f; glow *= 0.30f; }
        }
        return c + glow;
    }

    uint32_t pixel(const Vec3& _color) const
    {
        const Vec3 c = tonemap(_color * mAir.tint);
        const auto channel = [this](float v) { return static_cast<uint32_t>(mGamma[static_cast<size_t>(clamp01(v) * (mGamma.size() - 1))]); };
        return 0xFF000000U | channel(c.x) << 16 | channel(c.y) << 8 | channel(c.z);
    }
};
} // namespace

TileLighting::TileLighting(const DungeonPlan& _plan, const VoxelWorld& _world)
{
    int count = 0;
    for (int z = 2; z < W; z += 5)
    {
        for (int x = 2; x < W; x += 5)
        {
            const Mat m = _plan.cell[z / T][x / T] >= CELL_TYPE::FLOOR ? _world.grid.raw(x, GROUND - 1, z) : 0;
            if (m != 0) { floorColor += srgbToLinear(_world.palette.get(m).rgb); ++count; }
        }
    }
    floorColor *= 1.0f / std::max(1, count);
    for (size_t i = 0; i < _world.lights.size(); ++i)
    {
        const PointLight& l = _world.lights[i];
        for (int tz = 0; tz < N; ++tz)
        {
            for (int tx = 0; tx < N; ++tx)
            {
                const float dx = l.pos.x - (tx + 0.5f) * T, dz = l.pos.z - (tz + 0.5f) * T;
                if (std::sqrt(dx * dx + dz * dz) < l.radius + T * 0.71f) { lights[static_cast<size_t>(tz) * N + tx].push_back(static_cast<int>(i)); }
            }
        }
    }
}

namespace dungeon3d
{
TileSheet bakeTiles(const DungeonPlan& _plan, const VoxelWorld& _world)
{
    return Baker(_plan, _world).run();
}
} // namespace dungeon3d
