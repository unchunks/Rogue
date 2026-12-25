#pragma once

#include <string>
#include "../GenerateDungeon/Enum.h"

// ログ出力イベント
struct LogMessageEvent
{
    std::string message;
};

// 戦闘イベント
struct CombatEvent
{
    std::string attackerName;
    std::string defenderName;
    int damage;
    bool defenderDied;
    // 演出・音響用の任意拡張フィールド（4引数初期化と互換）
    bool isCritical = false;
    bool targetIsPlayer = false;
    int targetTileX = -1;
    int targetTileY = -1;
};

// 回復イベント
struct HealEvent
{
    std::string targetName;
    int amount;
    int currentHp;
    int maxHp;
    // 演出用の任意拡張フィールド（4引数初期化と互換）
    int targetTileX = -1;
    int targetTileY = -1;
};

// レベルアップイベント
struct LevelUpEvent
{
    int newLevel;
    int maxHp;
    int str;
    int vit;
};

// 敵撃破・経験値獲得イベント
struct EnemyDefeatedEvent
{
    int enemyId;
    std::string enemyName;
    int expGained;
    int tileX = -1;
    int tileY = -1;
    ENEMY_TYPE type = DEKA;
};

// 階層進行イベント
struct FloorTransitionEvent
{
    int currentFloor;
    bool isLastFloor;
    std::string note = {};  // 夜模様の名前
};

// シーン遷移リクエストイベント
struct ChangeSceneRequestEvent
{
    SCENE targetScene;
};

// =========================================================================
// 灯技・気質システムイベント
// =========================================================================
struct SkillUsedEvent
{
    std::string userName;
    std::string skillName;
    int slotIndex;
    SKILL_ID skillId = SKILL_NONE;
    int originX = -1;
    int originY = -1;
    DIRECTION dir = DOWN;
    int range = 1;
};

/// @brief ボスが大技を溜めはじめた（次のターンに周囲 range マスへ放つ）
struct BossChargeEvent
{
    std::string bossName;
    std::string chargeName;
    int tileX = -1;
    int tileY = -1;
    int range = 0;
};

struct AbilityTriggeredEvent
{
    std::string ownerName;
    ABILITY_TYPE ability;
    std::string abilityName;
};

// =========================================================================
// 視覚演出・音響システムイベント
// =========================================================================
struct RescueEvent
{
    std::string targetName;
    int rescuedCount;
    int totalTarget;
    int tileX = -1;
    int tileY = -1;
};

struct ItemPickupEvent
{
    std::string itemName;
    ITEM_TYPE itemType;
    int tileX = -1;
    int tileY = -1;
};

// =========================================================================
// ダンジョンギミックイベント
// =========================================================================
struct TrapTriggeredEvent
{
    TRAP_TYPE trapType;
    std::string trapName;
    int tileX = -1;
    int tileY = -1;
};

struct ShadowNestEvent
{
    int roomX = 0;
    int roomY = 0;
    int roomW = 0;
    int roomH = 0;
    int spawnedCount = 0;
    int playerTileX = -1;
    int playerTileY = -1;
};

/// @brief 油の残量回復イベント（道具システム等から publish して回復可能）
struct OilRestoreEvent
{
    int amount = 0;
};

// =========================================================================
// パーティー・勧誘イベント
// =========================================================================
struct PartnerFaintedEvent
{
    std::string partnerName;
    int tileX = -1;
    int tileY = -1;
};

struct PartnerRecruitedEvent
{
    PARTNER_SPECIES species = SPECIES_THUNDER_OWL;
    std::string partnerName;
};
