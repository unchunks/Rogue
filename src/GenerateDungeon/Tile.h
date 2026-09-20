#pragma once

#include <SDL.h>

#include "Enum.h"
#include "Const.h"
#include "LTexture.h"
#include "../Functions/RectUtils.h"

//タイルクラス
class Tile
{
    public:
		//座標とタイプを初期化
		Tile( int x, int y, CELL_TYPE tileType );

		//タイルを表示
		void render( SDL_Rect& camera );

		//タイプを取得
		CELL_TYPE getType();

		//Rectの衝突判定
		SDL_Rect getBox();

		// 時の救助隊仕様: フォグオブウォー
		void setExplored() { mExplored = true; }
		void setVisible(bool _visible) { mVisible = _visible; }
		bool isExplored() const { return mExplored; }
		bool isVisible() const { return mVisible; }

    private:
		//タイルの属性
		SDL_Rect mBox;

		//タイルのタイプ
		CELL_TYPE mType;

		// 時の救助隊仕様: フォグオブウォー
		bool mExplored;
		bool mVisible;
};