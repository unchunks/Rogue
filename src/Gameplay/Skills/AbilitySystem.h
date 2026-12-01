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

    /// @brief 特性の1行説明文を返す
    static std::string GetAbilityDescription(ABILITY_TYPE _ability);

    /// @brief 「もうか」の発動条件（HP < 最大HPの1/3）を満たすか判定する
    static bool IsBlazeActive(const Character& _attacker);

    /// @brief 「テクニシャン」が指定のわざ倍率に対して発動するか判定する
    static bool IsTechnicianActive(const Character& _attacker, double _powerMultiplier);

    /// @brief 攻撃側特性によるダメージ倍率を適用する（「もうか」「テクニシャン」）
    static int ApplyAttackerMultiplier(
        const Character& _attacker,
        int _damage,
        bool& _outTriggered,
        EventBus* _eventBus = nullptr,
        double _powerMultiplier = 1.0);

    /// @brief 会心の一撃のダメージ倍率を返す（「スナイパー」なら 2.25倍）
    static double GetCritMultiplier(const Character& _attacker);

    /// @brief 「スナイパー」による追加急所判定を行う
    static bool RollBonusCrit(const Character& _attacker);

    /// @brief 防御側特性によるダメージ軽減を適用する（「かたいからだ」）
    static int ApplyDefenderReduction(const Character& _defender, int _damage, bool& _outTriggered, EventBus* _eventBus = nullptr);

    /// @brief 「がんじょう」により致死ダメージをHP1で耐えるか判定し、耐えた場合は適用する
    /// @return 耐えた場合は true
    static bool TrySturdySurvive(Character& _defender, int _incomingDamage, EventBus* _eventBus = nullptr);

    /// @brief 「すばやい」の追加行動発動を確率判定する
    static bool RollSwiftExtraAction(const Character& _actor);

    /// @brief 隣接攻撃を受けた際の接触反撃特性を適用する（「さめはだ」「どくのトゲ」「せいでんき」）
    static void ApplyOnHitContact(Character& _attacker, Character& _defender, EventBus* _eventBus = nullptr);

    /// @brief 「さいせいりょく」によるHP回復を発動する（敵撃破時・フロア移動時）
    /// @return 実際に回復したHP量
    static int TriggerRegenerator(Character& _actor, EventBus* _eventBus = nullptr);

    /// @brief 特性による状態異常無効を判定する（「やるき」: ねむり、「めんえき」: どく）
    static bool BlocksSleep(const Character& _target);
    static bool BlocksPoison(const Character& _target);
};
