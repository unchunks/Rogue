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
    case ABILITY_EMBER_HEART:   return "残り火";
    case ABILITY_FLARE_UP:      return "燃えさかり";
    case ABILITY_QUICK_STEP:    return "駆け足";
    case ABILITY_THICK_SHELL:   return "厚い殻";
    case ABILITY_KEEN_EYE:      return "見切りの目";
    case ABILITY_BURR_COAT:     return "いがぐり";
    case ABILITY_TOXIC_SCALES:  return "毒りん粉";
    case ABILITY_CRACKLE_FUR:   return "ぱちぱち毛";
    case ABILITY_LIGHT_GLEANER: return "灯すくい";
    case ABILITY_NIGHT_WATCH:   return "寝ずの番";
    case ABILITY_CLEAN_BLOOD:   return "清めの血";
    case ABILITY_FINE_HANDS:    return "手わざ師";
    case ABILITY_OIL_SAVER:     return "油じょうず";
    case ABILITY_TREASURE_NOSE: return "お宝鼻";
    case ABILITY_INSPIRATION:   return "ひらめき";
    case ABILITY_FINISHER:      return "とどめ上手";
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
    case ABILITY_EMBER_HEART:   return "1階につき1回、倒れるダメージをHP1で耐える";
    case ABILITY_FLARE_UP:      return "HPが1/3未満のとき攻撃ダメージが1.5倍になる";
    case ABILITY_QUICK_STEP:    return "25%の確率で追加行動（もう1回動ける）";
    case ABILITY_THICK_SHELL:   return "受ける攻撃ダメージを常に20%軽減する";
    case ABILITY_KEEN_EYE:      return "急所率2倍＆会心の一撃のダメージが2.25倍";
    case ABILITY_BURR_COAT:     return "隣接攻撃を受けると相手に最大HPの1/8反撃";
    case ABILITY_TOXIC_SCALES:  return "隣接攻撃を受けると30%で相手をどく状態にする";
    case ABILITY_CRACKLE_FUR:   return "隣接攻撃を受けると25%で相手をしびれ状態にする";
    case ABILITY_LIGHT_GLEANER: return "敵を倒した時と階を移った時にHPを15%回復";
    case ABILITY_NIGHT_WATCH:   return "ねむり状態を完全に防ぐ（罠・灯技も無効）";
    case ABILITY_CLEAN_BLOOD:   return "どく状態を完全に防ぐ（罠・灯技も無効）";
    case ABILITY_FINE_HANDS:    return "倍率1.3以下の灯技・通常攻撃の威力が1.3倍";
    case ABILITY_OIL_SAVER:     return "ランタンの油が減る速さが 半分になる";
    case ABILITY_TREASURE_NOSE: return "拾うルクが 1.5倍になる";
    case ABILITY_INSPIRATION:   return "灯技のあと 25%の確率で待ち時間が半分になる";
    case ABILITY_FINISHER:      return "HPが半分より少ない相手へのダメージが1.3倍";
    case ABILITY_NONE:
    case ABILITY_TYPE_NUMBER:
    default:
        return "とくべつな効果は なし";
    }
}

bool AbilitySystem::IsFlareUpActive(const Character& _attacker)
{
    return (_attacker.getAbility() == ABILITY_FLARE_UP)
        && (_attacker.getMaxHP() > 0)
        && (_attacker.getNowHP() > 0)
        && (_attacker.getNowHP() * 3 < _attacker.getMaxHP());
}

bool AbilitySystem::IsFineHandsActive(const Character& _attacker, double _powerMultiplier)
{
    return (_attacker.getAbility() == ABILITY_FINE_HANDS)
        && (_powerMultiplier > 0.0)
        && (_powerMultiplier <= ABILITY_FINE_HANDS_POWER_THRESHOLD + 1e-6);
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

    if (IsFlareUpActive(_attacker))
    {
        _outTriggered = true;
        result = std::max(result + 1, static_cast<int>(result * ABILITY_FLARE_UP_MULTIPLIER));
        if (_eventBus)
        {
            _eventBus->Publish(AbilityTriggeredEvent{_attacker.getName(), ABILITY_FLARE_UP, GetAbilityName(ABILITY_FLARE_UP)});
            _eventBus->Publish(LogMessageEvent{"灯が燃えさかり 威力が上がった！"});
        }
    }
    else if (IsFineHandsActive(_attacker, _powerMultiplier))
    {
        _outTriggered = true;
        result = std::max(result + 1, static_cast<int>(result * ABILITY_FINE_HANDS_MULTIPLIER));
        if (_eventBus)
        {
            _eventBus->Publish(AbilityTriggeredEvent{_attacker.getName(), ABILITY_FINE_HANDS, GetAbilityName(ABILITY_FINE_HANDS)});
            _eventBus->Publish(LogMessageEvent{_attacker.getName() + "の 手わざが さえわたる！"});
        }
    }

    return result;
}

int AbilitySystem::ApplyFinisher(const Character& _attacker, const Character& _defender, int _damage, EventBus* _eventBus)
{
    if (_attacker.getAbility() != ABILITY_FINISHER || _defender.getNowHP() * 2 >= _defender.getMaxHP())
    {
        return _damage;
    }
    if (_eventBus)
    {
        _eventBus->Publish(AbilityTriggeredEvent{_attacker.getName(), ABILITY_FINISHER, GetAbilityName(ABILITY_FINISHER)});
    }
    return std::max(_damage + 1, static_cast<int>(_damage * ABILITY_FINISHER_MULTIPLIER));
}

bool AbilitySystem::RollInspiration(const Character& _actor)
{
    if (_actor.getAbility() != ABILITY_INSPIRATION)
    {
        return false;
    }
    return (random_num(random_engine) % 100) < ABILITY_INSPIRATION_CHANCE_PERCENT;
}

double AbilitySystem::GetCritMultiplier(const Character& _attacker)
{
    if (_attacker.getAbility() == ABILITY_KEEN_EYE)
    {
        return ABILITY_KEEN_EYE_CRIT_MULTIPLIER;
    }
    return CRIT_DAMAGE_MULTIPLIER;
}

bool AbilitySystem::RollBonusCrit(const Character& _attacker)
{
    if (_attacker.getAbility() != ABILITY_KEEN_EYE)
    {
        return false;
    }
    return (random_num(random_engine) % CRIT_DENOMINATOR) < CRIT_NUMERATOR;
}

int AbilitySystem::ApplyDefenderReduction(const Character& _defender, int _damage, bool& _outTriggered, EventBus* _eventBus)
{
    _outTriggered = false;
    if (_defender.getAbility() != ABILITY_THICK_SHELL)
    {
        return _damage;
    }

    _outTriggered = true;
    const int reduced = std::max(1, static_cast<int>(_damage * ABILITY_THICK_SHELL_MULTIPLIER));

    if (_eventBus)
    {
        _eventBus->Publish(AbilityTriggeredEvent{_defender.getName(), ABILITY_THICK_SHELL, GetAbilityName(ABILITY_THICK_SHELL)});
        _eventBus->Publish(LogMessageEvent{_defender.getName() + "の 厚い殻が ダメージを軽減！"});
    }
    return reduced;
}

bool AbilitySystem::TryEmberHeartSurvive(Character& _defender, int _incomingDamage, EventBus* _eventBus)
{
    if (_defender.getAbility() != ABILITY_EMBER_HEART || _defender.isEmberHeartUsed())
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

    _defender.markEmberHeartUsed();
    _defender.setNowHP(1);
    _defender.setReceivingDamage(true);

    if (_eventBus)
    {
        _eventBus->Publish(AbilityTriggeredEvent{_defender.getName(), ABILITY_EMBER_HEART, GetAbilityName(ABILITY_EMBER_HEART)});
        _eventBus->Publish(LogMessageEvent{_defender.getName() + "は 残り火をともして 持ちこたえた！"});
    }
    return true;
}

bool AbilitySystem::RollQuickStepExtraAction(const Character& _actor)
{
    if (_actor.getAbility() != ABILITY_QUICK_STEP || _actor.getState() == DEAD)
    {
        return false;
    }
    const int roll = random_num(random_engine) % 100;
    return (roll < ABILITY_QUICK_STEP_CHANCE_PERCENT);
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
    if (ability == ABILITY_BURR_COAT)
    {
        const int reflect = std::max(1, _attacker.getMaxHP() / ABILITY_BURR_COAT_DIVISOR);
        const int actual = _attacker.applyDirectDamage(reflect, true);
        if (actual > 0 && _eventBus)
        {
            const Ivec2 aPos = _attacker.getDataPos();
            _eventBus->Publish(AbilityTriggeredEvent{_defender.getName(), ABILITY_BURR_COAT, GetAbilityName(ABILITY_BURR_COAT)});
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
                _defender.getName() + "の いがぐりで " + _attacker.getName() + "は " + std::to_string(actual) + "のダメージ！"
            });
        }
    }
    else if (ability == ABILITY_TOXIC_SCALES)
    {
        if ((random_num(random_engine) % 100) < ABILITY_TOXIC_SCALES_CHANCE_PERCENT)
        {
            if (BlocksPoison(_attacker))
            {
                if (_eventBus)
                {
                    _eventBus->Publish(LogMessageEvent{_attacker.getName() + "は 清めの血で どくを防いだ！"});
                }
            }
            else
            {
                _attacker.applyPoison(ABILITY_TOXIC_SCALES_TURNS);
                if (_eventBus)
                {
                    _eventBus->Publish(AbilityTriggeredEvent{_defender.getName(), ABILITY_TOXIC_SCALES, GetAbilityName(ABILITY_TOXIC_SCALES)});
                    _eventBus->Publish(LogMessageEvent{_defender.getName() + "の 毒りん粉で " + _attacker.getName() + "は どくを受けた！"});
                }
            }
        }
    }
    else if (ability == ABILITY_CRACKLE_FUR)
    {
        if ((random_num(random_engine) % 100) < ABILITY_CRACKLE_FUR_CHANCE_PERCENT)
        {
            _attacker.applyStun(ABILITY_CRACKLE_FUR_TURNS);
            if (_eventBus)
            {
                _eventBus->Publish(AbilityTriggeredEvent{_defender.getName(), ABILITY_CRACKLE_FUR, GetAbilityName(ABILITY_CRACKLE_FUR)});
                _eventBus->Publish(LogMessageEvent{_defender.getName() + "の ぱちぱち毛で " + _attacker.getName() + "は しびれた！"});
            }
        }
    }
}

int AbilitySystem::TriggerLightGleaner(Character& _actor, EventBus* _eventBus)
{
    if (_actor.getAbility() != ABILITY_LIGHT_GLEANER || _actor.getState() == DEAD || _actor.getNowHP() <= 0)
    {
        return 0;
    }
    if (_actor.getNowHP() >= _actor.getMaxHP())
    {
        return 0;
    }

    const int healAmount = std::max(1, _actor.getMaxHP() * ABILITY_LIGHT_GLEANER_HEAL_PERCENT / 100);
    const int prevHp = _actor.getNowHP();
    _actor.healed(healAmount);
    const int actual = _actor.getNowHP() - prevHp;

    if (actual > 0 && _eventBus)
    {
        const Ivec2 pos = _actor.getDataPos();
        _eventBus->Publish(AbilityTriggeredEvent{_actor.getName(), ABILITY_LIGHT_GLEANER, GetAbilityName(ABILITY_LIGHT_GLEANER)});
        _eventBus->Publish(HealEvent{_actor.getName(), actual, _actor.getNowHP(), _actor.getMaxHP(), pos.x, pos.y});
        _eventBus->Publish(LogMessageEvent{
            _actor.getName() + "は 灯すくいで HPが " + std::to_string(actual) + "回復した！"
        });
    }
    return actual;
}

bool AbilitySystem::BlocksSleep(const Character& _target)
{
    return (_target.getAbility() == ABILITY_NIGHT_WATCH);
}

bool AbilitySystem::BlocksPoison(const Character& _target)
{
    return (_target.getAbility() == ABILITY_CLEAN_BLOOD);
}
