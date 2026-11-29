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
