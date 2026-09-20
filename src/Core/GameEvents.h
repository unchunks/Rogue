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
};

// 回復イベント
struct HealEvent
{
    std::string targetName;
    int amount;
    int currentHp;
    int maxHp;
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
