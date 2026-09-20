#include "GenerateDungeon/Tile.h"

extern LTexture gTileTexture;
extern SDL_Rect gTileClips[ TOTAL_TILE_SPRITES ];
extern SDL_Renderer *gRenderer;

Tile::Tile( int x, int y, CELL_TYPE tileType )
    : mExplored(false), mVisible(false)
{
	//オフセットを取得する
    mBox.x = x;
    mBox.y = y;

	//コリジョンボックスを設定する
    mBox.w = TILE_W;
    mBox.h = TILE_H;

	//タイルの種類を取得する
    mType = tileType;
}

void Tile::render( SDL_Rect& camera )
{
	//タイルが画面上にある場合
    if( AinB( mBox, camera) )
    {
        // 時の救助隊仕様: フォグオブウォー
        if (!mExplored)
        {
            // 未探索のタイルは黒で表示
            SDL_SetRenderDrawColor(gRenderer, 0, 0, 0, 255);
            SDL_Rect rect = {mBox.x - camera.x, mBox.y - camera.y, TILE_W, TILE_H};
            SDL_RenderFillRect(gRenderer, &rect);
            return;
        }

        // タイルを表示
        gTileTexture.render( mBox.x - camera.x, mBox.y - camera.y, &gTileClips[ mType ] );

        // 探索済みだが現在見えないタイルは暗く表示
        if (!mVisible)
        {
            SDL_SetRenderDrawColor(gRenderer, 0, 0, 0, 128);
            SDL_Rect rect = {mBox.x - camera.x, mBox.y - camera.y, TILE_W, TILE_H};
            SDL_RenderFillRect(gRenderer, &rect);
        }
    }
}

CELL_TYPE Tile::getType()
{
    return mType;
}

SDL_Rect Tile::getBox()
{
    return mBox;
}
