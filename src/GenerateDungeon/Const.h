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

// 同時スポーンする敵の数
constexpr int NUM_ENEMY = 10;
// 敵の検知範囲
constexpr int ENEMY_FIND_RANGE = 3;
constexpr int ENEMY_SEARCH_INTERVAL = 50;

// スクリーンの寸法（幅）
constexpr int SCREEN_WIDTH = 996;
// スクリーンの寸法（高さ）
constexpr int SCREEN_HEIGHT = 665; //560

// Tile 定数
constexpr int TILE_W = 128;
constexpr int TILE_H = 128;
constexpr int TOTAL_TILES = 1600;
constexpr int TOTAL_TILE_SPRITES = 30;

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

// 時の救助隊仕様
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
// 回復アイテムの回復量
constexpr int HEAL_SMALL = 30;
constexpr int HEAL_MEDIUM = 60;
constexpr int HEAL_LARGE = 100;
// アイテムドロップ率（%）
constexpr int ITEM_DROP_CHANCE = 30;
// 救助対象の数
constexpr int RESCUE_TARGET_NUM = 3;
// ボスのステータス倍率
constexpr int BOSS_HP_MULTIPLIER = 3;
constexpr int BOSS_STR_MULTIPLIER = 2;
// 階層ごとの敵ステータス増加率（%）
constexpr int FLOOR_ENEMY_SCALE = 10;
// 敵の最大同時存在数（階層ごとの上限）
constexpr int MAX_ENEMY_PER_FLOOR = 8;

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

// =========================================================================
// P3-3 / P3-4: わざ（スキル）・特性（アビリティ）システム定数
// =========================================================================
constexpr int SKILL_SLOT_COUNT = 4;
constexpr double ABILITY_BLAZE_MULTIPLIER = 1.5;
constexpr double ABILITY_TOUGH_BODY_MULTIPLIER = 0.8;
constexpr int ABILITY_SWIFT_CHANCE_PERCENT = 25;
constexpr double ABILITY_SNIPER_CRIT_MULTIPLIER = 2.25;
constexpr int ABILITY_ROUGH_SKIN_DIVISOR = 8;
constexpr int ABILITY_POISON_POINT_CHANCE_PERCENT = 30;
constexpr int ABILITY_POISON_POINT_TURNS = 4;
constexpr int ABILITY_STATIC_CHANCE_PERCENT = 25;
constexpr int ABILITY_STATIC_TURNS = 1;
constexpr int ABILITY_REGENERATOR_HEAL_PERCENT = 15;
constexpr double ABILITY_TECHNICIAN_POWER_THRESHOLD = 1.3;
constexpr double ABILITY_TECHNICIAN_MULTIPLIER = 1.3;
constexpr int ENEMY_SKILL_USE_CHANCE_PERCENT = 35;
constexpr int SKILL_HEAL_PERCENT = 40;
constexpr int SKILL_HEAL_BELL_PERCENT = 30;
constexpr int SKILL_DRAIN_PERCENT = 50;
constexpr int SKILL_RECOIL_PERCENT = 25;
constexpr int SKILL_FURY_HITS = 3;
constexpr int SKILL_AGILITY_TURNS = 4;
constexpr int SKILL_SLEEP_POWDER_TURNS = 3;
constexpr int SKILL_SLUDGE_POISON_TURNS = 5;

// =========================================================================
// P6-2 / P6-4: 視覚演出・音響システム定数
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
// P5: メタプログレス定数
// =========================================================================
constexpr bool IN_MISSION_EXP_ENABLED = false;
constexpr int LEVEL_UP_HP_BONUS = 10;
constexpr int LEVEL_UP_STR_BONUS = 2;
constexpr int LEVEL_UP_VIT_BONUS = 2;

constexpr int RANK_THRESHOLD_NORMAL   = 0;
constexpr int RANK_THRESHOLD_BRONZE   = 100;
constexpr int RANK_THRESHOLD_SILVER   = 300;
constexpr int RANK_THRESHOLD_GOLD     = 700;
constexpr int RANK_THRESHOLD_PLATINUM = 1300;
constexpr int RANK_THRESHOLD_DIAMOND  = 2200;
constexpr int RANK_THRESHOLD_MASTER   = 3500;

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
// P8: ダンジョンギミック定数（ワナ・モンスターハウス・おなか・隠しアイテム）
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
constexpr int TRAP_MONSTER_MIN_SPAWN = 2;
constexpr int TRAP_MONSTER_MAX_SPAWN = 3;

// モンスターハウス
constexpr int MONSTER_HOUSE_BASE_CHANCE_PERCENT = 15;
constexpr int MONSTER_HOUSE_FLOOR_CHANCE_STEP = 10;
constexpr int MONSTER_HOUSE_MAX_CHANCE_PERCENT = 75;
constexpr int MONSTER_HOUSE_MIN_ENEMIES = 6;
constexpr int MONSTER_HOUSE_MAX_ENEMIES = 10;

// おなか（満腹度）
constexpr int BELLY_MAX = 100;
constexpr int HUNGER_DECAY_INTERVAL = 10;
constexpr int HUNGER_WARNING_LOW = 20;
constexpr int HUNGER_WARNING_CRITICAL = 10;
constexpr int HUNGER_STARVE_DAMAGE = 1;

// 隠しアイテム・探す
constexpr int HIDDEN_ITEM_MIN_PER_FLOOR = 1;
constexpr int HIDDEN_ITEM_MAX_PER_FLOOR = 2;
constexpr int SEARCH_REVEAL_CHANCE_PERCENT = 85;
constexpr int WAIT_REVEAL_CHANCE_PERCENT = 35;

// =========================================================================
// P4: アイテム・経済システム定数
// =========================================================================
constexpr int BAG_CAPACITY = 20;
constexpr int IRON_THORN_MAX_STACK = 99;
constexpr int IRON_THORN_SPAWN_MIN = 3;
constexpr int IRON_THORN_SPAWN_MAX = 5;

constexpr int HEAL_SMALL_DENOM = 3;        // maxHP の 1/3
constexpr int HEAL_MEDIUM_NUM = 2;         // maxHP の 2/3
constexpr int HEAL_MEDIUM_DENOM = 3;

constexpr int ORAN_BERRY_HEAL = 30;
constexpr int SITRUS_BERRY_HEAL_PERCENT = 50;
constexpr int APPLE_BELLY_RESTORE = 50;
constexpr int BIG_APPLE_BELLY_RESTORE = 100;
constexpr int REVIVER_SEED_HP_PERCENT = 50;
constexpr int BLAST_SEED_DAMAGE = 35;
constexpr int QUICK_SEED_TURNS = 10;
constexpr int SLUMBER_ORB_TURNS = 3;
constexpr int PETRIFY_ORB_TURNS = 5;
constexpr int ORB_CORRIDOR_RANGE = 3;
constexpr int IRON_THORN_DAMAGE = 25;
constexpr int IRON_THORN_RANGE = 10;
constexpr int FLOOR_COIN_MIN = 15;
constexpr int FLOOR_COIN_MAX = 60;
constexpr int ENEMY_DROP_CHANCE_PERCENT = 20;

// =========================================================================
// P2: パーティー・仲間システム定数
// =========================================================================
constexpr int MAX_PARTY_PARTNERS = 2;
constexpr int MAX_ROSTER_SIZE = 12;
constexpr int PARTNER_FOLLOW_MAX_DIST = 2;
constexpr int PARTNER_SKILL_USE_CHANCE_PERCENT = 40;
constexpr int RECRUIT_CHANCE_PERCENT = 50;
constexpr int PARTNER_LEVEL_UP_HP_BONUS = 8;
constexpr int PARTNER_LEVEL_UP_STR_BONUS = 2;
constexpr int PARTNER_LEVEL_UP_VIT_BONUS = 2;
constexpr int PARTNER_EXP_PER_LEVEL = 100;
