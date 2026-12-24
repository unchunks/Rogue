#pragma once

#include "Render3D/DungeonBuilder.h"
#include "Render3D/GLProgram.h"

/// @brief 2D用タイルのGPU版。TileBaker と同じ絵をシェーダーで描く
class TileShader
{
public:
    /// @brief シェーダーの変換を始める。2D表示を使わない人を待たせないよう、終わりは paint で待つ
    void start();
    /// @brief 1階ぶんを _texture（TileSheet::SIZE 四方）へ描く。3D側のコンテキストで呼ぶ。描けなければ false（TileBaker で作る）
    bool paint(const DungeonPlan& _plan, const VoxelWorld& _world, GLuint _texture);

private:
    Program mLight;     // 見えている面を探して照らす
    Program mMean;      // 床の明るさの平均
    Program mPaint;     // 仕上げ
    GLuint mVao = 0;
};
