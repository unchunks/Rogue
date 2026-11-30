#include "Gameplay/Skills/AbilitySystem.h"

#include <algorithm>
#include <random>

#include "Core/GameEvents.h"
#include "GenerateDungeon/Const.h"

extern std::mt19937 random_engine;
extern std::uniform_int_distribution<int> random_num;

std::string AbilitySystem::GetAbilityName(ABILITY_TYPE _ability)
{
    switch (_ability)
    {
    case ABILITY_STURDY:
        return "がんじょう";
    case ABILITY_BLAZE:
        return "もうか";
    case ABILITY_SWIFT:
        return "すばやい";
    case ABILITY_TOUGH_BODY:
        return "かたいからだ";
    case ABILITY_NONE:
    case ABILITY_TYPE_NUMBER:
    default:
        return "なし";
    }
}

bool AbilitySystem::IsBlazeActive(const Character& _attacker)
{
    return (_attacker.getAbility() == ABILITY_BLAZE)
        && (_attacker.getMaxHP() > 0)
        && (_attacker.getNowHP() > 0)
        && (_attacker.getNowHP() * 3 < _attacker.getMaxHP());
}

int AbilitySystem::ApplyAttackerMultiplier(const Character& _attacker, int _damage, bool& _outTriggered, EventBus* _eventBus)
{
    _outTriggered = false;
    if (!IsBlazeActive(_attacker))
    {
        return _damage;
    }

    _outTriggered = true;
    const int boosted = std::max(_damage + 1, static_cast<int>(_damage * ABILITY_BLAZE_MULTIPLIER));

    if (_eventBus)
    {
        _eventBus->Publish(AbilityTriggeredEvent{_attacker.getName(), ABILITY_BLAZE, GetAbilityName(ABILITY_BLAZE)});
        _eventBus->Publish(LogMessageEvent{"もうかで 威力が上がった！"});
    }
    return boosted;
}

int AbilitySystem::ApplyDefenderReduction(const Character& _defender, int _damage, bool& _outTriggered, EventBus* _eventBus)
{
    _outTriggered = false;
    if (_defender.getAbility() != ABILITY_TOUGH_BODY)
    {
        return _damage;
    }

    _outTriggered = true;
    const int reduced = std::max(1, static_cast<int>(_damage * ABILITY_TOUGH_BODY_MULTIPLIER));

    if (_eventBus)
    {
        _eventBus->Publish(AbilityTriggeredEvent{_defender.getName(), ABILITY_TOUGH_BODY, GetAbilityName(ABILITY_TOUGH_BODY)});
        _eventBus->Publish(LogMessageEvent{_defender.getName() + "の かたいからだで ダメージを軽減！"});
    }
    return reduced;
}

bool AbilitySystem::TrySturdySurvive(Character& _defender, int _incomingDamage, EventBus* _eventBus)
{
    if (_defender.getAbility() != ABILITY_STURDY || _defender.isSturdyUsed())
    {
        return false;
    }
    if (_defender.getState() == DEAD || _defender.getNowHP() <= 0)
    {
        return false;
    }
    if (_incomingDamage < _defender.getNowHP())
    {
        return false;
    }

    _defender.markSturdyUsed();
    _defender.setNowHP(1);
    _defender.setReceivingDamage(true);

    if (_eventBus)
    {
        _eventBus->Publish(AbilityTriggeredEvent{_defender.getName(), ABILITY_STURDY, GetAbilityName(ABILITY_STURDY)});
        _eventBus->Publish(LogMessageEvent{_defender.getName() + "は がんじょうで 持ちこたえた！"});
    }
    return true;
}

bool AbilitySystem::RollSwiftExtraAction(const Character& _actor)
{
    if (_actor.getAbility() != ABILITY_SWIFT || _actor.getState() == DEAD)
    {
        return false;
    }
    const int roll = random_num(random_engine) % 100;
    return (roll < ABILITY_SWIFT_CHANCE_PERCENT);
}
