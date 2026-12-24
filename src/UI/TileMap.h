#pragma once

#include <SDL.h>

struct DungeonPlan;
struct VoxelWorld;

/// @brief クラシック2Dの床と壁。その階の3Dの地形から作ったタイル画像を、カメラに合わせて描く
class TileMap
{
public:
    TileMap() = default;
    ~TileMap() { reset(); }
    TileMap(const TileMap&) = delete;
    TileMap& operator=(const TileMap&) = delete;

    /// @brief 階が変わったときに呼ぶ。次に load するまで何も描かない
    void reset();
    bool isLoaded() const { return mLoaded; }
    void load(SDL_Renderer* _renderer, const DungeonPlan& _plan, const VoxelWorld& _world);
    void render(SDL_Renderer* _renderer, const SDL_Rect& _camera) const;

private:
    SDL_Texture* mSheet = nullptr;
    bool mLoaded = false;
};
