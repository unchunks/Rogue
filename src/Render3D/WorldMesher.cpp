#include "Render3D/WorldMesher.h"

#include <atomic>
#include <cstddef>
#include <thread>

void parallelFor(int _count, const std::function<void(int)>& _fn)
{
    const int workers = std::clamp(static_cast<int>(std::thread::hardware_concurrency()) - 1, 1, 12);
    if (_count <= 1 || workers <= 1)
    {
        for (int i = 0; i < _count; ++i)
        {
            _fn(i);
        }
        return;
    }
    std::atomic<int> next{0};
    const auto run = [&]() {
        for (int i = next.fetch_add(1); i < _count; i = next.fetch_add(1))
        {
            _fn(i);
        }
    };
    std::vector<std::thread> threads;
    for (int i = 0; i < std::min(workers, _count) - 1; ++i)
    {
        threads.emplace_back(run);
    }
    run();
    for (auto& t : threads)
    {
        t.join();
    }
}

namespace
{
constexpr int CHUNK = 64;

struct Axes
{
    int n;    // 法線の軸
    int sign;
    int u;
    int v;
};
constexpr Axes AXES[6] = {{0, 1, 1, 2}, {0, -1, 2, 1}, {1, 1, 2, 0}, {1, -1, 0, 2}, {2, 1, 0, 1}, {2, -1, 1, 0}};

void meshChunk(const VoxelGrid& _g, int _cx, int _cz, std::vector<ModelVertex>& _out)
{
    const int lo[3] = {_cx * CHUNK, 0, _cz * CHUNK};
    const int size[3] = {std::min(CHUNK, _g.w() - lo[0]), _g.h(), std::min(CHUNK, _g.d() - lo[2])};
    const Mat* data = _g.data().data();
    const std::ptrdiff_t stride[3] = {1, static_cast<std::ptrdiff_t>(_g.w()) * _g.d(), _g.w()};
    const int dims[3] = {_g.w(), _g.h(), _g.d()};
    std::vector<uint8_t> mask;

    for (int face = 0; face < 6; ++face)
    {
        const Axes& a = AXES[face];
        const int nu = size[a.u];
        const int nv = size[a.v];
        mask.assign(static_cast<size_t>(nu) * nv, 0);
        for (int s = 0; s < size[a.n]; ++s)
        {
            const int gn = lo[a.n] + s;
            const int neighbor = gn + a.sign;
            const bool edge = neighbor < 0 || neighbor >= dims[a.n];
            if (edge && face == 3)
            {
                continue; // 底面は見えない
            }
            bool any = false;
            for (int v = 0; v < nv; ++v)
            {
                const Mat* p = data + stride[a.n] * gn + stride[a.v] * (lo[a.v] + v) + stride[a.u] * lo[a.u];
                uint8_t* m = mask.data() + static_cast<size_t>(v) * nu;
                for (int u = 0; u < nu; ++u, p += stride[a.u])
                {
                    const bool visible = *p != 0 && (edge || p[stride[a.n] * a.sign] == 0);
                    m[u] = visible ? 1 : 0;
                    any |= visible;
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
                    if (!mask[static_cast<size_t>(v) * nu + u])
                    {
                        ++u;
                        continue;
                    }
                    int w = 1;
                    while (u + w < nu && mask[static_cast<size_t>(v) * nu + u + w])
                    {
                        ++w;
                    }
                    int h = 1;
                    for (; v + h < nv; ++h)
                    {
                        const uint8_t* row = mask.data() + static_cast<size_t>(v + h) * nu + u;
                        if (std::find(row, row + w, 0) != row + w)
                        {
                            break;
                        }
                    }
                    for (int k = 0; k < h; ++k)
                    {
                        std::fill_n(mask.begin() + static_cast<std::ptrdiff_t>(v + k) * nu + u, w, static_cast<uint8_t>(0));
                    }
                    const int plane = gn + (a.sign > 0 ? 1 : 0);
                    const int cu[4] = {u, u + w, u + w, u};
                    const int cv[4] = {v, v, v + h, v + h};
                    for (int c = 0; c < 4; ++c)
                    {
                        int p[3];
                        p[a.n] = plane; p[a.u] = lo[a.u] + cu[c]; p[a.v] = lo[a.v] + cv[c];
                        ModelVertex vert{};
                        vert.x = static_cast<int16_t>(p[0]);
                        vert.y = static_cast<int16_t>(p[1]);
                        vert.z = static_cast<int16_t>(p[2]);
                        vert.normal = static_cast<uint8_t>(face);
                        vert.corner = static_cast<uint8_t>(c);
                        _out.push_back(vert);
                    }
                    u += w;
                }
            }
        }
    }
}
} // namespace

void meshWorld(const VoxelGrid& _grid, std::vector<ModelVertex>& _vertices, std::vector<WorldChunk>& _chunks)
{
    const int cw = (_grid.w() + CHUNK - 1) / CHUNK;
    const int cd = (_grid.d() + CHUNK - 1) / CHUNK;
    std::vector<std::vector<ModelVertex>> parts(static_cast<size_t>(cw) * cd);
    parallelFor(cw * cd, [&](int i) { meshChunk(_grid, i % cw, i / cw, parts[i]); });

    _vertices.clear();
    _chunks.clear();
    size_t total = 0;
    for (const auto& p : parts)
    {
        total += p.size();
    }
    _vertices.reserve(total);
    for (int i = 0; i < cw * cd; ++i)
    {
        if (parts[i].empty())
        {
            continue;
        }
        WorldChunk chunk;
        chunk.firstQuad = static_cast<int>(_vertices.size() / 4);
        chunk.quadCount = static_cast<int>(parts[i].size() / 4);
        chunk.lo = Vec3(static_cast<float>((i % cw) * CHUNK), 0.0f, static_cast<float>((i / cw) * CHUNK));
        chunk.hi = chunk.lo + Vec3(static_cast<float>(CHUNK), static_cast<float>(_grid.h()), static_cast<float>(CHUNK));
        _vertices.insert(_vertices.end(), parts[i].begin(), parts[i].end());
        _chunks.push_back(chunk);
    }
}
