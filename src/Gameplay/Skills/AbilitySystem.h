#pragma once

#include <string>

#include "Core/EventBus.h"
#include "GenerateDungeon/Character.h"
#include "GenerateDungeon/Enum.h"

/// @brief 気質（パッシブアビリティ）の判定・効果適用を行うシステム
class AbilitySystem
{
public:
    /// @brief 気質の日本語名を返す
    static std::string GetAbilityName(ABILITY_TYPE _ability);

    /// @brief 気質の1行説明文を返す
    static std::string GetAbilityDescription(ABILITY_TYPE _ability);

    /// @brief 「燃えさかり」の発動条件（HP < 最大HPの1/3）を満たすか判定する
    static bool IsFlareUpActive(const Character& _attacker);

    /// @brief 「手わざ師」が指定の灯技倍率に対して発動するか判定する
    static bool IsFineHandsActive(const Character& _attacker, double _powerMultiplier);

    /// @brief 攻撃側気質によるダメージ倍率を適用する（「燃えさかり」「手わざ師」）
    static int ApplyAttackerMultiplier(
        const Character& _attacker,
        int _damage,
        bool& _outTriggered,
        EventBus* _eventBus = nullptr,
        double _powerMultiplier = 1.0);

    /// @brief 「とどめ上手」: HPが半分より少ない相手へのダメージを増やす
    static int ApplyFinisher(const Character& _attacker, const Character& _defender, int _damage, EventBus* _eventBus = nullptr);

    /// @brief 「ひらめき」: 灯技の待ち時間を半分にできるか判定する
    static bool RollInspiration(const Character& _actor);

    /// @brief 会心の一撃のダメージ倍率を返す（「見切りの目」なら 2.25倍）
    static double GetCritMultiplier(const Character& _attacker);

    /// @brief 「見切りの目」による追加急所判定を行う
    static bool RollBonusCrit(const Character& _attacker);

    /// @brief 防御側気質によるダメージ軽減を適用する（「厚い殻」）
    static int ApplyDefenderReduction(const Character& _defender, int _damage, bool& _outTriggered, EventBus* _eventBus = nullptr);

    /// @brief 「残り火」により致死ダメージをHP1で耐えるか判定し、耐えた場合は適用する
    /// @return 耐えた場合は true
    static bool TryEmberHeartSurvive(Character& _defender, int _incomingDamage, EventBus* _eventBus = nullptr);

    /// @brief 「駆け足」の追加行動発動を確率判定する
    static bool RollQuickStepExtraAction(const Character& _actor);

    /// @brief 隣接攻撃を受けた際の接触反撃気質を適用する（「いがぐり」「毒りん粉」「ぱちぱち毛」）
    static void ApplyOnHitContact(Character& _attacker, Character& _defender, EventBus* _eventBus = nullptr);

    /// @brief 「灯すくい」によるHP回復を発動する（敵撃破時・フロア移動時）
    /// @return 実際に回復したHP量
    static int TriggerLightGleaner(Character& _actor, EventBus* _eventBus = nullptr);

    /// @brief 気質による状態異常無効を判定する（「寝ずの番」: ねむり、「清めの血」: どく）
    static bool BlocksSleep(const Character& _target);
    static bool BlocksPoison(const Character& _target);
};
