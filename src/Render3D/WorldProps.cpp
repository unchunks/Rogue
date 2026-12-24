#include "Render3D/WorldProps.h"

namespace
{
VoxelMaterial makeMat(uint32_t _rgb, float _emissive = 0.0f, float _gloss = 0.05f, float _reflect = 0.0f, float _grain = 0.08f, int _kind = MAT_PLAIN)
{
    VoxelMaterial m;
    m.rgb = _rgb; m.emissive = _emissive; m.gloss = _gloss; m.reflect = _reflect; m.grain = _grain; m.kind = _kind;
    return m;
}

struct Rng
{
    uint32_t s;
    float next() { s = hashU(s + 0x9E3779B9U); return static_cast<float>(s & 0xFFFFFFU) / 16777216.0f; }
    float range(float _a, float _b) { return lerp(_a, _b, next()); }
    int pick(int _n) { return std::min(_n - 1, static_cast<int>(next() * _n)); }
};

Mat clearFlame(VoxelWorld& _w, uint32_t _rgb, float _power)
{
    // 炎は光を遮らない素材にする。同じ色は使い回す
    for (int i = Palette::CLEAR_FIRST; i < 256; ++i)
    {
        const VoxelMaterial& m = _w.palette.get(i);
        if (m.rgb == _rgb && m.emissive == _power)
        {
            return static_cast<Mat>(i);
        }
    }
    return _w.palette.addClear(makeMat(_rgb, _power, 0.0f, 0.0f, 0.1f));
}

void leafBlob(VoxelWorld& _w, Vec3 _c, float _r, const Mat _mats[3], Mat _blossom, uint32_t _seed)
{
    const int x0 = static_cast<int>(_c.x - _r - 1), x1 = static_cast<int>(_c.x + _r + 1);
    const int y0 = static_cast<int>(_c.y - _r - 1), y1 = static_cast<int>(_c.y + _r + 1);
    const int z0 = static_cast<int>(_c.z - _r - 1), z1 = static_cast<int>(_c.z + _r + 1);
    for (int y = y0; y <= y1; ++y)
    {
        for (int z = z0; z <= z1; ++z)
        {
            for (int x = x0; x <= x1; ++x)
            {
                const float dx = (x + 0.5f - _c.x) / _r, dy = (y + 0.5f - _c.y) / (_r * 0.74f), dz = (z + 0.5f - _c.z) / _r;
                const float d = dx * dx + dy * dy + dz * dz;
                // 房状の葉: 小さな塊ごとに出入りさせる
                const float tuft = rand01(x / 3, y / 2, z / 3, _seed) * 0.34f + rand01(x, y, z, _seed) * 0.16f;
                if (d + tuft > 1.12f)
                {
                    continue;
                }
                const float shade = dy * 0.5f + 0.5f + (rand01(x / 2, y / 2, z / 2, _seed + 5) - 0.5f) * 0.55f;
                Mat m = shade > 0.72f ? _mats[2] : shade > 0.34f ? _mats[1] : _mats[0];
                if (_blossom != 0 && d > 0.6f && rand01(x / 2, y / 2, z / 2, _seed + 9) > 0.80f)
                {
                    m = _blossom;
                }
                _w.grid.setIfEmpty(x, y, z, m);
            }
        }
    }
}
} // namespace

namespace props
{
void tree(VoxelWorld& _w, Vec3 _base, float _height, float _radius, uint32_t _seed, const LeafStyle& _style)
{
    Rng rng{_seed};
    const Mat bark = _w.palette.add(makeMat(_style.bark)), barkDark = _w.palette.add(makeMat(_style.barkDark));
    const Mat leaves[3] = {
        _w.palette.add(makeMat(_style.dark, _style.glow * 0.3f, 0.05f, 0, 0.12f, MAT_LEAF)),
        _w.palette.add(makeMat(_style.mid, _style.glow * 0.6f, 0.05f, 0, 0.12f, MAT_LEAF)),
        _w.palette.add(makeMat(_style.light, _style.glow, 0.05f, 0, 0.12f, MAT_LEAF))};
    const Mat blossom = _style.blossom != 0 ? _w.palette.add(makeMat(_style.blossom, 0.15f + _style.glow, 0.05f, 0, 0.08f, MAT_LEAF)) : static_cast<Mat>(0);
    const auto barkAt = [&](int x, int y, int z) { return rand01(x, y / 5, z, _seed) > 0.62f ? barkDark : bark; };

    const float trunk = std::max(1.6f, _radius * 0.20f);
    const Vec3 lean(rng.range(-0.12f, 0.12f) * _height, 0.0f, rng.range(-0.08f, 0.08f) * _height);
    const Vec3 fork = _base + Vec3(lean.x * 0.6f, _height * 0.52f, lean.z * 0.6f);
    _w.grid.limb(_base - Vec3(0, 2, 0), fork, trunk * 1.25f, trunk * 0.85f, barkAt);
    const int roots = 4 + rng.pick(3);
    for (int i = 0; i < roots; ++i)
    {
        const float a = (i + rng.next() * 0.6f) * 2.0f * PI_F / roots;
        const Vec3 tip = _base + Vec3(std::sin(a) * trunk * rng.range(2.4f, 3.6f), -1.5f, std::cos(a) * trunk * rng.range(2.4f, 3.6f));
        _w.grid.limb(_base + Vec3(0, trunk * 1.5f, 0), tip, trunk * 0.62f, 0.7f, barkAt);
    }
    const int branches = 4 + static_cast<int>(_radius / 5.0f);
    for (int i = 0; i < branches; ++i)
    {
        const float a = (i + rng.next() * 0.7f) * 2.0f * PI_F / branches;
        const float reach = _radius * rng.range(0.45f, 0.72f);
        const Vec3 tip = _base + lean + Vec3(std::sin(a) * reach, _height * rng.range(0.62f, 0.82f), std::cos(a) * reach);
        _w.grid.limb(fork - Vec3(0, rng.range(0.0f, _height * 0.12f), 0), tip, trunk * 0.55f, 0.8f, barkAt);
        leafBlob(_w, tip, _radius * rng.range(0.42f, 0.58f), leaves, blossom, _seed + i * 31U);
    }
    leafBlob(_w, _base + lean + Vec3(0, _height * 0.86f, 0), _radius * 0.62f, leaves, blossom, _seed + 777U);
}

void pine(VoxelWorld& _w, Vec3 _base, float _height, float _radius, uint32_t _seed, const LeafStyle& _style, bool _snow)
{
    const Mat bark = _w.palette.add(makeMat(_style.barkDark));
    const Mat dark = _w.palette.add(makeMat(_style.dark, 0, 0.05f, 0, 0.12f, MAT_LEAF)), mid = _w.palette.add(makeMat(_style.mid, 0, 0.05f, 0, 0.12f, MAT_LEAF));
    const Mat snow = _w.palette.add(makeMat(0xEAF4FF, 0, 0.35f, 0, 0.03f));
    const int h = static_cast<int>(_height);
    _w.grid.limb(_base - Vec3(0, 2, 0), _base + Vec3(0, _height * 0.7f, 0), std::max(1.2f, _radius * 0.16f), 0.8f, [&](int, int, int) { return bark; });
    for (int y = static_cast<int>(_height * 0.16f); y < h; ++y)
    {
        const float t = static_cast<float>(y) / _height;
        const float tier = std::fmod(t * 5.0f, 1.0f); // 段ごとに広がる枝
        const float r = _radius * (1.04f - t) * (1.0f - tier * 0.45f);
        for (int z = static_cast<int>(-r - 1); z <= r + 1; ++z)
        {
            for (int x = static_cast<int>(-r - 1); x <= r + 1; ++x)
            {
                const float d = std::sqrt(static_cast<float>(x * x + z * z)) + rand01(x / 2, y, z / 2, _seed) * _radius * 0.24f;
                if (d < r)
                {
                    const Mat m = _snow && tier < 0.32f && d > r * 0.35f ? snow : (tier < 0.4f ? mid : dark);
                    _w.grid.setIfEmpty(static_cast<int>(_base.x) + x, static_cast<int>(_base.y) + y, static_cast<int>(_base.z) + z, m);
                }
            }
        }
    }
}

void bush(VoxelWorld& _w, Vec3 _base, float _radius, uint32_t _seed, const LeafStyle& _style)
{
    const Mat leaves[3] = {_w.palette.add(makeMat(_style.dark, 0, 0.05f, 0, 0.12f, MAT_LEAF)), _w.palette.add(makeMat(_style.mid, 0, 0.05f, 0, 0.12f, MAT_LEAF)),
        _w.palette.add(makeMat(_style.light, 0, 0.05f, 0, 0.12f, MAT_LEAF))};
    const Mat blossom = _style.blossom != 0 ? _w.palette.add(makeMat(_style.blossom, 0.15f, 0.05f, 0, 0.08f, MAT_LEAF)) : static_cast<Mat>(0);
    leafBlob(_w, _base + Vec3(0, _radius * 0.35f, 0), _radius, leaves, blossom, _seed);
}

void mushroom(VoxelWorld& _w, Vec3 _base, float _height, float _radius, uint32_t _cap, float _glow, uint32_t _seed)
{
    const Mat stem = _w.palette.add(makeMat(0xD8CDB4, _glow * 0.12f)), cap = _w.palette.add(makeMat(_cap, _glow, 0.3f, 0, 0.1f, _glow > 0.5f ? MAT_CRYSTAL : MAT_PLAIN));
    const Mat spot = _w.palette.add(makeMat(0xF4F8FF, _glow * 0.8f)), gill = _w.palette.add(makeMat(0xF0D8B8, _glow * 1.2f));
    Rng rng{_seed};
    const Vec3 top = _base + Vec3(rng.range(-0.15f, 0.15f) * _height, _height, rng.range(-0.15f, 0.15f) * _height);
    _w.grid.limb(_base - Vec3(0, 1, 0), top, _radius * 0.26f + 0.5f, _radius * 0.17f + 0.4f, [&](int, int, int) { return stem; });
    const int r = static_cast<int>(_radius) + 1;
    for (int y = -1; y <= r; ++y)
    {
        for (int z = -r; z <= r; ++z)
        {
            for (int x = -r; x <= r; ++x)
            {
                const float d2 = static_cast<float>(x * x + z * z) / (_radius * _radius) + static_cast<float>(y * y) / (_radius * _radius * 0.42f);
                if (d2 > 1.0f || (y < 0 && d2 > 0.75f))
                {
                    continue;
                }
                const bool dotted = d2 > 0.5f && y > 0 && rand01((x + 40) / 2, y / 2, (z + 40) / 2, _seed) > 0.83f;
                _w.grid.set(static_cast<int>(top.x) + x, static_cast<int>(top.y) + y, static_cast<int>(top.z) + z, y < 0 ? gill : dotted ? spot : cap);
            }
        }
    }
}

void crystals(VoxelWorld& _w, Vec3 _base, float _size, uint32_t _color, float _glow, int _count, uint32_t _seed)
{
    const Mat body = _w.palette.add(makeMat(_color, _glow, 0.85f, 0.12f, 0.12f, MAT_CRYSTAL));
    const Mat core = _w.palette.add(makeMat(0xF4FCFF, _glow * 0.9f, 0.85f, 0.12f, 0.05f, MAT_CRYSTAL));
    Rng rng{_seed};
    for (int i = 0; i < _count; ++i)
    {
        const float a = (i + rng.next() * 0.7f) * 2.0f * PI_F / _count;
        const float tilt = i == 0 ? 0.08f : rng.range(0.25f, 0.62f);
        const float len = _size * (i == 0 ? 1.0f : rng.range(0.42f, 0.78f));
        const float r = std::max(0.9f, len * 0.17f);
        const Vec3 dir = normalize(Vec3(std::sin(a) * tilt, 1.0f, std::cos(a) * tilt));
        const Vec3 root = _base + Vec3(std::sin(a) * tilt * _size * 0.25f, -1.5f, std::cos(a) * tilt * _size * 0.25f);
        const Vec3 neck = root + dir * (len * 0.68f);
        const auto mat = [&](int x, int y, int z) { return rand01(x / 2, y / 3, z / 2, _seed + i) > 0.86f ? core : body; };
        _w.grid.limb(root, neck, r * 0.85f, r, mat);
        _w.grid.limb(neck, root + dir * len, r, 0.4f, mat);
    }
}

void grassTuft(VoxelWorld& _w, int _x, int _y, int _z, uint32_t _color, uint32_t _seed)
{
    const Mat m = _w.palette.add(makeMat(_color, 0, 0.05f, 0, 0.16f, MAT_LEAF));
    const int n = 2 + static_cast<int>(hash3(_x, _y, _z, _seed) % 4);
    for (int i = 0; i < n; ++i)
    {
        const int x = _x + static_cast<int>(hash3(i, _x, _z, _seed) % 4) - 1, z = _z + static_cast<int>(hash3(i, _z, _x, _seed + 1) % 4) - 1;
        const int h = 1 + static_cast<int>(hash3(x, i, z, _seed + 2) % 3);
        for (int y = 0; y < h; ++y)
        {
            _w.grid.setIfEmpty(x, _y + y, z, m);
        }
    }
}

void flower(VoxelWorld& _w, int _x, int _y, int _z, uint32_t _petal, uint32_t _seed)
{
    const Mat stem = _w.palette.add(makeMat(0x4C9440, 0, 0.05f, 0, 0.1f, MAT_LEAF)), petal = _w.palette.add(makeMat(_petal, 0.12f, 0.05f, 0, 0.05f, MAT_LEAF));
    const Mat heart = _w.palette.add(makeMat(0xFFE27A, 0.3f));
    const int h = 2 + static_cast<int>(hash3(_x, 1, _z, _seed) % 2);
    for (int y = 0; y < h; ++y)
    {
        _w.grid.setIfEmpty(_x, _y + y, _z, stem);
    }
    _w.grid.setIfEmpty(_x, _y + h, _z, heart);
    for (const auto& o : {std::pair<int, int>{1, 0}, {-1, 0}, {0, 1}, {0, -1}})
    {
        _w.grid.setIfEmpty(_x + o.first, _y + h, _z + o.second, petal);
    }
}

void rock(VoxelWorld& _w, Vec3 _base, float _radius, uint32_t _color, uint32_t _seed)
{
    const Mat m = _w.palette.add(makeMat(_color));
    _w.grid.ellipsoid(_base + Vec3(0, _radius * 0.25f, 0), Vec3(_radius, _radius * 0.75f, _radius * 0.9f), m, 0.45f, _seed);
}

void wallTorch(VoxelWorld& _w, int _x, int _y, int _z, const Vec3& _light, uint32_t _flame)
{
    const Mat iron = _w.palette.add(makeMat(0x3A3642, 0, 0.6f)), wood = _w.palette.add(makeMat(0x6B4A2E));
    const Mat flame = clearFlame(_w, _flame, 7.0f), hot = clearFlame(_w, 0xFFE9A8, 9.0f);
    VoxelGrid& g = _w.grid;
    g.box(_x - 1, _y - 2, _z, _x + 1, _y - 1, _z, iron);
    g.box(_x, _y - 2, _z + 1, _x, _y + 1, _z + 1, wood);
    g.box(_x - 1, _y + 2, _z + 1, _x + 1, _y + 2, _z + 2, iron);
    g.box(_x - 1, _y + 3, _z + 1, _x + 1, _y + 4, _z + 2, flame);
    g.box(_x, _y + 3, _z + 1, _x, _y + 4, _z + 1, hot);
    g.set(_x, _y + 5, _z + 1, flame);
    g.set(_x, _y + 6, _z + 1, flame);
    const Vec3 at(_x + 0.5f, _y + 5.5f, _z + 5.0f);
    _w.lights.push_back({at, _light, 84.0f, 1.0f});
    _w.emitters.push_back({AmbientEmitter::FLAME, Vec3(_x + 0.5f, _y + 5.0f, _z + 2.0f), Vec3(0.9f, 0.4f, 0.7f), srgbToLinear(_flame), 7.0f, 0.0f});
}

void standingLantern(VoxelWorld& _w, int _x, int _y, int _z, int _height, const Vec3& _light, uint32_t _glass)
{
    const Mat iron = _w.palette.add(makeMat(0x3A3642, 0, 0.6f)), stone = _w.palette.add(makeMat(0x7C8494));
    const Mat glass = clearFlame(_w, _glass, 6.0f);
    VoxelGrid& g = _w.grid;
    g.box(_x - 1, _y, _z - 1, _x + 1, _y, _z + 1, stone);
    g.box(_x, _y + 1, _z, _x, _y + _height, _z, iron);
    const int t = _y + _height + 1;
    g.box(_x - 1, t, _z - 1, _x + 1, t, _z + 1, iron);
    g.box(_x - 1, t + 1, _z - 1, _x + 1, t + 3, _z + 1, glass);
    g.box(_x - 2, t + 4, _z - 2, _x + 2, t + 4, _z + 2, iron);
    g.set(_x, t + 5, _z, iron);
    _w.lights.push_back({Vec3(_x + 0.5f, t + 2.5f, _z + 0.5f), _light, 74.0f, 0.35f});
}

void hangingLantern(VoxelWorld& _w, int _x, int _yTop, int _z, int _drop, const Vec3& _light, uint32_t _glass)
{
    const Mat iron = _w.palette.add(makeMat(0x3A3642, 0, 0.6f));
    const Mat glass = clearFlame(_w, _glass, 6.0f);
    VoxelGrid& g = _w.grid;
    const int b = _yTop - _drop;
    for (int y = b + 5; y <= _yTop; ++y)
    {
        g.setIfEmpty(_x, y, _z, iron);
    }
    g.box(_x - 1, b + 4, _z - 1, _x + 1, b + 4, _z + 1, iron);
    g.box(_x - 1, b + 1, _z - 1, _x + 1, b + 3, _z + 1, glass);
    g.box(_x - 1, b, _z - 1, _x + 1, b, _z + 1, iron);
    _w.lights.push_back({Vec3(_x + 0.5f, b + 2.0f, _z + 0.5f), _light, 74.0f, 0.35f});
}

void brazier(VoxelWorld& _w, int _x, int _y, int _z, const Vec3& _light, uint32_t _flame)
{
    const Mat iron = _w.palette.add(makeMat(0x3A3642, 0, 0.6f)), coal = _w.palette.add(makeMat(0xFF5A1C, 2.5f));
    const Mat flame = clearFlame(_w, _flame, 7.0f), hot = clearFlame(_w, 0xFFE9A8, 9.0f);
    VoxelGrid& g = _w.grid;
    g.box(_x - 1, _y, _z - 1, _x + 1, _y + 4, _z + 1, iron);
    g.box(_x - 3, _y + 5, _z - 3, _x + 3, _y + 6, _z + 3, iron);
    g.box(_x - 2, _y + 6, _z - 2, _x + 2, _y + 6, _z + 2, coal);
    g.box(_x - 1, _y + 7, _z - 1, _x + 1, _y + 9, _z + 1, flame);
    g.box(_x, _y + 7, _z, _x, _y + 11, _z, hot);
    _w.lights.push_back({Vec3(_x + 0.5f, _y + 11.0f, _z + 0.5f), _light, 92.0f, 1.0f});
    _w.emitters.push_back({AmbientEmitter::FLAME, Vec3(_x + 0.5f, _y + 9.0f, _z + 0.5f), Vec3(1.8f, 0.6f, 1.8f), srgbToLinear(_flame), 14.0f, 0.0f});
}

void palm(VoxelWorld& _w, Vec3 _base, float _height, float _radius, uint32_t _seed)
{
    const Mat bark = _w.palette.add(makeMat(0xA07848)), ring = _w.palette.add(makeMat(0x7C5A34)), nut = _w.palette.add(makeMat(0x6A4424));
    const Mat leaf[2] = {_w.palette.add(makeMat(0x4E8E3A, 0, 0.2f, 0, 0.12f, MAT_LEAF)), _w.palette.add(makeMat(0x7CB84A, 0, 0.2f, 0, 0.12f, MAT_LEAF))};
    Rng rng{_seed};
    const float lean = rng.range(-0.30f, 0.30f), side = rng.range(-0.2f, 0.2f);
    Vec3 at = _base - Vec3(0, 1, 0);
    for (int i = 0; i < 6; ++i) // 少しずつ曲がる幹
    {
        const float t = (i + 1) / 6.0f;
        const Vec3 next = _base + Vec3(lean * _height * t * t, _height * t, side * _height * t * t);
        _w.grid.limb(at, next, 2.0f - t * 0.6f, 1.9f - t * 0.6f, [&](int, int y, int) { return y % 3 == 0 ? ring : bark; });
        at = next;
    }
    const int fronds = 8;
    for (int i = 0; i < fronds; ++i)
    {
        const float a = (i + rng.next() * 0.5f) * 2.0f * PI_F / fronds;
        const Vec3 dir(std::sin(a), 0, std::cos(a)), across(dir.z, 0, -dir.x);
        for (float t = 0.0f; t < 1.0f; t += 0.5f / _radius)
        {
            const Vec3 c = at + dir * (_radius * t) + Vec3(0, _radius * (0.34f * std::sin(t * PI_F * 0.8f) - 0.62f * t * t), 0);
            const float half = 2.3f * std::sin(clamp01(t * 0.9f + 0.1f) * PI_F);
            for (float s = -half; s <= half; s += 0.7f)
            {
                const Vec3 p = c + across * s - Vec3(0, std::fabs(s) * 0.45f, 0);
                _w.grid.setIfEmpty(static_cast<int>(std::floor(p.x)), static_cast<int>(std::floor(p.y)), static_cast<int>(std::floor(p.z)), leaf[std::fabs(s) < 0.6f || t > 0.8f ? 1 : 0]);
            }
        }
    }
    for (int i = 0; i < 3; ++i) { const float a = i * 2.1f; _w.grid.limb(at + Vec3(std::sin(a) * 1.8f, -1.6f, std::cos(a) * 1.8f), at + Vec3(std::sin(a) * 1.8f, -2.0f, std::cos(a) * 1.8f), 1.1f, 1.1f, [&](int, int, int) { return nut; }); }
}

void cactus(VoxelWorld& _w, Vec3 _base, float _height, uint32_t _seed)
{
    const Mat body = _w.palette.add(makeMat(0x4E8A54)), rib = _w.palette.add(makeMat(0x3A6E46)), bloom = _w.palette.add(makeMat(0xFF7AA0, 0.3f));
    Rng rng{_seed};
    const auto mat = [&](int x, int, int z) { return (x + z) % 3 == 0 ? rib : body; };
    const float r = 1.9f + _height * 0.03f;
    _w.grid.limb(_base - Vec3(0, 1, 0), _base + Vec3(0, _height, 0), r, r * 0.9f, mat);
    for (const float s : {-1.0f, 1.0f})
    {
        const float y = _height * rng.range(0.35f, 0.60f), up = _height * rng.range(0.25f, 0.42f);
        const Vec3 elbow = _base + Vec3(s * (r + 3.0f), y, 0);
        _w.grid.limb(_base + Vec3(0, y, 0), elbow, r * 0.62f, r * 0.62f, mat);
        _w.grid.limb(elbow, elbow + Vec3(0, up, 0), r * 0.66f, r * 0.58f, mat);
        if (rng.next() > 0.4f) { _w.grid.box(static_cast<int>(elbow.x), static_cast<int>(elbow.y + up + r * 0.6f), static_cast<int>(elbow.z), static_cast<int>(elbow.x) + 1, static_cast<int>(elbow.y + up + r * 0.6f) + 1, static_cast<int>(elbow.z) + 1, bloom); }
    }
}

void deadTree(VoxelWorld& _w, Vec3 _base, float _height, uint32_t _bark, uint32_t _star, uint32_t _seed)
{
    const Mat bark = _w.palette.add(makeMat(_bark, 0, 0.3f)), star = _w.palette.add(makeMat(_star, 4.2f, 0, 0, 0.05f, MAT_CRYSTAL));
    Rng rng{_seed};
    const auto mat = [&](int, int, int) { return bark; };
    const Vec3 fork = _base + Vec3(rng.range(-2, 2), _height * 0.45f, rng.range(-2, 2));
    _w.grid.limb(_base - Vec3(0, 1, 0), fork, 2.2f, 1.6f, mat);
    const int arms = 4 + rng.pick(2);
    for (int i = 0; i < arms; ++i)
    {
        const float a = (i + rng.next() * 0.6f) * 2.0f * PI_F / arms, reach = _height * rng.range(0.24f, 0.40f);
        const Vec3 mid = fork + Vec3(std::sin(a) * reach, _height * rng.range(0.16f, 0.30f), std::cos(a) * reach);
        _w.grid.limb(fork, mid, 1.3f, 0.9f, mat);
        for (int k = 0; k < 2; ++k)
        {
            const float b = a + (k == 0 ? -0.7f : 0.7f);
            const Vec3 tip = mid + Vec3(std::sin(b) * reach * 0.6f, _height * rng.range(0.10f, 0.28f), std::cos(b) * reach * 0.6f);
            _w.grid.limb(mid, tip, 0.8f, 0.5f, mat);
            if (rng.next() > 0.35f) { _w.grid.set(static_cast<int>(tip.x), static_cast<int>(tip.y) + 1, static_cast<int>(tip.z), star); }
        }
    }
}

void obelisk(VoxelWorld& _w, int _x, int _y, int _z, int _height, uint32_t _stone, uint32_t _glyph)
{
    const Mat stone = _w.palette.add(makeMat(_stone)), gold = _w.palette.add(makeMat(0xF0C050, 0.4f, 0.9f)), glyph = _w.palette.add(makeMat(_glyph, 1.8f, 0.4f, 0, 0.05f, MAT_RUNE));
    _w.grid.box(_x - 4, _y - 1, _z - 4, _x + 4, _y + 1, _z + 4, stone);
    for (int y = 2; y < _height; ++y)
    {
        const int cap = _height - 1 - y, r = cap < 3 ? cap : 3 - (y * 2) / _height;
        for (int z = -r; z <= r; ++z)
        {
            for (int x = -r; x <= r; ++x)
            {
                const bool mark = z == r && cap >= 4 && std::abs(x) <= 1 && y % 4 != 0 && rand01(x, y / 2, _x, _height) > 0.45f;
                _w.grid.set(_x + x, _y + y, _z + z, cap < 3 ? gold : mark ? glyph : stone);
            }
        }
    }
}

void gear(VoxelWorld& _w, int _x, int _y, int _z, float _radius, bool _flat, uint32_t _color, uint32_t _seed)
{
    const Mat body = _w.palette.add(makeMat(_color, 0.0f, 0.85f, 0.1f)), hub = _w.palette.add(makeMat(0xF4D080, 0.15f, 0.9f, 0.1f));
    const int r = static_cast<int>(_radius) + 2, teeth = std::max(8, static_cast<int>(_radius * 1.3f));
    const float turn = static_cast<float>(_seed % 64) * 0.1f;
    for (int v = -r; v <= r; ++v)
    {
        for (int u = -r; u <= r; ++u)
        {
            const float d = std::sqrt(static_cast<float>(u * u + v * v)), a = std::atan2(static_cast<float>(v), static_cast<float>(u)) + turn;
            const bool rim = d < _radius + (std::sin(a * teeth) > 0.0f ? 1.6f : 0.0f) && d > _radius * 0.72f;
            const bool spoke = d <= _radius * 0.8f && std::fabs(std::remainder(a, PI_F * 0.4f)) * d < 1.0f, center = d < _radius * 0.26f + 0.6f;
            if (!rim && !spoke && !center) { continue; }
            for (int k = 0; k < (center ? 3 : 2); ++k)
            {
                if (_flat) { _w.grid.set(_x + u, _y + k, _z + v, center ? hub : body); }
                else { _w.grid.set(_x + u, _y + v, _z + k, center ? hub : body); }
            }
        }
    }
}

void wallClock(VoxelWorld& _w, int _x, int _y, int _z, float _radius, uint32_t _seed)
{
    const Mat face = _w.palette.add(makeMat(0xFFE8B4, 1.5f, 0.3f)), rim = _w.palette.add(makeMat(0xD8A040, 0.05f, 0.9f, 0.1f)), ink = _w.palette.add(makeMat(0x2A1C1C));
    const int r = static_cast<int>(_radius) + 1;
    const float hour = static_cast<float>(_seed % 12) * PI_F / 6.0f, minute = static_cast<float>((_seed >> 4) % 12) * PI_F / 6.0f; // どの時計もちがう時刻で止まっている
    const auto hand = [](float u, float v, float a, float len) { const float t = u * std::sin(a) + v * std::cos(a); return t > -0.5f && t < len && std::fabs(u * std::cos(a) - v * std::sin(a)) < 0.62f; };
    for (int v = -r; v <= r; ++v)
    {
        for (int u = -r; u <= r; ++u)
        {
            const float d = std::sqrt(static_cast<float>(u * u + v * v)), a = std::atan2(static_cast<float>(u), static_cast<float>(v));
            if (d > _radius + 0.5f) { continue; }
            const bool edge = d > _radius - 1.0f, tick = d > _radius - 2.4f && std::fabs(std::remainder(a, PI_F / 2.0f)) * d < 0.6f;
            const float fu = static_cast<float>(u), fv = static_cast<float>(v);
            _w.grid.set(_x + u, _y + v, _z, edge ? rim : tick || hand(fu, fv, hour, _radius * 0.45f) || hand(fu, fv, minute, _radius * 0.72f) ? ink : face);
            if (edge) { _w.grid.set(_x + u, _y + v, _z + 1, rim); }
        }
    }
}

void banner(VoxelWorld& _w, int _x, int _yTop, int _z, int _width, int _length, uint32_t _cloth, uint32_t _emblem)
{
    const Mat cloth = _w.palette.add(makeMat(_cloth, 0, 0.05f, 0, 0.14f)), trim = _w.palette.add(makeMat(_emblem, 0.1f, 0.4f)), wood = _w.palette.add(makeMat(0x6B4A2E));
    const int half = _width / 2;
    _w.grid.box(_x - half - 1, _yTop + 1, _z, _x + half + 1, _yTop + 1, _z, wood);
    for (int y = 0; y < _length; ++y)
    {
        for (int x = -half; x <= half; ++x)
        {
            if (y > _length - 1 - (half - std::abs(x))) // 下端は山形に切る
            {
                continue;
            }
            const int cy = y - _length / 3;
            const bool star = std::abs(x) + std::abs(cy) <= 2 || (x == 0 && std::abs(cy) <= 3) || (cy == 0 && std::abs(x) <= 3);
            const bool edge = std::abs(x) == half;
            _w.grid.set(_x + x, _yTop - y, _z, star || edge ? trim : cloth);
        }
    }
}

void statue(VoxelWorld& _w, int _x, int _y, int _z, uint32_t _stone, uint32_t _eye)
{
    const Mat stone = _w.palette.add(makeMat(_stone)), eye = _w.palette.add(makeMat(_eye, 3.5f));
    const Vec3 o(_x + 0.5f, static_cast<float>(_y), _z + 0.5f);
    VoxelGrid& g = _w.grid;
    const auto s = [&](int, int, int) { return stone; };
    g.box(_x - 4, _y, _z - 3, _x + 4, _y + 2, _z + 3, stone);
    g.limb(o + Vec3(0, 3, 0), o + Vec3(0, 9, 0), 3.6f, 2.4f, s);           // 外套
    g.ellipsoid(o + Vec3(0, 12.2f, 0.4f), Vec3(2.9f, 2.9f, 2.7f), stone);  // 仮面
    for (const float k : {-1.0f, 1.0f})
    {
        g.limb(o + Vec3(1.8f * k, 14.4f, 0), o + Vec3(3.4f * k, 16.6f, 0), 0.9f, 0.7f, s);
        g.limb(o + Vec3(3.4f * k, 16.6f, 0), o + Vec3(2.6f * k, 19.0f, 0), 0.7f, 0.5f, s);
        g.set(static_cast<int>(o.x + 1.2f * k), _y + 12, _z + 3, eye);
    }
    g.box(_x, _y + 3, _z + 3, _x, _y + 9, _z + 3, stone);                  // 剣
}

void pot(VoxelWorld& _w, int _x, int _y, int _z, float _r, uint32_t _color)
{
    const Mat clay = _w.palette.add(makeMat(_color, 0, 0.35f)), dark = _w.palette.add(makeMat(0x2A2028)), band = _w.palette.add(makeMat(0xE8D8B0));
    const Vec3 c(_x + 0.5f, _y + _r, _z + 0.5f);
    _w.grid.ellipsoid(c, Vec3(_r, _r * 1.05f, _r), clay);
    const int top = static_cast<int>(_y + _r * 2.0f);
    const int n = static_cast<int>(_r * 0.6f);
    for (int z = -n - 1; z <= n + 1; ++z)
    {
        for (int x = -n - 1; x <= n + 1; ++x)
        {
            if (x * x + z * z <= (n + 1) * (n + 1))
            {
                _w.grid.set(_x + x, top, _z + z, x * x + z * z < n * n ? dark : clay);
            }
        }
    }
    for (int i = 0; i < 48; ++i)
    {
        const float a = i * 2.0f * PI_F / 48.0f;
        const int x = static_cast<int>(std::floor(c.x + std::sin(a) * (_r - 0.4f))), z = static_cast<int>(std::floor(c.z + std::cos(a) * (_r - 0.4f)));
        if (_w.grid.get(x, static_cast<int>(c.y), z) == clay)
        {
            _w.grid.set(x, static_cast<int>(c.y), z, band);
        }
    }
}

void crate(VoxelWorld& _w, int _x, int _y, int _z, int _size, uint32_t _color)
{
    const Mat wood = _w.palette.add(makeMat(_color, 0, 0.05f, 0, 0.14f)), frame = _w.palette.add(makeMat(0x4A3220));
    for (int y = 0; y < _size; ++y)
    {
        for (int z = 0; z < _size; ++z)
        {
            for (int x = 0; x < _size; ++x)
            {
                const int edges = (x == 0 || x == _size - 1) + (y == 0 || y == _size - 1) + (z == 0 || z == _size - 1);
                _w.grid.set(_x + x, _y + y, _z + z, edges >= 2 || (edges == 1 && (x == y || y == z || x == z)) ? frame : wood);
            }
        }
    }
}

void bookshelf(VoxelWorld& _w, int _x, int _y, int _z, int _width, int _height, uint32_t _seed)
{
    const Mat wood = _w.palette.add(makeMat(0x5C4028)), dark = _w.palette.add(makeMat(0x2A1C14));
    const Mat books[5] = {_w.palette.add(makeMat(0xA83A32)), _w.palette.add(makeMat(0x2E6A8C)), _w.palette.add(makeMat(0xC89A3C)), _w.palette.add(makeMat(0x4A7A46)), _w.palette.add(makeMat(0x7A4A8C))};
    _w.grid.box(_x, _y, _z, _x + _width - 1, _y + _height - 1, _z + 3, wood);
    for (int y = 1; y < _height - 1; ++y)
    {
        for (int x = 1; x < _width - 1; ++x)
        {
            if (y % 5 == 0)
            {
                continue;
            }
            const uint32_t h = hash3(x, y / 5, 0, _seed);
            const bool book = y % 5 < 3 + static_cast<int>(h % 2) && h % 11 != 0;
            _w.grid.set(_x + x, _y + y, _z + 3, 0);
            _w.grid.set(_x + x, _y + y, _z + 2, book ? books[(h >> 8) % 5] : dark);
        }
    }
}

void hangingVine(VoxelWorld& _w, int _x, int _yTop, int _z, int _length, uint32_t _color, uint32_t _seed)
{
    const Mat a = _w.palette.add(makeMat(_color, 0, 0.05f, 0, 0.18f, MAT_LEAF));
    int x = _x;
    for (int i = 0; i < _length; ++i)
    {
        const uint32_t h = hash3(_x, i, _z, _seed);
        _w.grid.setIfEmpty(x, _yTop - i, _z, a);
        if (h % 3 == 0)
        {
            _w.grid.setIfEmpty(x + ((h >> 4) % 2 == 0 ? 1 : -1), _yTop - i, _z, a);
        }
        if (h % 7 == 0)
        {
            x += (h >> 6) % 2 == 0 ? 1 : -1;
        }
    }
}

void waterfall(VoxelWorld& _w, int _x, int _yTop, int _yBottom, int _z, int _width, uint32_t _color, float _glow)
{
    Mat fall = 0;
    for (int i = Palette::CLEAR_FIRST; i < 256 && fall == 0; ++i)
    {
        const VoxelMaterial& m = _w.palette.get(i);
        if (m.rgb == _color && m.kind == MAT_FALL)
        {
            fall = static_cast<Mat>(i);
        }
    }
    if (fall == 0)
    {
        fall = _w.palette.addClear(makeMat(_color, _glow, 0.6f, 0.0f, 0.05f, MAT_FALL));
    }
    for (int x = 0; x < _width; ++x)
    {
        const int bulge = (x > 0 && x < _width - 1) ? 1 : 0;
        for (int y = _yBottom; y <= _yTop; ++y)
        {
            for (int d = 0; d <= bulge; ++d)
            {
                _w.grid.set(_x + x, y, _z + d, fall);
            }
        }
        for (int d = 1; d < 7; ++d) // 落ち口の手前の流れ
        {
            _w.grid.set(_x + x, _yTop, _z - d, fall);
        }
    }
    _w.emitters.push_back({AmbientEmitter::SPLASH, Vec3(_x + _width * 0.5f, _yBottom + 1.0f, _z + 2.0f), Vec3(_width * 0.5f, 0.5f, 1.5f), Vec3(0.8f, 0.92f, 1.0f), 26.0f, 0.0f});
    _w.emitters.push_back({AmbientEmitter::MIST, Vec3(_x + _width * 0.5f, _yBottom + 3.0f, _z + 4.0f), Vec3(_width * 0.7f, 1.5f, 3.0f), Vec3(0.7f, 0.85f, 1.0f), 5.0f, 0.0f});
}
} // namespace props
