#include "UI/TileMap.h"

#include <algorithm>

#include "GenerateDungeon/Const.h"
#include "Render3D/Renderer3D.h"
#include "Render3D/TileBaker.h"

namespace
{
constexpr int ZOOM = TILE_W / TileSheet::TILE_PX; // タイル画像の1画素が、画面の何画素になるか
static_assert(TILE_W == TILE_H && TileSheet::TILE_PX * ZOOM == TILE_W && TileSheet::SIZE * ZOOM == LEVEL_WIDTH, "タイル画像の寸法がマスの寸法と合っていない");
} // namespace

void TileMap::reset()
{
    if (mSheet != nullptr)
    {
        SDL_DestroyTexture(mSheet);
        mSheet = nullptr;
    }
    mLoaded = false;
}

void TileMap::load(SDL_Renderer* _renderer, const DungeonPlan& _plan, const VoxelWorld& _world)
{
    reset();
    mLoaded = true; // 失敗しても、毎フレーム作り直そうとしない
    if (Renderer3D::Instance().isReady())
    {
        mSheet = SDL_CreateTexture(_renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, TileSheet::SIZE, TileSheet::SIZE);
        if (mSheet != nullptr && !Renderer3D::Instance().paintTiles(_plan, _world, mSheet))
        {
            SDL_DestroyTexture(mSheet);
            mSheet = nullptr;
        }
    }
    if (mSheet == nullptr)
    {
        const TileSheet sheet = dungeon3d::bakeTiles(_plan, _world);
        mSheet = SDL_CreateTexture(_renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, TileSheet::SIZE, TileSheet::SIZE);
        if (mSheet == nullptr || SDL_UpdateTexture(mSheet, nullptr, sheet.pixels.data(), TileSheet::SIZE * static_cast<int>(sizeof(uint32_t))) != 0)
        {
            SDL_Log("Failed to create tile map: %s", SDL_GetError());
            return;
        }
    }
    SDL_SetTextureBlendMode(mSheet, SDL_BLENDMODE_NONE);
    SDL_SetTextureScaleMode(mSheet, SDL_ScaleModeNearest);
}

void TileMap::render(SDL_Renderer* _renderer, const SDL_Rect& _camera) const
{
    SDL_SetRenderDrawColor(_renderer, 0, 0, 0, 255);
    SDL_RenderClear(_renderer);
    if (mSheet == nullptr)
    {
        return;
    }
    // 画面にかかる範囲だけを、画素の境目に合わせて切り出す
    const int left = std::max(0, _camera.x) / ZOOM, top = std::max(0, _camera.y) / ZOOM;
    const int right = std::min(TileSheet::SIZE, (_camera.x + _camera.w + ZOOM - 1) / ZOOM);
    const int bottom = std::min(TileSheet::SIZE, (_camera.y + _camera.h + ZOOM - 1) / ZOOM);
    if (left >= right || top >= bottom)
    {
        return;
    }
    const SDL_Rect from = {left, top, right - left, bottom - top};
    const SDL_Rect to = {left * ZOOM - _camera.x, top * ZOOM - _camera.y, from.w * ZOOM, from.h * ZOOM};
    SDL_RenderCopy(_renderer, mSheet, &from, &to);
}
