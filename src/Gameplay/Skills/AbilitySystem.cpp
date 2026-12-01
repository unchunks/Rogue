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
    case ABILITY_STURDY:       return "がんじょう";
    case ABILITY_BLAZE:        return "もうか";
    case ABILITY_SWIFT:        return "すばやい";
    case ABILITY_TOUGH_BODY:   return "かたいからだ";
    case ABILITY_SNIPER:       return "スナイパー";
    case ABILITY_ROUGH_SKIN:   return "さめはだ";
    case ABILITY_POISON_POINT: return "どくのトゲ";
    case ABILITY_STATIC:       return "せいでんき";
    case ABILITY_REGENERATOR:  return "さいせいりょく";
    case ABILITY_VITAL_SPIRIT: return "やるき";
    case ABILITY_IMMUNITY:     return "めんえき";
    case ABILITY_TECHNICIAN:   return "テクニシャン";
    case ABILITY_NONE:
    case ABILITY_TYPE_NUMBER:
    default:
        return "なし";
    }
}

std::string AbilitySystem::GetAbilityDescription(ABILITY_TYPE _ability)
{
    switch (_ability)
    {
    case ABILITY_STURDY:       return "1フロアに1回、倒れるダメージをHP1で耐える";
    case ABILITY_BLAZE:        return "HPが1/3未満のとき攻撃ダメージが1.5倍になる";
    case ABILITY_SWIFT:        return "25%の確率で追加行動（もう1回動ける）";
    case ABILITY_TOUGH_BODY:   return "受ける攻撃ダメージを常に20%軽減する";
    case ABILITY_SNIPER:       return "急所率2倍＆会心の一撃のダメージが2.25倍";
    case ABILITY_ROUGH_SKIN:   return "隣接攻撃を受けると相手に最大HPの1/8反撃";
    case ABILITY_POISON_POINT: return "隣接攻撃を受けると30%で相手をどく状態にする";
    case ABILITY_STATIC:       return "隣接攻撃を受けると25%で相手をしびれ状態にする";
    case ABILITY_REGENERATOR:  return "敵を倒した時とフロア移動時にHPを15%回復";
    case ABILITY_VITAL_SPIRIT: return "ねむり状態を完全に防ぐ（ワナ・わざ無効）";
    case ABILITY_IMMUNITY:     return "どく状態を完全に防ぐ（ワナ・わざ無効）";
    case ABILITY_TECHNICIAN:   return "倍率1.3以下のわざ・通常攻撃の威力が1.3倍";
    case ABILITY_NONE:
    case ABILITY_TYPE_NUMBER:
    default:
        return "特殊なパッシブ効果なし";
    }
}

bool AbilitySystem::IsBlazeActive(const Character& _attacker)
{
    return (_attacker.getAbility() == ABILITY_BLAZE)
        && (_attacker.getMaxHP() > 0)
        && (_attacker.getNowHP() > 0)
        && (_attacker.getNowHP() * 3 < _attacker.getMaxHP());
}

bool AbilitySystem::IsTechnicianActive(const Character& _attacker, double _powerMultiplier)
{
    return (_attacker.getAbility() == ABILITY_TECHNICIAN)
        && (_powerMultiplier > 0.0)
        && (_powerMultiplier <= ABILITY_TECHNICIAN_POWER_THRESHOLD + 1e-6);
}

int AbilitySystem::ApplyAttackerMultiplier(
    const Character& _attacker,
    int _damage,
    bool& _outTriggered,
    EventBus* _eventBus,
    double _powerMultiplier)
{
    _outTriggered = false;
    int result = _damage;

    if (IsBlazeActive(_attacker))
    {
        _outTriggered = true;
        result = std::max(result + 1, static_cast<int>(result * ABILITY_BLAZE_MULTIPLIER));
        if (_eventBus)
        {
            _eventBus->Publish(AbilityTriggeredEvent{_attacker.getName(), ABILITY_BLAZE, GetAbilityName(ABILITY_BLAZE)});
            _eventBus->Publish(LogMessageEvent{"もうかで 威力が上がった！"});
        }
    }
    else if (IsTechnicianActive(_attacker, _powerMultiplier))
    {
        _outTriggered = true;
        result = std::max(result + 1, static_cast<int>(result * ABILITY_TECHNICIAN_MULTIPLIER));
        if (_eventBus)
        {
            _eventBus->Publish(AbilityTriggeredEvent{_attacker.getName(), ABILITY_TECHNICIAN, GetAbilityName(ABILITY_TECHNICIAN)});
            _eventBus->Publish(LogMessageEvent{_attacker.getName() + "の テクニシャンで 威力が上がった！"});
        }
    }

    return result;
}

double AbilitySystem::GetCritMultiplier(const Character& _attacker)
{
    if (_attacker.getAbility() == ABILITY_SNIPER)
    {
        return ABILITY_SNIPER_CRIT_MULTIPLIER;
    }
    return CRIT_DAMAGE_MULTIPLIER;
}

bool AbilitySystem::RollBonusCrit(const Character& _attacker)
{
    if (_attacker.getAbility() != ABILITY_SNIPER)
    {
        return false;
    }
    return (random_num(random_engine) % CRIT_DENOMINATOR) < CRIT_NUMERATOR;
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

void AbilitySystem::ApplyOnHitContact(Character& _attacker, Character& _defender, EventBus* _eventBus)
{
    if (_attacker.getState() == DEAD)
    {
        return;
    }

    const int dist = _attacker.getDataPos().manhattan(_defender.getDataPos());
    if (dist > 1)
    {
        return;
    }

    const ABILITY_TYPE ability = _defender.getAbility();
    if (ability == ABILITY_ROUGH_SKIN)
    {
        const int reflect = std::max(1, _attacker.getMaxHP() / ABILITY_ROUGH_SKIN_DIVISOR);
        const int actual = _attacker.applyDirectDamage(reflect, true);
        if (actual > 0 && _eventBus)
        {
            const Ivec2 aPos = _attacker.getDataPos();
            _eventBus->Publish(AbilityTriggeredEvent{_defender.getName(), ABILITY_ROUGH_SKIN, GetAbilityName(ABILITY_ROUGH_SKIN)});
            _eventBus->Publish(CombatEvent{
                _defender.getName(),
                _attacker.getName(),
                actual,
                _attacker.getState() == DEAD,
                false,
                _attacker.getType() == PLAYER,
                aPos.x,
                aPos.y
            });
            _eventBus->Publish(LogMessageEvent{
                _defender.getName() + "の さめはだで " + _attacker.getName() + "は " + std::to_string(actual) + "のダメージ！"
            });
        }
    }
    else if (ability == ABILITY_POISON_POINT)
    {
        if ((random_num(random_engine) % 100) < ABILITY_POISON_POINT_CHANCE_PERCENT)
        {
            if (BlocksPoison(_attacker))
            {
                if (_eventBus)
                {
                    _eventBus->Publish(LogMessageEvent{_attacker.getName() + "は めんえきで どくを防いだ！"});
                }
            }
            else
            {
                _attacker.applyPoison(ABILITY_POISON_POINT_TURNS);
                if (_eventBus)
                {
                    _eventBus->Publish(AbilityTriggeredEvent{_defender.getName(), ABILITY_POISON_POINT, GetAbilityName(ABILITY_POISON_POINT)});
                    _eventBus->Publish(LogMessageEvent{_defender.getName() + "の どくのトゲで " + _attacker.getName() + "は どくを受けた！"});
                }
            }
        }
    }
    else if (ability == ABILITY_STATIC)
    {
        if ((random_num(random_engine) % 100) < ABILITY_STATIC_CHANCE_PERCENT)
        {
            _attacker.applyStun(ABILITY_STATIC_TURNS);
            if (_eventBus)
            {
                _eventBus->Publish(AbilityTriggeredEvent{_defender.getName(), ABILITY_STATIC, GetAbilityName(ABILITY_STATIC)});
                _eventBus->Publish(LogMessageEvent{_defender.getName() + "の せいでんきで " + _attacker.getName() + "は しびれた！"});
            }
        }
    }
}

int AbilitySystem::TriggerRegenerator(Character& _actor, EventBus* _eventBus)
{
    if (_actor.getAbility() != ABILITY_REGENERATOR || _actor.getState() == DEAD || _actor.getNowHP() <= 0)
    {
        return 0;
    }
    if (_actor.getNowHP() >= _actor.getMaxHP())
    {
        return 0;
    }

    const int healAmount = std::max(1, _actor.getMaxHP() * ABILITY_REGENERATOR_HEAL_PERCENT / 100);
    const int prevHp = _actor.getNowHP();
    _actor.healed(healAmount);
    const int actual = _actor.getNowHP() - prevHp;

    if (actual > 0 && _eventBus)
    {
        const Ivec2 pos = _actor.getDataPos();
        _eventBus->Publish(AbilityTriggeredEvent{_actor.getName(), ABILITY_REGENERATOR, GetAbilityName(ABILITY_REGENERATOR)});
        _eventBus->Publish(HealEvent{_actor.getName(), actual, _actor.getNowHP(), _actor.getMaxHP(), pos.x, pos.y});
        _eventBus->Publish(LogMessageEvent{
            _actor.getName() + "は さいせいりょくで HPが " + std::to_string(actual) + "回復した！"
        });
    }
    return actual;
}

bool AbilitySystem::BlocksSleep(const Character& _target)
{
    return (_target.getAbility() == ABILITY_VITAL_SPIRIT);
}

bool AbilitySystem::BlocksPoison(const Character& _target)
{
    return (_target.getAbility() == ABILITY_IMMUNITY);
}
