#include "Render3D/Voxel.h"

#include <atomic>

Palette& Palette::Models(int _page)
{
    static std::array<Palette, MODEL_PAGES> pages = {
        Palette(MODEL_FIRST, MODEL_LAST), Palette(MODEL_FIRST, MODEL_LAST), Palette(MODEL_FIRST, MODEL_LAST), Palette(MODEL_FIRST, MODEL_LAST)};
    return pages[static_cast<size_t>(_page)];
}

int& Palette::CurrentPage()
{
    static int page = 0;
    return page;
}

int Palette::ModelCount()
{
    int total = 0;
    for (int i = 0; i < MODEL_PAGES; ++i)
    {
        total += Models(i).count();
    }
    return total;
}

namespace
{
bool sameMaterial(const VoxelMaterial& _a, const VoxelMaterial& _b)
{
    return _a.rgb == _b.rgb && _a.emissive == _b.emissive && _a.gloss == _b.gloss &&
           _a.reflect == _b.reflect && _a.grain == _b.grain && _a.kind == _b.kind;
}

float colorDistance(uint32_t _a, uint32_t _b)
{
    const float dr = static_cast<float>((_a >> 16) & 255) - static_cast<float>((_b >> 16) & 255);
    const float dg = static_cast<float>((_a >> 8) & 255) - static_cast<float>((_b >> 8) & 255);
    const float db = static_cast<float>(_a & 255) - static_cast<float>(_b & 255);
    return dr * dr + dg * dg + db * db;
}
} // namespace

Mat Palette::add(const VoxelMaterial& _mat)
{
    for (int i = mFirst; i < mNext; ++i)
    {
        if (sameMaterial(mMats[i], _mat))
        {
            return static_cast<Mat>(i);
        }
    }
    if (mNext <= mLast)
    {
        mMats[mNext] = _mat;
        return static_cast<Mat>(mNext++);
    }
    return nearest(_mat); // 満杯のときは最も近い色で代用する
}

Mat Palette::nearest(const VoxelMaterial& _mat) const
{
    int best = mFirst;
    float bestDist = 1e9f;
    for (int i = mFirst; i < mNext; ++i)
    {
        const float dist = colorDistance(mMats[i].rgb, _mat.rgb) + ((mMats[i].emissive > 0.0f) != (_mat.emissive > 0.0f) ? 60000.0f : 0.0f);
        if (dist < bestDist)
        {
            bestDist = dist;
            best = i;
        }
    }
    return static_cast<Mat>(best);
}

Mat Palette::addClear(const VoxelMaterial& _mat)
{
    for (int i = CLEAR_FIRST; i < mNextClear; ++i)
    {
        const VoxelMaterial& m = mMats[i];
        if (m.rgb == _mat.rgb && m.emissive == _mat.emissive && m.kind == _mat.kind)
        {
            return static_cast<Mat>(i);
        }
    }
    if (mNextClear > 255)
    {
        return 255;
    }
    mMats[mNextClear] = _mat;
    return static_cast<Mat>(mNextClear++);
}

Mat modelMat(uint32_t _rgb, float _emissive, float _gloss, int _kind)
{
    VoxelMaterial mat;
    mat.rgb = _rgb;
    mat.emissive = _emissive;
    mat.gloss = _gloss;
    mat.grain = 0.05f;
    mat.kind = _kind;
    return Palette::Models(Palette::CurrentPage()).add(mat);
}

Vec3 srgbToLinear(uint32_t _rgb)
{
    const auto conv = [](uint32_t c) { return std::pow(static_cast<float>(c) / 255.0f, 2.2f); };
    return {conv((_rgb >> 16) & 255), conv((_rgb >> 8) & 255), conv(_rgb & 255)};
}

void VoxelGrid::box(int _x0, int _y0, int _z0, int _x1, int _y1, int _z1, Mat _m)
{
    for (int y = std::max(0, _y0); y <= std::min(mH - 1, _y1); ++y)
    {
        for (int z = std::max(0, _z0); z <= std::min(mD - 1, _z1); ++z)
        {
            for (int x = std::max(0, _x0); x <= std::min(mW - 1, _x1); ++x)
            {
                mData[index(x, y, z)] = _m;
            }
        }
    }
}

void VoxelGrid::ellipsoid(Vec3 _c, Vec3 _r, Mat _m, float _rough, uint32_t _seed)
{
    const int x0 = static_cast<int>(std::floor(_c.x - _r.x)), x1 = static_cast<int>(std::ceil(_c.x + _r.x));
    const int y0 = static_cast<int>(std::floor(_c.y - _r.y)), y1 = static_cast<int>(std::ceil(_c.y + _r.y));
    const int z0 = static_cast<int>(std::floor(_c.z - _r.z)), z1 = static_cast<int>(std::ceil(_c.z + _r.z));
    for (int y = y0; y <= y1; ++y)
    {
        for (int z = z0; z <= z1; ++z)
        {
            for (int x = x0; x <= x1; ++x)
            {
                const float dx = (x + 0.5f - _c.x) / _r.x;
                const float dy = (y + 0.5f - _c.y) / _r.y;
                const float dz = (z + 0.5f - _c.z) / _r.z;
                float d = dx * dx + dy * dy + dz * dz;
                if (_rough > 0.0f)
                {
                    d += (rand01(x, y, z, _seed) - 0.5f) * _rough;
                }
                if (d <= 1.0f)
                {
                    set(x, y, z, _m);
                }
            }
        }
    }
}

void VoxelGrid::limb(Vec3 _a, Vec3 _b, float _ra, float _rb, const std::function<Mat(int, int, int)>& _mat)
{
    const Vec3 ab = _b - _a;
    const float len2 = std::max(1e-4f, dot(ab, ab));
    const float rm = std::max(_ra, _rb) + 1.0f;
    const int x0 = static_cast<int>(std::floor(std::min(_a.x, _b.x) - rm)), x1 = static_cast<int>(std::ceil(std::max(_a.x, _b.x) + rm));
    const int y0 = static_cast<int>(std::floor(std::min(_a.y, _b.y) - rm)), y1 = static_cast<int>(std::ceil(std::max(_a.y, _b.y) + rm));
    const int z0 = static_cast<int>(std::floor(std::min(_a.z, _b.z) - rm)), z1 = static_cast<int>(std::ceil(std::max(_a.z, _b.z) + rm));
    for (int y = y0; y <= y1; ++y)
    {
        for (int z = z0; z <= z1; ++z)
        {
            for (int x = x0; x <= x1; ++x)
            {
                const Vec3 p(x + 0.5f, y + 0.5f, z + 0.5f);
                const float t = clamp01(dot(p - _a, ab) / len2);
                const Vec3 q = _a + ab * t;
                const float r = lerp(_ra, _rb, t);
                const Vec3 diff = p - q;
                if (dot(diff, diff) <= r * r)
                {
                    const Mat m = _mat(x, y, z);
                    if (m != 0)
                    {
                        set(x, y, z, m);
                    }
                }
            }
        }
    }
}

void VoxelWorld::touch()
{
    static std::atomic<uint64_t> counter{0};
    revision = ++counter;
}
