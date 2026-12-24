#include "Render3D/VoxelModel.h"

namespace
{
struct FaceAxes
{
    int n[3];
    int u[3];
    int v[3];
};

// 0:+x 1:-x 2:+y 3:-y 4:+z 5:-z （シェーダーの法線表と同じ並び。u×v = n）
constexpr FaceAxes FACES[6] = {
    {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}},
    {{-1, 0, 0}, {0, 0, 1}, {0, 1, 0}},
    {{0, 1, 0}, {0, 0, 1}, {1, 0, 0}},
    {{0, -1, 0}, {1, 0, 0}, {0, 0, 1}},
    {{0, 0, 1}, {1, 0, 0}, {0, 1, 0}},
    {{0, 0, -1}, {0, 1, 0}, {1, 0, 0}},
};
} // namespace

void meshModelGrid(const VoxelGrid& _grid, int _ox, int _oy, int _oz, std::vector<ModelVertex>& _out)
{
    const int dims[3] = {_grid.w(), _grid.h(), _grid.d()};

    for (int face = 0; face < 6; ++face)
    {
        const FaceAxes& f = FACES[face];
        const int na = f.n[0] != 0 ? 0 : (f.n[1] != 0 ? 1 : 2);
        const int ua = f.u[0] != 0 ? 0 : (f.u[1] != 0 ? 1 : 2);
        const int va = f.v[0] != 0 ? 0 : (f.v[1] != 0 ? 1 : 2);
        const int nu = dims[ua];
        const int nv = dims[va];
        std::vector<uint16_t> mask(static_cast<size_t>(nu) * nv);

        for (int s = 0; s < dims[na]; ++s)
        {
            bool any = false;
            for (int v = 0; v < nv; ++v)
            {
                for (int u = 0; u < nu; ++u)
                {
                    int p[3];
                    p[na] = s; p[ua] = u; p[va] = v;
                    uint16_t key = 0;
                    const Mat m = _grid.raw(p[0], p[1], p[2]);
                    if (m != 0)
                    {
                        const int q[3] = {p[0] + f.n[0], p[1] + f.n[1], p[2] + f.n[2]};
                        if (_grid.get(q[0], q[1], q[2]) == 0)
                        {
                            // 面の前にある8近傍の詰まり具合から、くぼみの暗さを決める
                            int occ = 0;
                            for (int dv = -1; dv <= 1; ++dv)
                            {
                                for (int du = -1; du <= 1; ++du)
                                {
                                    int r[3] = {q[0], q[1], q[2]};
                                    r[ua] += du; r[va] += dv;
                                    occ += _grid.get(r[0], r[1], r[2]) != 0 ? 1 : 0;
                                }
                            }
                            key = static_cast<uint16_t>(m | (std::min(occ, 7) << 8));
                            any = true;
                        }
                    }
                    mask[static_cast<size_t>(v) * nu + u] = key;
                }
            }
            if (!any)
            {
                continue;
            }
            for (int v = 0; v < nv; ++v)
            {
                for (int u = 0; u < nu;)
                {
                    const uint16_t key = mask[static_cast<size_t>(v) * nu + u];
                    if (key == 0)
                    {
                        ++u;
                        continue;
                    }
                    int w = 1;
                    while (u + w < nu && mask[static_cast<size_t>(v) * nu + u + w] == key)
                    {
                        ++w;
                    }
                    int h = 1;
                    for (; v + h < nv; ++h)
                    {
                        bool same = true;
                        for (int k = 0; k < w && same; ++k)
                        {
                            same = mask[static_cast<size_t>(v + h) * nu + u + k] == key;
                        }
                        if (!same)
                        {
                            break;
                        }
                    }
                    for (int k = 0; k < h; ++k)
                    {
                        std::fill_n(mask.begin() + static_cast<size_t>(v + k) * nu + u, w, static_cast<uint16_t>(0));
                    }

                    const int plane = s + ((f.n[na] > 0) ? 1 : 0);
                    const int cu[4] = {u, u + w, u + w, u};
                    const int cv[4] = {v, v, v + h, v + h};
                    for (int c = 0; c < 4; ++c)
                    {
                        int p[3];
                        p[na] = plane; p[ua] = cu[c]; p[va] = cv[c];
                        ModelVertex vert{};
                        vert.x = static_cast<int16_t>(p[0] + _ox);
                        vert.y = static_cast<int16_t>(p[1] + _oy);
                        vert.z = static_cast<int16_t>(p[2] + _oz);
                        vert.normal = static_cast<uint8_t>(face);
                        vert.mat = static_cast<uint8_t>(key & 255);
                        vert.ao = static_cast<uint8_t>(key >> 8);
                        vert.corner = static_cast<uint8_t>(c);
                        _out.push_back(vert);
                    }
                    u += w;
                }
            }
        }
    }
}

ModelBuilder::ModelBuilder(std::string _name, float _voxelSize)
    : mModel(std::make_shared<VoxelModel>())
    , mGrid(SIZE, SIZE, SIZE)
{
    mModel->name = std::move(_name);
    mModel->voxelSize = _voxelSize;
    mModel->palettePage = Palette::CurrentPage();
}

ModelBuilder& ModelBuilder::part(PartRole _role, Vec3 _pivot, float _phase)
{
    flushPart();
    mPart = ModelPart();
    mPart.role = _role;
    mPart.pivot = _pivot;
    mPart.phase = _phase;
    mHasPart = true;
    return *this;
}

// モデル座標（足元中央が原点）→ 作業用格子の添字
int ModelBuilder::toIndex(float _v, float _origin) const
{
    return static_cast<int>(std::floor(_v / mModel->voxelSize + _origin));
}

ModelBuilder& ModelBuilder::fill(Vec3 _min, Vec3 _max, const std::function<int(Vec3)>& _fn)
{
    return paint(_min, _max, [&_fn](Vec3 _p, Mat) { return _fn(_p); });
}

ModelBuilder& ModelBuilder::paint(Vec3 _min, Vec3 _max, const std::function<int(Vec3, Mat)>& _fn)
{
    const float half = SIZE * 0.5f;
    const float s = mModel->voxelSize;
    const int x0 = std::max(0, toIndex(_min.x, half)), x1 = std::min(SIZE - 1, toIndex(_max.x, half));
    const int y0 = std::max(0, toIndex(_min.y, 8.0f)), y1 = std::min(SIZE - 1, toIndex(_max.y, 8.0f));
    const int z0 = std::max(0, toIndex(_min.z, half)), z1 = std::min(SIZE - 1, toIndex(_max.z, half));
    for (int y = y0; y <= y1; ++y)
    {
        for (int z = z0; z <= z1; ++z)
        {
            for (int x = x0; x <= x1; ++x)
            {
                const Vec3 p((x + 0.5f - half) * s, (y + 0.5f - 8.0f) * s, (z + 0.5f - half) * s);
                const int m = _fn(p, mGrid.raw(x, y, z));
                if (m > 0)
                {
                    mGrid.set(x, y, z, static_cast<Mat>(m));
                }
                else if (m < 0)
                {
                    mGrid.set(x, y, z, 0);
                }
            }
        }
    }
    return *this;
}

ModelBuilder& ModelBuilder::ellipsoid(Vec3 _c, Vec3 _r, Mat _m)
{
    return fill(_c - _r, _c + _r, [&](Vec3 p) {
        const Vec3 d((p.x - _c.x) / _r.x, (p.y - _c.y) / _r.y, (p.z - _c.z) / _r.z);
        return dot(d, d) <= 1.0f ? static_cast<int>(_m) : 0;
    });
}

ModelBuilder& ModelBuilder::carve(Vec3 _c, Vec3 _r)
{
    return fill(_c - _r, _c + _r, [&](Vec3 p) {
        const Vec3 d((p.x - _c.x) / _r.x, (p.y - _c.y) / _r.y, (p.z - _c.z) / _r.z);
        return dot(d, d) <= 1.0f ? -1 : 0;
    });
}

ModelBuilder& ModelBuilder::box(Vec3 _min, Vec3 _max, Mat _m)
{
    return fill(_min, _max, [&](Vec3 p) {
        return (p.x >= _min.x && p.x <= _max.x && p.y >= _min.y && p.y <= _max.y && p.z >= _min.z && p.z <= _max.z)
            ? static_cast<int>(_m) : 0;
    });
}

ModelBuilder& ModelBuilder::limb(Vec3 _a, Vec3 _b, float _ra, float _rb, Mat _m)
{
    const float rm = std::max(_ra, _rb);
    const Vec3 lo(std::min(_a.x, _b.x) - rm, std::min(_a.y, _b.y) - rm, std::min(_a.z, _b.z) - rm);
    const Vec3 hi(std::max(_a.x, _b.x) + rm, std::max(_a.y, _b.y) + rm, std::max(_a.z, _b.z) + rm);
    const Vec3 ab = _b - _a;
    const float len2 = std::max(1e-4f, dot(ab, ab));
    return fill(lo, hi, [&](Vec3 p) {
        const float t = clamp01(dot(p - _a, ab) / len2);
        const Vec3 diff = p - (_a + ab * t);
        const float r = lerp(_ra, _rb, t);
        return dot(diff, diff) <= r * r ? static_cast<int>(_m) : 0;
    });
}

void ModelBuilder::flushPart()
{
    if (!mHasPart)
    {
        return;
    }

    // 使っている範囲だけを切り出してメッシュ化する
    int lo[3] = {SIZE, SIZE, SIZE};
    int hi[3] = {-1, -1, -1};
    for (int y = 0; y < SIZE; ++y)
    {
        for (int z = 0; z < SIZE; ++z)
        {
            for (int x = 0; x < SIZE; ++x)
            {
                if (mGrid.raw(x, y, z) != 0)
                {
                    lo[0] = std::min(lo[0], x); hi[0] = std::max(hi[0], x);
                    lo[1] = std::min(lo[1], y); hi[1] = std::max(hi[1], y);
                    lo[2] = std::min(lo[2], z); hi[2] = std::max(hi[2], z);
                }
            }
        }
    }
    mHasPart = false;
    if (hi[0] < 0)
    {
        return;
    }

    VoxelGrid cut(hi[0] - lo[0] + 1, hi[1] - lo[1] + 1, hi[2] - lo[2] + 1);
    for (int y = 0; y < cut.h(); ++y)
    {
        for (int z = 0; z < cut.d(); ++z)
        {
            for (int x = 0; x < cut.w(); ++x)
            {
                cut.set(x, y, z, mGrid.raw(x + lo[0], y + lo[1], z + lo[2]));
            }
        }
    }

    const float s = mModel->voxelSize;
    const int half = SIZE / 2;
    const Vec3 pivot = mPart.pivot;
    std::array<Mat, 256> shared{};
    for (int i = 0; i < 256; ++i)
    {
        shared[i] = static_cast<Mat>(i);
    }
    if (mModel->palettePage != 0)
    {
        const Palette& page = Palette::Models(mModel->palettePage);
        for (int i = 0; i < page.count(); ++i)
        {
            shared[Palette::MODEL_FIRST + i] = Palette::Models().nearest(page.get(Palette::MODEL_FIRST + i));
        }
    }
    mPart.firstQuad = static_cast<int>(mModel->vertices.size() / 4);
    meshModelGrid(cut, lo[0] - half, lo[1] - 8, lo[2] - half, mModel->vertices);
    mPart.quadCount = static_cast<int>(mModel->vertices.size() / 4) - mPart.firstQuad;

    for (int y = 0; y < cut.h(); ++y)
    {
        for (int z = 0; z < cut.d(); ++z)
        {
            for (int x = 0; x < cut.w(); ++x)
            {
                const Mat m = cut.raw(x, y, z);
                if (m == 0)
                {
                    continue;
                }
                const bool open = !cut.get(x + 1, y, z) || !cut.get(x - 1, y, z) || !cut.get(x, y + 1, z) ||
                                  !cut.get(x, y - 1, z) || !cut.get(x, y, z + 1) || !cut.get(x, y, z - 1);
                if (open)
                {
                    const Vec3 p((x + lo[0] - half + 0.5f) * s, (y + lo[1] - 8 + 0.5f) * s, (z + lo[2] - half + 0.5f) * s);
                    mPart.surface.push_back({p - pivot, m, shared[m]});
                }
            }
        }
    }
    mModel->height = std::max(mModel->height, (hi[1] - 8 + 1) * s);
    mModel->parts.push_back(mPart);
    std::fill(mGrid.data().begin(), mGrid.data().end(), static_cast<Mat>(0));
}

std::shared_ptr<VoxelModel> ModelBuilder::build()
{
    flushPart();
    return mModel;
}
