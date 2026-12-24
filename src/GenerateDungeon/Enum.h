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
    // 夜の深い土地にすむ影
    SOOT,           // 煤だま
    KASA,           // 笠きのこ
    MASKLING,       // 面わらし
    SICKLE,         // 鎌虫
    WISP,           // 鬼火
    HUSK,           // うつろ鎧
    GAZER,          // のぞき眼
    SCORPION,       // 熔岩さそり
    RIME_HOUND,     // 氷柱狼
    ENEMY_NORMAL_NUMBER,
    // ボス（通常の抽選には出ない）
    BOSS_ANTLER = ENEMY_NORMAL_NUMBER, // 枯れ角の主
    BOSS_ANGLER,    // 霧の提灯魚
    BOSS_GOLEM,     // 石仮面の番人
    BOSS_FURNACE,   // 炉心の巨人
    BOSS_MOTH,      // 氷衣の女王
    BOSS_CLOCK,     // 大時計の主
    BOSS_YONAKA,    // ヨナカ
    ENEMY_TYPE_NUMBER
};

enum SEARCH_STATUS{
	SEARCH_NO_CHECK	= 0,    //未調査
	SEARCH_OPEN		= 1,    //調査中
	SEARCH_CLOSE	= 2,    //調査済
};

// 道具種別
enum ITEM_TYPE
{
    ITEM_HEAL_SMALL,        // 小さな薬瓶
    ITEM_HEAL_MEDIUM,       // 薬瓶
    ITEM_HEAL_LARGE,        // 大きな薬瓶
    // 以下、セーブ互換のため末尾に追記する
    ITEM_FIREFLY_BERRY,     // ほたる苺（HP 30回復）
    ITEM_AMBER_PLUM,        // こはく梅（HP 50%回復）
    ITEM_LAMP_OIL,          // 灯り油（油 50回復）
    ITEM_FINE_LAMP_OIL,     // 上灯り油（油を満たす）
    ITEM_LIFE_EMBER,        // 命の火種（倒れたとき自動復活）
    ITEM_FIRECRACKER,       // かんしゃく玉（正面の敵に固定ダメージ）
    ITEM_SWIFT_CANDY,       // はやて飴（10ターン2回行動）
    ITEM_LEAP_MIRROR,       // 跳び鏡（別の場所へ移動）
    ITEM_LULLABY_BOX,       // 子守りオルゴール（部屋の敵を3ターンねむらせる）
    ITEM_HOMING_THREAD,     // 帰り糸（次の階へ/脱出）
    ITEM_HUSH_BELL,         // しずめ鈴（部屋の敵を足止め）
    ITEM_FEATHER_DART,      // 羽矢（直線投擲・固定ダメージ・スタック）
    ITEM_LUK_COIN,          // ルク（拾った時に直接獲得）
    ITEM_ICE_BALL,          // 氷玉（周囲2マスの敵に固定ダメージ）
    ITEM_STAR_CHART,        // 星図（その階の地図を明かす）
    ITEM_POWER_TEA,         // ちから茶（この冒険のあいだ STR+3）
    ITEM_GUARD_TEA,         // まもり茶（この冒険のあいだ VIT+3）
    ITEM_CLEAR_WATER,       // 澄み水（状態異常を治し HP 15回復）
    ITEM_WIND_SPRING,       // 早巻きぜんまい（灯技の待ち時間をなくす）
    ITEM_PARTY_STEW,        // みんなの鍋（味方全員 HP 40回復）
    ITEM_CALLING_WHISTLE,   // 呼び子の笛（近くの迷い子のそばへ移動）
    ITEM_TYPE_NUMBER
};

// 敵の種別（通常/ボス）
enum ENEMY_CLASS
{
    NORMAL,
    BOSS
};

// =========================================================================
// 灯技・気質システム列挙型（セーブ互換のため末尾に追記）
// =========================================================================
enum ABILITY_TYPE
{
    ABILITY_NONE = 0,
    ABILITY_EMBER_HEART,    // 残り火: 1フロア1回、致死ダメージをHP1で耐える
    ABILITY_FLARE_UP,       // 燃えさかり: HP1/3未満でダメージ+50%
    ABILITY_QUICK_STEP,     // 駆け足: 確率で追加行動
    ABILITY_THICK_SHELL,    // 厚い殻: 受けるダメージ20%軽減
    ABILITY_KEEN_EYE,       // 見切りの目: 急所率2倍＆会心ダメージ2.25倍
    ABILITY_BURR_COAT,      // いがぐり: 隣接攻撃を受けると最大HPの1/8反撃
    ABILITY_TOXIC_SCALES,   // 毒りん粉: 隣接攻撃を受けると30%で相手をどく状態
    ABILITY_CRACKLE_FUR,    // ぱちぱち毛: 隣接攻撃を受けると25%で相手をしびれ状態
    ABILITY_LIGHT_GLEANER,  // 灯すくい: フロア移動・敵撃破時にHP15%回復
    ABILITY_NIGHT_WATCH,    // 寝ずの番: ねむり状態を無効化
    ABILITY_CLEAN_BLOOD,    // 清めの血: どく状態を無効化
    ABILITY_FINE_HANDS,     // 手わざ師: 威力倍率1.3以下の灯技ダメージ+30%
    ABILITY_OIL_SAVER,      // 油じょうず: ランタンの油の減りが半分
    ABILITY_TREASURE_NOSE,  // お宝鼻: 拾うルクが1.5倍
    ABILITY_INSPIRATION,    // ひらめき: 灯技のあと25%で待ち時間が半分
    ABILITY_FINISHER,       // とどめ上手: HPが半分より少ない相手にダメージ+30%
    ABILITY_TYPE_NUMBER
};

enum SKILL_ID
{
    SKILL_NONE = 0,
    SKILL_LANTERN_BASH,     // 灯籠打ち: 前方1マス、高威力 + ノックバック
    SKILL_SPARK_NEEDLE,     // 火花針: 直線4マス + しびれ
    SKILL_HEAVEN_DRUM,      // 天つづみ: 周囲8マス全体攻撃
    SKILL_WARM_LIGHT,       // ぬくもり灯: 自身HP回復
    SKILL_BELL_HAMMER,      // 鐘つき: 前方1マス、高威力 + ノックバック
    SKILL_DUSK_BREATH,      // 宵の吐息: 直線3マス + しびれ
    SKILL_BONFIRE_WAVE,     // 篝火の帯: 直線4マス貫通攻撃
    SKILL_TIDE_SPEAR,       // 潮の槍: 直線5マス貫通 + ノックバック
    SKILL_ROOT_SIP,         // 吸い根: 前方1マス + 与ダメージ50%吸収
    SKILL_LULLABY_POLLEN,   // 子守の花粉: 周囲8マスの敵をねむり状態に
    SKILL_INK_BOMB,         // 墨つぶて: 直線4マス + どく状態
    SKILL_MOON_CUT,         // 三日月斬り: 前方1マス、必ず会心の一撃
    SKILL_FEATHER_FLURRY,   // 乱れ羽: 前方1マスに3連続攻撃
    SKILL_EARTH_RUMBLE,     // 地鳴り: 周囲2マスの広範囲攻撃
    SKILL_FROST_RAY,        // 霜の光条: 直線5マス + 2ターン行動不能
    SKILL_TAILWIND,         // 追い風: 自身に4ターン倍速（2回行動）
    SKILL_SELF_BURN,        // 捨て身の灯: 前方1マス超威力（反動25%）
    SKILL_DAWN_BELL,        // 夜明けの鐘: 味方全体HP30%回復＆状態異常回復
    // 灯守ランクで覚える灯技
    SKILL_STONE_HAIL,       // つぶて落とし: 直線3マス + しびれ
    SKILL_WHIRL_FAN,        // 旋風のおうぎ: 周囲8マス + ノックバック
    SKILL_MIRROR_SHARD,     // 鏡のかけら: 直線4マス貫通、必ず会心の一撃
    SKILL_STARFALL,         // 星くず雨: 周囲2マスの広範囲攻撃
    SKILL_NIGHT_DEW,        // 夜露の毒: 周囲2マス + どく状態
    SKILL_DEEP_BREATH,      // 深呼吸: 自身HP大回復
    SKILL_THORN_CAGE,       // いばらの檻: 周囲2マス + しびれ
    SKILL_SNOW_LULLABY,     // 雪の子守歌: 直線4マス貫通 + ねむり
    SKILL_SUNSET_FEAST,     // 夕焼け喰い: 周囲8マス + 吸収
    SKILL_COMET_THRUST,     // 彗星突き: 直線3マス超威力（反動20%）
    SKILL_FIREWORKS,        // 百火繚乱: 直線4マスに4連続攻撃
    SKILL_GREAT_DAWN,       // 大黎明: 周囲2マスの大技
    SKILL_ID_NUMBER
};

// =========================================================================
// メタプログレス（灯守隊ランク）
// =========================================================================
enum KEEPER_RANK
{
    RANK_SPARK = 0,     // 火種
    RANK_WICK,          // 灯芯
    RANK_CANDLE,        // 燭台
    RANK_LANTERN,       // 角灯
    RANK_BONFIRE,       // 篝火
    RANK_LIGHTHOUSE,    // 灯台
    RANK_DAYBREAK,      // 暁
    RANK_COUNT
};

// =========================================================================
// ダンジョンギミック列挙型
// =========================================================================
enum TRAP_TYPE
{
    TRAP_POISON = 0, // 毒けむりの罠
    TRAP_SLEEP,      // まどろみの罠
    TRAP_WARP,       // 迷い風の罠
    TRAP_BLAST,      // 火薬の罠
    TRAP_SHADOW,     // 影よせの罠
    TRAP_OIL_LEAK,   // 油もれの罠
    TRAP_SKILL_SEAL, // 技封じの罠
    TRAP_WEB,        // くもの巣の罠
    TRAP_TYPE_NUMBER
};

// =========================================================================
// 状態異常種別
// =========================================================================
enum class STATUS_AILMENT
{
    NONE = 0,
    STUNNED,
    ASLEEP,
    PETRIFIED
};

// =========================================================================
// パーティー・仲間種別
// =========================================================================
enum PARTNER_SPECIES
{
    SPECIES_LEAF_FAWN = 0,  // モエギ（若葉の子鹿）
    SPECIES_EMBER_PANDA,    // ヒタキ（残り火の小熊猫）
    SPECIES_OTTER,          // ミナギ（川守りのかわうそ）
    SPECIES_THUNDER_OWL,    // ナルカ（雷ふくろう）
    SPECIES_COTTON_HARE,    // ワタゲ（綿毛うさぎ）
    SPECIES_STONE_LANTERN,  // トウロ（石灯籠の精）
    SPECIES_LAMP_MOTH,      // ユウガ（灯蛾）
    SPECIES_SNOW_HERON,     // コユキ（雪鷺）
    SPECIES_BELL_CAT,       // リンネ（鈴猫）
    SPECIES_MOLE_MINER,     // ツチカ（坑夫もぐら）
    SPECIES_TEAPOT_CRAB,    // チャポン（急須やどかり）
    SPECIES_STAR_NEWT,      // ホシミ（星いもり）
    PARTNER_SPECIES_COUNT
};

// =========================================================================
// 迷宮になった土地の種別（地形・天候・出現する影が変わる）
// =========================================================================
enum REALM_TYPE
{
    REALM_FOREST = 0,   // 木もれ日の森
    REALM_RUINS,        // 月影の遺跡
    REALM_MIST,         // 霧灯りの湿原
    REALM_VOLCANO,      // 炎の炉心
    REALM_ICE,          // 氷晶の回廊
    REALM_SANCTUM,      // 星の聖域
    REALM_DESERT,       // 砂に眠る都
    REALM_FUNGAL,       // 胞子の谷
    REALM_CLOCKWORK,    // 止まった大時計
    REALM_ABYSS,        // 夜の底
    REALM_TYPE_NUMBER
};

// =========================================================================
// 灯火の工房でできる恒久強化
// =========================================================================
enum UPGRADE_TYPE
{
    UPGRADE_HP = 0,     // 丈夫な外套
    UPGRADE_STR,        // 研ぎなおし
    UPGRADE_VIT,        // 当て革
    UPGRADE_OIL,        // 大きな油つぼ
    UPGRADE_BAG,        // 縫い足した鞄
    UPGRADE_BOND,       // おそろいの鈴
    UPGRADE_TYPE_NUMBER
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
