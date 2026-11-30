#pragma once

#include <string>

#include "Core/EventBus.h"
#include "GenerateDungeon/Character.h"
#include "GenerateDungeon/Enum.h"

/// @brief 特性（パッシブアビリティ）の判定・効果適用を行うシステム
class AbilitySystem
{
public:
    /// @brief 特性の日本語名を返す
    static std::string GetAbilityName(ABILITY_TYPE _ability);

    /// @brief 「もうか」の発動条件（HP < 最大HPの1/3）を満たすか判定する
    static bool IsBlazeActive(const Character& _attacker);

    /// @brief 攻撃側特性によるダメージ倍率を適用する（「もうか」など）
    static int ApplyAttackerMultiplier(const Character& _attacker, int _damage, bool& _outTriggered, EventBus* _eventBus = nullptr);

    /// @brief 防御側特性によるダメージ軽減を適用する（「かたいからだ」など）
    static int ApplyDefenderReduction(const Character& _defender, int _damage, bool& _outTriggered, EventBus* _eventBus = nullptr);

    /// @brief 「がんじょう」により致死ダメージをHP1で耐えるか判定し、耐えた場合は適用する
    /// @return 耐えた場合は true
    static bool TrySturdySurvive(Character& _defender, int _incomingDamage, EventBus* _eventBus = nullptr);

    /// @brief 「すばやい」の追加行動発動を確率判定する
    static bool RollSwiftExtraAction(const Character& _actor);
};
