#pragma once

#include <string>
#include <algorithm>
#include <random>
#include "GenerateDungeon/Character.h"
#include "GenerateDungeon/Player.h"
#include "GenerateDungeon/Enemy.h"
#include "Gameplay/Skills/AbilitySystem.h"
#include "Core/EventBus.h"
#include "Core/GameEvents.h"

extern std::mt19937 random_engine;

struct DamageResult
{
    int finalDamage = 0;
    bool isCrit = false;
    bool attackerAbilityTriggered = false;
    bool defenderAbilityTriggered = false;
    bool emberTriggered = false;
    bool defenderDied = false;
    std::string logText;
};

class CombatSystem
{
public:
    static int CalculateDamage(int attackerStr, int defenderVit)
    {
        int damage = attackerStr - (defenderVit / 2);
        return std::max(1, damage);
    }

    static int CalculateScaledDamage(int attackerStr, int defenderVit, double powerMultiplier)
    {
        int base = CalculateDamage(attackerStr, defenderVit);
        return std::max(1, static_cast<int>(base * powerMultiplier));
    }

    /// @brief もらい火による威力の上乗せと、受けるダメージの軽減
    static int ApplyFlames(const Character& _attacker, const Character& _defender, int _damage, double _powerMultiplier)
    {
        const FlameBoost& flame = _attacker.getFlameBoost();
        int percent = 100 + (_powerMultiplier == 1.0 ? flame.strike : flame.skill);
        if (_attacker.getNowHP() * 2 <= _attacker.getMaxHP())
        {
            percent += flame.brink;
        }
        percent = percent * (100 - _defender.getFlameBoost().guard) / 100;
        return std::max(1, _damage * percent / 100);
    }

    static bool RollFlameCrit(const Character& _attacker)
    {
        const int chance = _attacker.getFlameBoost().critical;
        return chance > 0 && static_cast<int>(random_engine() % 100) < chance;
    }

    static DamageResult ApplyDamageWithAbilities(
        Character& _attacker,
        Character& _defender,
        double _powerMultiplier = 1.0,
        bool _allowCrit = true,
        EventBus* _eventBus = nullptr,
        bool _forceCrit = false)
    {
        DamageResult result;

        int damage = CalculateScaledDamage(_attacker.getSTR(), _defender.getVIT(), _powerMultiplier);
        std::uniform_real_distribution<double> variance(DAMAGE_VARIANCE_MIN, DAMAGE_VARIANCE_MAX);
        damage = std::max(1, static_cast<int>(damage * variance(random_engine)));

        // 深くねむっている相手への最初の一撃は、必ず会心になる
        result.isCrit = _forceCrit || _defender.isDeepAsleep() || (_allowCrit && (_attacker.isCriticalHit() || AbilitySystem::RollBonusCrit(_attacker) || RollFlameCrit(_attacker)));
        if (result.isCrit)
        {
            const double critMult = AbilitySystem::GetCritMultiplier(_attacker);
            damage = std::max(2, static_cast<int>(damage * critMult));
        }

        damage = AbilitySystem::ApplyAttackerMultiplier(_attacker, damage, result.attackerAbilityTriggered, _eventBus, _powerMultiplier);
        damage = AbilitySystem::ApplyFinisher(_attacker, _defender, damage, _eventBus);
        damage = AbilitySystem::ApplyDefenderReduction(_defender, damage, result.defenderAbilityTriggered, _eventBus);
        damage = ApplyFlames(_attacker, _defender, damage, _powerMultiplier);

        const int prevHp = _defender.getNowHP();
        if (AbilitySystem::TryEmberHeartSurvive(_defender, damage, _eventBus))
        {
            result.emberTriggered = true;
            result.finalDamage = std::max(0, prevHp - 1);
        }
        else
        {
            _defender.receiveDamage(damage + (_defender.getVIT() / 2)); // receiveDamage内部で VIT/2 が引かれるため相殺して正しいdamageを適用
            result.finalDamage = damage;
        }

        result.defenderDied = (_defender.getState() == DEAD);
        result.logText = _attacker.getName() + "は " + _defender.getName() + "に " + std::to_string(result.finalDamage) + "のダメージを与えた！";

        if (_eventBus)
        {
            if (result.isCrit)
            {
                if (_attacker.getAbility() == ABILITY_KEEN_EYE)
                {
                    _eventBus->Publish(AbilityTriggeredEvent{_attacker.getName(), ABILITY_KEEN_EYE, AbilitySystem::GetAbilityName(ABILITY_KEEN_EYE)});
                    _eventBus->Publish(LogMessageEvent{"急所を見切った 会心の一撃！"});
                }
                else
                {
                    _eventBus->Publish(LogMessageEvent{"会心の一撃！"});
                }
            }

            Ivec2 targetPos = _defender.getDataPos();
            _eventBus->Publish(CombatEvent{
                _attacker.getName(),
                _defender.getName(),
                result.finalDamage,
                result.defenderDied,
                result.isCrit,
                _defender.getType() == PLAYER,
                targetPos.x,
                targetPos.y
            });
            _eventBus->Publish(LogMessageEvent{result.logText});

            if (result.defenderDied && _defender.getType() == ENEMY)
            {
                _eventBus->Publish(LogMessageEvent{_defender.getName() + "を倒した！"});
            }
        }

        // 接触反撃気質（いがぐり・毒りん粉・ぱちぱち毛）
        if (result.finalDamage > 0)
        {
            AbilitySystem::ApplyOnHitContact(_attacker, _defender, _eventBus);
        }

        // 敵撃破時の「灯すくい」
        if (result.defenderDied && _attacker.getState() != DEAD)
        {
            AbilitySystem::TriggerLightGleaner(_attacker, _eventBus);
        }

        return result;
    }

    static std::string ExecuteAttack(Character& _attacker, Character& _defender, EventBus* _eventBus = nullptr)
    {
        if (!_attacker.onTileCenter())
        {
            return "";
        }

        DamageResult result = ApplyDamageWithAbilities(_attacker, _defender, 1.0, true, _eventBus);
        return result.logText;
    }

    static bool ProcessExpGain(Player& player, int expGained, EventBus* eventBus = nullptr)
    {
        if (eventBus)
        {
            eventBus->Publish(LogMessageEvent{
                player.getName() + "は" + std::to_string(expGained) + "EXPを得た"
            });
        }

        bool leveledUp = player.levelUp(expGained);
        if (leveledUp && eventBus)
        {
            eventBus->Publish(LevelUpEvent{
                player.level,
                player.getMaxHP(),
                player.getSTR(),
                player.getVIT()
            });

            eventBus->Publish(LogMessageEvent{player.getName() + "はレベルアップした！"});
            eventBus->Publish(LogMessageEvent{
                "Lv." + std::to_string(player.level) +
                "　HP:" + std::to_string(player.getMaxHP()) +
                "　STR:" + std::to_string(player.getSTR()) +
                "　VIT:" + std::to_string(player.getVIT())
            });
        }
        return leveledUp;
    }

    static void ProcessHeal(Character& character, int amount, EventBus* eventBus = nullptr)
    {
        int prevHp = character.getNowHP();
        character.healed(amount);
        int actualHealed = character.getNowHP() - prevHp;

        if (actualHealed > 0 && eventBus)
        {
            Ivec2 pos = character.getDataPos();
            eventBus->Publish(HealEvent{
                character.getName(),
                actualHealed,
                character.getNowHP(),
                character.getMaxHP(),
                pos.x,
                pos.y
            });
        }
    }
};
