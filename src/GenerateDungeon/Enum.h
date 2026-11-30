#pragma once

enum SCENE
{
    START,
    HOME,
    DUNGEON_MENU,
    DUNGEON_AREA_DIVIDE,
    DUNGEON_RRA,
    CONGRATULATIONS,
    GAME_OVER,
    SCENE_COUNT,
};

enum CELL_TYPE {
    NONE = 0,
//0辺床と接地（柱）
    PILLAR = 1,
//1辺床と接地
    WALL_LEFT = 2,
    WALL_RIGHT = 3,
    WALL_TOP = 4,
    WALL_BOTTOM = 5,
//2辺床と接地
    WALL_LEFT_TOP = 6,
    WALL_LEFT_BOTTOM = 7,
    WALL_RIGHT_TOP = 8,
    WALL_RIGHT_BOTTOM = 9,
    WALL_SIDE_LR = 10,
    WALL_SIDE_TB = 11,
//3辺床と接地
    WALL_END_LEFT = 12,
    WALL_END_RIGHT = 13,
    WALL_END_TOP = 14,
    WALL_END_BOTTOM = 15,
//4辺床と接地
    WALL_ALL = 16,
    FLOOR = 17,
    AISLE = 18,
    STEP = 19,

    CELL_NUM = 20
};

enum DIRECTION {
    LEFT,
    RIGHT,
    UP,
    DOWN,
    NO_DIRECTION
};

enum CHAR_CATEGORY {
    PLAYER,
    ENEMY
};

enum ENEMY_TYPE {
    DEKA,
    GURI,
    JELYF,
    YUMMY,
    CRYSTAL,
    GROSSPIDER,
    IRON,
    TATSU,
    BALL,
    ENEMY_TYPE_NUMBER
};

enum SEARCH_STATUS{
	SEARCH_NO_CHECK	= 0,    //未調査
	SEARCH_OPEN		= 1,    //調査中
	SEARCH_CLOSE	= 2,    //調査済
};

// 時の救助隊仕様: アイテム種別
enum ITEM_TYPE
{
    ITEM_HEAL_SMALL,
    ITEM_HEAL_MEDIUM,
    ITEM_HEAL_LARGE,
    ITEM_TYPE_NUMBER
};

// 時の救助隊仕様: 敵の種別（通常/ボス）
enum ENEMY_CLASS
{
    NORMAL,
    BOSS
};

// =========================================================================
// P3-3 / P3-4: わざ・特性システム列挙型
// =========================================================================
enum ABILITY_TYPE
{
    ABILITY_NONE = 0,
    ABILITY_STURDY,      // がんじょう: 1フロア1回、致死ダメージをHP1で耐える
    ABILITY_BLAZE,       // もうか: HP1/3未満でダメージ+50%
    ABILITY_SWIFT,       // すばやい: 確率で追加行動
    ABILITY_TOUGH_BODY,  // かたいからだ: 受けるダメージ20%軽減
    ABILITY_TYPE_NUMBER
};

enum SKILL_ID
{
    SKILL_NONE = 0,
    SKILL_TACKLE,        // たいあたり: 前方1マス、高威力 + ノックバック
    SKILL_THUNDER_SHOCK, // でんきショック: 直線4マス + しびれ
    SKILL_THUNDERBOLT,   // 10まんボルト: 周囲8マス全体攻撃
    SKILL_HEAL_PULSE,    // いやしのひかり: 自身HP回復
    SKILL_IRON_TAIL,     // アイアンテール: 前方1マス、高威力 + ノックバック
    SKILL_DRAGON_BREATH, // りゅうのいぶき: 直線3マス + しびれ
    SKILL_ID_NUMBER
};

// =========================================================================
// P5: メタプログレス（救助隊ランク）
// =========================================================================
enum RESCUE_RANK
{
    RANK_NORMAL = 0,
    RANK_BRONZE,
    RANK_SILVER,
    RANK_GOLD,
    RANK_PLATINUM,
    RANK_DIAMOND,
    RANK_MASTER,
    RANK_COUNT
};

class MAPCELL {
public:
	MAPCELL()
	:status(2), cost(0), SearchStatus(SEARCH_NO_CHECK), parent(NO_DIRECTION)
	{}
	int status;					// 2:壁 0:床 1:ルート -1:スタート位置 -2:ゴール位置
	int cost;                   // スタート地点からの移動距離
	SEARCH_STATUS SearchStatus;	// 0:未調査 1:オープン 2:クローズ
	DIRECTION parent;			// 親がある向き
};
