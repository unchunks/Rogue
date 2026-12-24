#include "GenerateDungeon/Tile.h"

Tile::Tile( int x, int y, CELL_TYPE tileType )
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

CELL_TYPE Tile::getType() const
{
    return mType;
}

SDL_Rect Tile::getBox() const
{
    return mBox;
}
