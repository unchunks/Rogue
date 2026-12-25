#pragma once

constexpr int FPS = 30;
constexpr int SPF = 1000 / FPS;

constexpr int LAST_FLOOR = 5;

constexpr int FLOOR_W = 40;
constexpr int FLOOR_H = 40;
constexpr int BUFF_FLOOR_W = FLOOR_W + 2;
constexpr int BUFF_FLOOR_H = FLOOR_H + 2;
constexpr int AREA_MAX = 10;
constexpr int AREA_SIZE_MIN = 10;

// 階にいる影の数。深さと依頼の危険度に応じて増える
constexpr int ENEMY_COUNT_BASE = 4;
constexpr int ENEMY_COUNT_THREAT_STEP = 2; // 影の強さが何段上がるごとに1体増えるか
constexpr int ENEMY_COUNT_MAX = 8;
constexpr int ENEMY_COUNT_WITH_BOSS = 4;   // 主のいる階での上限
// 倒した影の代わりが1体わくまでのターン数
constexpr int ENEMY_REINFORCE_INTERVAL = 20;
constexpr int ENDLESS_BOSS_INTERVAL = 5;    // 底なしの夜で主が現れる間隔
// 影がわく場所を、灯守からこれだけ離す（マス）
constexpr int ENEMY_SPAWN_DISTANCE = 8;
// 敵の検知範囲
constexpr int ENEMY_FIND_RANGE = 3;
constexpr int BOSS_FIND_RANGE = 7;
constexpr int ENEMY_SEARCH_INTERVAL = 50;

// スクリーンの寸法（幅）
constexpr int SCREEN_WIDTH = 996;
// スクリーンの寸法（高さ）
constexpr int SCREEN_HEIGHT = 665; //560

// Tile 定数
constexpr int TILE_W = 128;
constexpr int TILE_H = 128;
constexpr int TOTAL_TILES = 1600;

// レベルの寸法
constexpr int LEVEL_WIDTH = TILE_W * FLOOR_W;
constexpr int LEVEL_HEIGHT = TILE_H * FLOOR_H;

// UI同士の間隔
constexpr int PADDING = 5;

// キャラクターの寸法
constexpr int SPRITE_CHAR_WIDTH = 64;
constexpr int SPRITE_CHAR_HEIGHT = 64;

// 軸方向の最大速度
constexpr int CHAR_VEL = ((TILE_W + TILE_H) / FPS);

// 歩行アニメーション
constexpr int ANIMATION_FRAMES = 4;
// スプライト毎秒
constexpr int ANIM_SPEED = 8;

// REVIEW: プレイヤー
constexpr int PLAYER_HP  = 100;
constexpr int PLAYER_STR =  20;
constexpr int PLAYER_VIT =  20;
constexpr int PLAYER_EXP = 100;

// 
// ターン制限（基本値）
constexpr int TURN_LIMIT_BASE = 200;
// 階層ごとのターン制限減少量
constexpr int TURN_LIMIT_FLOOR_DECREASE = 5;
// 会心の一撃（1/16）
constexpr int CRIT_NUMERATOR = 1;
constexpr int CRIT_DENOMINATOR = 16;
// 会心の一撃ダメージ倍率（1.5倍）
constexpr double CRIT_DAMAGE_MULTIPLIER = 1.5;
// ダメージ乱数変動範囲（0.85〜1.15）
constexpr double DAMAGE_VARIANCE_MIN = 0.85;
constexpr double DAMAGE_VARIANCE_MAX = 1.15;
// 必殺技クールダウン（ターン数）
constexpr int SPECIAL_MOVE_COOLDOWN = 5;
// 回復道具の回復量
constexpr int HEAL_SMALL = 30;
constexpr int HEAL_MEDIUM = 60;
constexpr int HEAL_LARGE = 100;
// 道具ドロップ率（%）
constexpr int ITEM_DROP_CHANCE = 30;
// 迷い子の数
constexpr int RESCUE_TARGET_NUM = 3;

// デカ
constexpr int DEKA_HP   = 70;
constexpr int DEKA_STR  = 10;
constexpr int DEKA_VIT  = 20;
constexpr int DEKA_EXP  = 10;

// グリ
constexpr int GURI_HP   = 30;
constexpr int GURI_STR  = 25;
constexpr int GURI_VIT  =  5;
constexpr int GURI_EXP  = 17;

// ジェリフ
constexpr int JELYF_HP   = 40;
constexpr int JELYF_STR  = 20;
constexpr int JELYF_VIT  =  5;
constexpr int JELYF_EXP  =  7;

// ヤミー
constexpr int YUMMY_HP   = 100;
constexpr int YUMMY_STR  =   5;
constexpr int YUMMY_VIT  =   5;
constexpr int YUMMY_EXP  =  18;

// クリスタル
constexpr int CRYSTAL_HP   = 50;
constexpr int CRYSTAL_STR  =  1;
constexpr int CRYSTAL_VIT  = 30;
constexpr int CRYSTAL_EXP  = 10;

// グロスパイダー
constexpr int GROSSPIDER_HP   = 40;
constexpr int GROSSPIDER_STR  =  7;
constexpr int GROSSPIDER_VIT  =  7;
constexpr int GROSSPIDER_EXP  =  7;

// アイアン
constexpr int IRON_HP   = 50;
constexpr int IRON_STR  = 10;
constexpr int IRON_VIT  = 10;
constexpr int IRON_EXP  = 15;

// タツ
constexpr int TATSU_HP   = 30;
constexpr int TATSU_STR  = 20;
constexpr int TATSU_VIT  = 15;
constexpr int TATSU_EXP  =  7;

// ボール
constexpr int BALL_HP   = 20;
constexpr int BALL_STR  = 15;
constexpr int BALL_VIT  = 20;
constexpr int BALL_EXP  =  5;

// 煤だま
constexpr int SOOT_HP   = 28;
constexpr int SOOT_STR  = 18;
constexpr int SOOT_VIT  =  4;
constexpr int SOOT_EXP  =  8;

// 笠きのこ
constexpr int KASA_HP   = 60;
constexpr int KASA_STR  = 12;
constexpr int KASA_VIT  = 10;
constexpr int KASA_EXP  = 11;

// 面わらし
constexpr int MASKLING_HP   = 45;
constexpr int MASKLING_STR  = 19;
constexpr int MASKLING_VIT  =  8;
constexpr int MASKLING_EXP  = 14;

// 鎌虫
constexpr int SICKLE_HP   = 38;
constexpr int SICKLE_STR  = 24;
constexpr int SICKLE_VIT  =  6;
constexpr int SICKLE_EXP  = 15;

// 鬼火
constexpr int WISP_HP   = 32;
constexpr int WISP_STR  = 21;
constexpr int WISP_VIT  = 12;
constexpr int WISP_EXP  = 13;

// うつろ鎧
constexpr int HUSK_HP   = 85;
constexpr int HUSK_STR  = 16;
constexpr int HUSK_VIT  = 22;
constexpr int HUSK_EXP  = 20;

// のぞき眼
constexpr int GAZER_HP   = 48;
constexpr int GAZER_STR  = 20;
constexpr int GAZER_VIT  =  9;
constexpr int GAZER_EXP  = 16;

// 熔岩さそり
constexpr int SCORPION_HP   = 62;
constexpr int SCORPION_STR  = 22;
constexpr int SCORPION_VIT  = 14;
constexpr int SCORPION_EXP  = 18;

// 氷柱狼
constexpr int RIME_HOUND_HP   = 56;
constexpr int RIME_HOUND_STR  = 25;
constexpr int RIME_HOUND_VIT  =  9;
constexpr int RIME_HOUND_EXP  = 19;

// ボス
constexpr int BOSS_ANTLER_HP   = 260;
constexpr int BOSS_ANTLER_STR  = 24;
constexpr int BOSS_ANTLER_VIT  = 12;
constexpr int BOSS_ANGLER_HP   = 320;
constexpr int BOSS_ANGLER_STR  = 26;
constexpr int BOSS_ANGLER_VIT  = 14;
constexpr int BOSS_GOLEM_HP    = 380;
constexpr int BOSS_GOLEM_STR   = 27;
constexpr int BOSS_GOLEM_VIT   = 24;
constexpr int BOSS_FURNACE_HP  = 460;
constexpr int BOSS_FURNACE_STR = 29;
constexpr int BOSS_FURNACE_VIT = 20;
constexpr int BOSS_MOTH_HP     = 480;
constexpr int BOSS_MOTH_STR    = 34;
constexpr int BOSS_MOTH_VIT    = 16;
constexpr int BOSS_CLOCK_HP    = 580;
constexpr int BOSS_CLOCK_STR   = 36;
constexpr int BOSS_CLOCK_VIT   = 24;
constexpr int BOSS_YONAKA_HP   = 820;
constexpr int BOSS_YONAKA_STR  = 40;
constexpr int BOSS_YONAKA_VIT  = 24;
constexpr int BOSS_EXP         = 120;
// ボスの大技: 1ターン溜めてから、周囲 N マスへ高威力の一撃を放つ
constexpr int BOSS_CHARGE_INTERVAL = 4;
constexpr int BOSS_CHARGE_RANGE = 3;         // 相手がこの距離まで近づくと溜めはじめる
constexpr double BOSS_CHARGE_MULTIPLIER = 2.3;
// 迷宮の深さによる影の強化（1段あたり%）
constexpr int THREAT_HP_PERCENT = 15;
constexpr int THREAT_STR_PERCENT = 9;
constexpr int THREAT_VIT_PERCENT = 5;

// =========================================================================
// 灯技・気質システム定数
// =========================================================================
constexpr int SKILL_SLOT_COUNT = 4;
constexpr double ABILITY_FLARE_UP_MULTIPLIER = 1.5;
constexpr double ABILITY_THICK_SHELL_MULTIPLIER = 0.8;
constexpr int ABILITY_QUICK_STEP_CHANCE_PERCENT = 25;
constexpr double ABILITY_KEEN_EYE_CRIT_MULTIPLIER = 2.25;
constexpr int ABILITY_BURR_COAT_DIVISOR = 8;
constexpr int ABILITY_TOXIC_SCALES_CHANCE_PERCENT = 30;
constexpr int ABILITY_TOXIC_SCALES_TURNS = 4;
constexpr int ABILITY_CRACKLE_FUR_CHANCE_PERCENT = 25;
constexpr int ABILITY_CRACKLE_FUR_TURNS = 1;
constexpr int ABILITY_LIGHT_GLEANER_HEAL_PERCENT = 15;
constexpr double ABILITY_FINE_HANDS_POWER_THRESHOLD = 1.3;
constexpr double ABILITY_FINE_HANDS_MULTIPLIER = 1.3;
constexpr int ENEMY_SKILL_USE_CHANCE_PERCENT = 35;
// 灯守と仲間が、ねむりやしびれが解けたあと、次にかからない長さ（解けたターンの終わりに1減るので、4なら続けて3ターン動ける）
constexpr int RECOVERY_GUARD_TURNS = 4;
constexpr int SKILL_HEAL_PERCENT = 40;
constexpr int SKILL_DAWN_BELL_PERCENT = 30;
constexpr int SKILL_DRAIN_PERCENT = 50;
constexpr int SKILL_RECOIL_PERCENT = 25;
constexpr int SKILL_FLURRY_HITS = 3;
constexpr int SKILL_TAILWIND_TURNS = 4;
constexpr int SKILL_LULLABY_TURNS = 3;
constexpr int SKILL_INK_POISON_TURNS = 5;
constexpr int SKILL_DEEP_BREATH_PERCENT = 70;
constexpr int ABILITY_INSPIRATION_CHANCE_PERCENT = 25;
constexpr double ABILITY_FINISHER_MULTIPLIER = 1.3;
constexpr double ABILITY_TREASURE_NOSE_MULTIPLIER = 1.5;
constexpr int ABILITY_OIL_SAVER_INTERVAL_MULTIPLIER = 2;

// =========================================================================
// 視覚演出・音響システム定数
// =========================================================================
constexpr int FX_DAMAGE_NUMBER_DURATION_MS = 850;
constexpr int FX_CRIT_NUMBER_DURATION_MS = 1050;
constexpr int FX_FLOAT_RISE_PX = 44;
constexpr int FX_FONT_SIZE_NORMAL = 22;
constexpr int FX_FONT_SIZE_CRIT = 32;
constexpr int FX_FONT_SIZE_FLOOR = 44;

constexpr int FX_HIT_FLASH_DURATION_MS = 220;
constexpr int FX_FAINT_FADE_DURATION_MS = 450;

constexpr int FX_SHAKE_DURATION_CRIT_MS = 220;
constexpr int FX_SHAKE_DURATION_BIG_HIT_MS = 260;
constexpr int FX_SHAKE_INTENSITY_CRIT_PX = 6;
constexpr int FX_SHAKE_INTENSITY_BIG_HIT_PX = 9;
constexpr int FX_BIG_DAMAGE_THRESHOLD = 15;

constexpr int FX_FLOOR_FADE_OUT_MS = 160;
constexpr int FX_FLOOR_HOLD_MS = 380;
constexpr int FX_FLOOR_FADE_IN_MS = 360;

constexpr int FX_RESCUE_BURST_DURATION_MS = 700;
constexpr int FX_PICKUP_SPARKLE_DURATION_MS = 500;

constexpr int SKILL_HUD_HEIGHT = 28;

// =========================================================================
// メタプログレス定数
// =========================================================================
constexpr bool IN_MISSION_EXP_ENABLED = false;
constexpr int LEVEL_UP_HP_BONUS = 10;
constexpr int LEVEL_UP_STR_BONUS = 2;
constexpr int LEVEL_UP_VIT_BONUS = 2;

constexpr int RANK_THRESHOLD_SPARK       = 0;
constexpr int RANK_THRESHOLD_WICK        = 100;
constexpr int RANK_THRESHOLD_CANDLE      = 350;
constexpr int RANK_THRESHOLD_LANTERN     = 900;
constexpr int RANK_THRESHOLD_BONFIRE     = 1800;
constexpr int RANK_THRESHOLD_LIGHTHOUSE  = 3200;
constexpr int RANK_THRESHOLD_DAYBREAK    = 5500;

constexpr int REWARD_COINS_PER_RESCUE         = 100;
constexpr int REWARD_COINS_PER_FLOOR          = 30;
constexpr int REWARD_COINS_PER_REMAINING_TURN = 2;
constexpr int REWARD_POINTS_PER_RESCUE        = 30;
constexpr int REWARD_POINTS_PER_FLOOR         = 10;
constexpr int REWARD_POINTS_TURN_BONUS_DIV    = 10;
constexpr int REWARD_EXP_PER_RESCUE           = 40;
constexpr int REWARD_EXP_PER_FLOOR            = 15;
constexpr int REWARD_EXP_TURN_BONUS_DIV       = 15;

constexpr const char* SAVE_FILE_NAME = "save.dat";

// =========================================================================
// ダンジョンギミック定数（ワナ・闇だまり・ランタンの油・隠し道具）
// =========================================================================
// ワナ
constexpr int TRAP_BASE_PER_FLOOR = 3;
constexpr int TRAP_INCREMENT_PER_FLOOR = 1;
constexpr int TRAP_MAX_PER_FLOOR = 8;
constexpr int TRAP_POISON_TURNS = 5;
constexpr int TRAP_POISON_DAMAGE = 3;
constexpr int TRAP_SLEEP_MIN_TURNS = 2;
constexpr int TRAP_SLEEP_MAX_TURNS = 3;
constexpr int TRAP_BLAST_DAMAGE = 20;
constexpr int TRAP_SHADOW_MIN_SPAWN = 1;
constexpr int TRAP_SHADOW_MAX_SPAWN = 2;
constexpr int TRAP_OIL_LEAK_AMOUNT = 20;
constexpr int TRAP_SKILL_SEAL_TURNS = 5;
constexpr int TRAP_WEB_TURNS = 3;

// 闇だまり
constexpr int SHADOW_NEST_BASE_CHANCE_PERCENT = 5;
constexpr int SHADOW_NEST_FLOOR_CHANCE_STEP = 5;
constexpr int SHADOW_NEST_MAX_CHANCE_PERCENT = 40;
constexpr int SHADOW_NEST_MIN_ENEMIES = 4;
constexpr int SHADOW_NEST_MAX_ENEMIES = 6;

// ランタンの油
constexpr int OIL_MAX = 100;
constexpr int OIL_DECAY_INTERVAL = 6;
constexpr int OIL_WARNING_LOW = 20;
constexpr int OIL_WARNING_CRITICAL = 10;
constexpr int OIL_EMPTY_DAMAGE = 1;

// 隠し道具・探す
constexpr int HIDDEN_ITEM_MIN_PER_FLOOR = 1;
constexpr int HIDDEN_ITEM_MAX_PER_FLOOR = 2;
constexpr int SEARCH_REVEAL_CHANCE_PERCENT = 85;
constexpr int WAIT_REVEAL_CHANCE_PERCENT = 35;

// =========================================================================
// 道具・経済システム定数
// =========================================================================
constexpr int BAG_CAPACITY = 20;
constexpr int FEATHER_DART_MAX_STACK = 99;
constexpr int FEATHER_DART_SPAWN_MIN = 3;
constexpr int FEATHER_DART_SPAWN_MAX = 5;

constexpr int HEAL_SMALL_DENOM = 3;        // maxHP の 1/3
constexpr int HEAL_MEDIUM_NUM = 2;         // maxHP の 2/3
constexpr int HEAL_MEDIUM_DENOM = 3;

constexpr int FIREFLY_BERRY_HEAL = 30;
constexpr int AMBER_PLUM_HEAL_PERCENT = 50;
constexpr int LAMP_OIL_RESTORE = 50;
constexpr int LIFE_EMBER_HP_PERCENT = 50;
constexpr int FIRECRACKER_DAMAGE = 35;
constexpr int SWIFT_CANDY_TURNS = 10;
constexpr int LULLABY_BOX_TURNS = 3;
constexpr int HUSH_BELL_TURNS = 5;
constexpr int TOOL_CORRIDOR_RANGE = 3;
constexpr int FEATHER_DART_DAMAGE = 25;
constexpr int FEATHER_DART_RANGE = 10;
constexpr int ICE_BALL_DAMAGE = 35;
constexpr int ICE_BALL_RANGE = 2;
constexpr int TEA_STATUS_BONUS = 3;
constexpr int CLEAR_WATER_HEAL = 15;
constexpr int PARTY_STEW_HEAL = 40;
constexpr int FLOOR_COIN_MIN = 15;
constexpr int FLOOR_COIN_MAX = 60;
constexpr int ENEMY_DROP_CHANCE_PERCENT = 20;

// =========================================================================
// パーティー・仲間システム定数
// =========================================================================
constexpr int MAX_PARTY_PARTNERS = 3;
constexpr int MAX_ROSTER_SIZE = 20;
constexpr int PARTNER_FOLLOW_MAX_DIST = 2;
constexpr int PARTNER_SKILL_USE_CHANCE_PERCENT = 40;
constexpr int RECRUIT_CHANCE_PERCENT = 50;
constexpr int PARTNER_LEVEL_UP_HP_BONUS = 8;
constexpr int PARTNER_LEVEL_UP_STR_BONUS = 2;
constexpr int PARTNER_LEVEL_UP_VIT_BONUS = 2;
constexpr int PARTNER_EXP_PER_LEVEL = 100;

// =========================================================================
// 灯守の宿（よろず屋・灯火の工房）定数
// =========================================================================
constexpr int UPGRADE_HP_PER_LEVEL = 8;
constexpr int UPGRADE_STR_PER_LEVEL = 1;
constexpr int UPGRADE_VIT_PER_LEVEL = 1;
constexpr int UPGRADE_OIL_PER_LEVEL = 15;
constexpr int UPGRADE_BAG_PER_LEVEL = 2;
constexpr int UPGRADE_BOND_PERCENT_PER_LEVEL = 4;
constexpr int MAX_MISSION_KINDS = 32;

// =========================================================================
// 夜模様・もらい火・寄り道・ことづて
// =========================================================================
constexpr int REST_FLOOR_MIN_FLOORS = 5;            // これより短い依頼には、灯だまりをはさまない
constexpr int MOOD_FOG_SIGHT = 4;                   // 濃い霧の夜に、影の姿が見える距離
constexpr int MOOD_FOG_FIND_BONUS = -1;             // 濃い霧の夜に、影が気づく距離の増減
constexpr int MOOD_VOICES_FIND_BONUS = 1;           // 呼び声の夜に、影が気づく距離の増減
constexpr int MOOD_TREASURE_ITEMS = 4;
constexpr int MOOD_TREASURE_TRAPS = 3;
constexpr int MOOD_HASTE_DRAIN_PERCENT = 200;
constexpr int MOOD_SLUMBER_TURNS = 200;
constexpr int DEEP_SLEEP_TURNS = 30;                // これより長いねむりは「深いねむり」。打たれると目を覚ます
constexpr int MOOD_SLUMBER_WAKE_RANGE = 2;
constexpr int MOOD_SLUMBER_WAKE_PERCENT = 12;

constexpr int GIFT_CHOICES = 3;                     // もらい火を選ぶときに並ぶ数
constexpr int FLAME_STRIKE_PERCENT = 25;
constexpr int FLAME_SKILL_PERCENT = 20;
constexpr int FLAME_VIGOR_PERCENT = 15;
constexpr int FLAME_GUARD_PERCENT = 10;
constexpr int FLAME_CRITICAL_PERCENT = 10;
constexpr int FLAME_BRINK_PERCENT = 30;
constexpr int FLAME_MEND_PERCENT = 6;
constexpr int FLAME_HEARTH_PERCENT = 20;
constexpr int FLAME_COMPANION_PERCENT = 15;
constexpr int FLAME_THRIFT_PERCENT = 30;
constexpr int FLAME_GLEAN_PERCENT = 20;

constexpr int WAY_SITE_FIRST_PERCENT = 70;          // 寄り道の場所が1つある確率
constexpr int WAY_SITE_SECOND_PERCENT = 25;         // さらに2つめがある確率
constexpr int PEDDLER_GOODS = 3;
constexpr int PEDDLER_PRICE_PERCENT = 60;           // よろず屋の値段に対する割合
constexpr int SEALED_BOX_OIL = 25;
constexpr int SHRINE_OIL = 40;
constexpr int SHRINE_HP_PERCENT = 30;
constexpr int SPRING_HEAL_PERCENT = 50;
constexpr int OFFERING_COST = 30;

constexpr int WAY_LAMP_COUNT = 5;                   // 1つの階にある道灯の数
constexpr int WAY_LAMP_SPACING = 6;
constexpr int WAY_LAMP_OIL = 3;                     // ともすと灯りが息をつき、油が少しもどる
constexpr int WAY_LAMP_SIGHT = 4;                   // ともすと地図に書きこまれる広さ
constexpr int WAY_LAMP_COIN = 15;                   // すべてともしたときのルク（階の深さぶん増える）

constexpr int ELITE_BASE_PERCENT = 35;              // 名うての影が現れる確率（2階から）
constexpr int ELITE_FLOOR_STEP_PERCENT = 5;
constexpr int ELITE_MAX_PERCENT = 60;
constexpr int ELITE_HP_PERCENT = 220;
constexpr int ELITE_STR_PERCENT = 125;
constexpr int ELITE_COIN = 40;

constexpr int ERRAND_REWARD_BASE = 40;
constexpr int ERRAND_REWARD_PER_FLOOR = 15;
constexpr int ERRAND_REWARD_PER_THREAT = 8;
constexpr int ERRAND_SWIFT_PERCENT = 40;            // のこす帰り火の割合
