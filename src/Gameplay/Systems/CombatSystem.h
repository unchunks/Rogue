#pragma once

#include <string>
#include <algorithm>
#include "../../GenerateDungeon/Character.h"
#include "../../GenerateDungeon/Player.h"
#include "../../GenerateDungeon/Enemy.h"
#include "../../Core/EventBus.h"
#include "../../Core/GameEvents.h"

class CombatSystem
{
public:
    static int CalculateDamage(int attackerStr, int defenderVit)
    {
        int damage = attackerStr - (defenderVit / 2);
        return std::max(1, damage);
    }

    static std::string ExecuteAttack(Character& attacker, Character& defender, EventBus* eventBus = nullptr)
    {
        if (!attacker.onTileCenter())
        {
            return "";
        }

        int damage = CalculateDamage(attacker.getSTR(), defender.getVIT());
        std::string damageLog = defender.receiveDamage(damage + (defender.getVIT() / 2)); // receiveDamage内部で VIT/2 が引かれるため相殺して正しいdamageを適用

        std::string fullLog = attacker.getName() + "の攻撃　" + damageLog;

        if (eventBus)
        {
            eventBus->Publish(CombatEvent{
                attacker.getName(),
                defender.getName(),
                damage,
                defender.getState() == DEAD
            });
            eventBus->Publish(LogMessageEvent{fullLog});
        }

        return fullLog;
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
