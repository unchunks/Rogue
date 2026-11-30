#pragma once

#include <string>
#include <SDL.h>

#include "Core/EventBus.h"
#include "Core/GameEvents.h"
#include "Core/ResourceManager.h"
#include "GenerateDungeon/Enum.h"

/// @brief ゲーム内の効果音種別
enum class SoundEffect
{
    ATTACK,
    CRITICAL_HIT,
    ENEMY_DEFEATED,
    HEAL,
    RESCUE,
    ITEM_PICKUP,
    STAIRS,
    LEVEL_UP
};

/// @brief EventBusとシーン遷移に応じて効果音・BGMを再生する音響システム
class AudioSystem
{
public:
    AudioSystem() = default;

    /// @brief リソースマネージャを設定する（未設定時は無音で安全にスキップ）
    void SetResources(ResourceManager* _resources);

    /// @brief EventBusの各種ゲームイベントを購読する
    void SubscribeTo(EventBus& _bus);

    /// @brief 指定した効果音を再生する
    void PlaySE(SoundEffect _se);

    /// @brief シーン遷移に応じてBGMを切り替える・停止する
    static void OnSceneChanged(ResourceManager& _resources, SCENE _scene);

private:
    static const char* getSoundFile(SoundEffect _se);
    static int getSoundVolume(SoundEffect _se);

    ResourceManager* mResources = nullptr;
    Uint32 mLastCombatDefeatTick = 0;
};
