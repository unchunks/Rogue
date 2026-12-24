#pragma once

#include <functional>
#include <vector>

#include "Render3D/VoxelModel.h"

struct WorldChunk
{
    int firstQuad = 0;
    int quadCount = 0;
    Vec3 lo;
    Vec3 hi;
};

/// @brief 世界全体を並列にメッシュ化する。色はシェーダーが3Dテクスチャから読むので、形だけで面をまとめる
void meshWorld(const VoxelGrid& _grid, std::vector<ModelVertex>& _vertices, std::vector<WorldChunk>& _chunks);

/// @brief [0,_count) を複数スレッドで分担する
void parallelFor(int _count, const std::function<void(int)>& _fn);
