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
    // =========================================================================
    // P4: アイテム多様化（セーブ互換のため末尾に追記）
    // =========================================================================
    ITEM_ORAN_BERRY,       // オレンのみ（HP 30回復）
    ITEM_SITRUS_BERRY,     // オボンのみ（HP 50%回復）
    ITEM_APPLE,            // リンゴ（おなか 50回復）
    ITEM_BIG_APPLE,        // おおきなリンゴ（おなか全回復）
    ITEM_REVIVER_SEED,     // ふっかつのタネ（倒れたとき自動復活）
    ITEM_BLAST_SEED,       // ばくれつのタネ（正面の敵に固定ダメージ）
    ITEM_QUICK_SEED,       // すばやさのタネ（10ターン2回行動）
    ITEM_WARP_ORB,         // ワープだま（ランダム位置へワープ）
    ITEM_SLUMBER_ORB,      // すいみんだま（部屋の敵を3ターン睡眠）
    ITEM_ESCAPE_ORB,       // あなぬけのだま（次のフロアへ/脱出）
    ITEM_PETRIFY_ORB,      // かなしばりだま（部屋の敵を足止め）
    ITEM_IRON_THORN,       // てつのトゲ（直線投擲・固定ダメージ・スタック）
    ITEM_POKE_COIN,        // ポケ（拾得時に直接ポケ獲得）
    ITEM_TYPE_NUMBER
};

// 時の救助隊仕様: 敵の種別（通常/ボス）
enum ENEMY_CLASS
{
    NORMAL,
    BOSS
};

// =========================================================================
// P3-3 / P3-4: わざ・特性システム列挙型（セーブ互換のため末尾に追記）
// =========================================================================
enum ABILITY_TYPE
{
    ABILITY_NONE = 0,
    ABILITY_STURDY,        // がんじょう: 1フロア1回、致死ダメージをHP1で耐える
    ABILITY_BLAZE,         // もうか: HP1/3未満でダメージ+50%
    ABILITY_SWIFT,         // すばやい: 確率で追加行動
    ABILITY_TOUGH_BODY,    // かたいからだ: 受けるダメージ20%軽減
    ABILITY_SNIPER,        // スナイパー: 急所率2倍＆会心ダメージ2.25倍
    ABILITY_ROUGH_SKIN,    // さめはだ: 隣接攻撃を受けると最大HPの1/8反撃
    ABILITY_POISON_POINT,  // どくのトゲ: 隣接攻撃を受けると30%で相手をどく状態
    ABILITY_STATIC,        // せいでんき: 隣接攻撃を受けると25%で相手をしびれ状態
    ABILITY_REGENERATOR,   // さいせいりょく: フロア移動・敵撃破時にHP15%回復
    ABILITY_VITAL_SPIRIT,  // やるき: ねむり状態を無効化
    ABILITY_IMMUNITY,      // めんえき: どく状態を無効化
    ABILITY_TECHNICIAN,    // テクニシャン: 威力倍率1.3以下のわざダメージ+30%
    ABILITY_TYPE_NUMBER
};

enum SKILL_ID
{
    SKILL_NONE = 0,
    SKILL_TACKLE,          // たいあたり: 前方1マス、高威力 + ノックバック
    SKILL_THUNDER_SHOCK,   // でんきショック: 直線4マス + しびれ
    SKILL_THUNDERBOLT,     // 10まんボルト: 周囲8マス全体攻撃
    SKILL_HEAL_PULSE,      // いやしのひかり: 自身HP回復
    SKILL_IRON_TAIL,       // アイアンテール: 前方1マス、高威力 + ノックバック
    SKILL_DRAGON_BREATH,   // りゅうのいぶき: 直線3マス + しびれ
    SKILL_FLAMETHROWER,    // かえんほうしゃ: 直線4マス貫通攻撃
    SKILL_HYDRO_PUMP,      // ハイドロポンプ: 直線5マス貫通 + ノックバック
    SKILL_GIGA_DRAIN,      // ギガドレイン: 前方1マス + 与ダメージ50%吸収
    SKILL_SLEEP_POWDER,    // ねむりごな: 周囲8マスの敵をねむり状態に
    SKILL_SLUDGE_BOMB,     // ヘドロばくだん: 直線4マス + どく状態
    SKILL_SLASH,           // きりさく: 前方1マス、必ず会心の一撃
    SKILL_FURY_SWIPES,     // みだれひっかき: 前方1マスに3連続攻撃
    SKILL_EARTHQUAKE,      // じしん: 周囲2マスの広範囲攻撃
    SKILL_ICE_BEAM,        // れいとうビーム: 直線5マス + 2ターン行動不能
    SKILL_AGILITY,         // こうそくいどう: 自身に4ターン倍速（2回行動）
    SKILL_DOUBLE_EDGE,     // すてみタックル: 前方1マス超威力（反動25%）
    SKILL_HEAL_BELL,       // いやしのすず: 味方全体HP30%回復＆状態異常回復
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

// =========================================================================
// P8: ダンジョンギミック列挙型
// =========================================================================
enum TRAP_TYPE
{
    TRAP_POISON = 0, // どくのワナ
    TRAP_SLEEP,      // ねむりのワナ
    TRAP_WARP,       // ワープのワナ
    TRAP_BLAST,      // ばくはのワナ
    TRAP_MONSTER,    // モンスターのワナ
    TRAP_TYPE_NUMBER
};

// =========================================================================
// P4: 状態異常種別
// =========================================================================
enum class STATUS_AILMENT
{
    NONE = 0,
    STUNNED,
    ASLEEP,
    PETRIFIED
};

// =========================================================================
// P2: パーティー・仲間ポケモン種別
// =========================================================================
enum PARTNER_SPECIES
{
    SPECIES_BULBASAUR = 0, // フシギダネ
    SPECIES_CHARMANDER,    // ヒトカゲ
    SPECIES_SQUIRTLE,      // ゼニガメ
    SPECIES_PIKACHU,       // ピカチュウ
    SPECIES_EEVEE,         // イーブイ
    PARTNER_SPECIES_COUNT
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
