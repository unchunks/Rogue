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
    // P6-2 / P6-4: 演出・音響用の任意拡張フィールド（4引数初期化と互換）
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
    // P6-2 / P6-4: 演出用の任意拡張フィールド（4引数初期化と互換）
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
};

// 階層進行イベント
struct FloorTransitionEvent
{
    int currentFloor;
    bool isLastFloor;
};

// シーン遷移リクエストイベント
struct ChangeSceneRequestEvent
{
    SCENE targetScene;
};

// =========================================================================
// P3-3 / P3-4: わざ・特性システムイベント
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

struct AbilityTriggeredEvent
{
    std::string ownerName;
    ABILITY_TYPE ability;
    std::string abilityName;
};

// =========================================================================
// P6-2 / P6-4: 視覚演出・音響システムイベント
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
// P8: ダンジョンギミックイベント
// =========================================================================
struct TrapTriggeredEvent
{
    TRAP_TYPE trapType;
    std::string trapName;
    int tileX = -1;
    int tileY = -1;
};

struct MonsterHouseEvent
{
    int roomX = 0;
    int roomY = 0;
    int roomW = 0;
    int roomH = 0;
    int spawnedCount = 0;
    int playerTileX = -1;
    int playerTileY = -1;
};

/// @brief 満腹度回復イベント（アイテムシステム等から publish して回復可能）
struct BellyRestoreEvent
{
    int amount = 0;
};

// =========================================================================
// P2: パーティー・勧誘イベント
// =========================================================================
struct PartnerFaintedEvent
{
    std::string partnerName;
    int tileX = -1;
    int tileY = -1;
};

struct PartnerRecruitedEvent
{
    PARTNER_SPECIES species = SPECIES_PIKACHU;
    std::string partnerName;
};
