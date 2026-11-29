#pragma once

#include <string>
#include <algorithm>
#include "GenerateDungeon/Character.h"
#include "GenerateDungeon/Player.h"
#include "GenerateDungeon/Enemy.h"
#include "Core/EventBus.h"
#include "Core/GameEvents.h"

class CombatSystem
{
public:
    static int CalculateDamage(int attackerStr, int defenderVit)
    {
        int damage = attackerStr - (defenderVit / 2);
        return std::max(1, damage);
    }

    static std::string ExecuteAttack(Character& _attacker, Character& _defender, EventBus* _eventBus = nullptr)
    {
        if (!_attacker.onTileCenter())
        {
            return "";
        }

        bool isCrit = _attacker.isCriticalHit();
        int damage = CalculateDamage(_attacker.getSTR(), _defender.getVIT());
        if (isCrit)
        {
            damage = static_cast<int>(damage * 1.5);
            if (damage < 2)
            {
                damage = 2;
            }
        }

        _defender.receiveDamage(damage + (_defender.getVIT() / 2)); // receiveDamage内部で VIT/2 が引かれるため相殺して正しいdamageを適用

        std::string attackLog = _attacker.getName() + "は " + _defender.getName() + "に " + std::to_string(damage) + "のダメージを与えた！";

        if (_eventBus)
        {
            if (isCrit)
            {
                _eventBus->Publish(LogMessageEvent{"会心の一撃！"});
            }

            _eventBus->Publish(CombatEvent{
                _attacker.getName(),
                _defender.getName(),
                damage,
                _defender.getState() == DEAD
            });
            _eventBus->Publish(LogMessageEvent{attackLog});

            if (_defender.getState() == DEAD && _defender.getType() == ENEMY)
            {
                _eventBus->Publish(LogMessageEvent{_defender.getName() + "を倒した！"});
            }
        }

        return attackLog;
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
            eventBus->Publish(HealEvent{
                character.getName(),
                actualHealed,
                character.getNowHP(),
                character.getMaxHP()
            });
        }
    }
};
