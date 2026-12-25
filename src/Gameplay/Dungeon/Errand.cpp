#include "Gameplay/Dungeon/Errand.h"

#include <algorithm>

#include "GenerateDungeon/Const.h"

Errand Errand::Create(const Mission& _mission, bool _hasPartners, unsigned _roll)
{
    Errand errand;
    if (_mission.isEndless())
    {
        return errand;
    }
    const int floors = _mission.getFloorCount();
    const int threat = _mission.getTraits().threat;

    errand.mType = static_cast<ERRAND_TYPE>(1 + _roll % (ERRAND_TYPE_COUNT - 1));
    // その依頼では果たしようのないものは、べつのことづてに替える
    if (errand.mType == ERRAND_NAMED && (floors < REST_FLOOR_MIN_FLOORS || _mission.getTraits().bossRush))
    {
        errand.mType = ERRAND_COINS;
    }
    if (errand.mType == ERRAND_TOGETHER && !_hasPartners)
    {
        errand.mType = ERRAND_SHADOWS;
    }
    errand.mReward = ERRAND_REWARD_BASE + floors * ERRAND_REWARD_PER_FLOOR + threat * ERRAND_REWARD_PER_THREAT;

    switch (errand.mType)
    {
    case ERRAND_SHADOWS: errand.mGoal = 4 + floors * 2; break;
    case ERRAND_SWIFT:   errand.mGoal = ERRAND_SWIFT_PERCENT; break;
    case ERRAND_NAMED:   errand.mGoal = 1; break;
    case ERRAND_CAREFUL: errand.mGoal = floors / 4; break;
    case ERRAND_FRUGAL:  errand.mGoal = floors / 4; break;
    case ERRAND_WANDER:  errand.mGoal = std::max(2, floors / 2); break;
    case ERRAND_COINS:   errand.mGoal = 40 + floors * 20; break;
    case ERRAND_LAMPS:   errand.mGoal = 2 + floors * 2; break;
    default: break;
    }
    return errand;
}

void Errand::note(ERRAND_TYPE _type, int _amount)
{
    if (_type == mType)
    {
        mCount += _amount;
    }
}

int Errand::turnsToSpare(const Mission& _mission) const
{
    return _mission.getRemainingTurns() - _mission.getTurnLimit() * mGoal / 100;
}

bool Errand::isFulfilled(const Mission& _mission) const
{
    switch (mType)
    {
    case ERRAND_NONE:  return false;
    case ERRAND_SWIFT: return turnsToSpare(_mission) >= 0;
    default:           return isLimit() ? mCount <= mGoal : mCount >= mGoal;
    }
}

bool Errand::isBroken(const Mission& _mission) const
{
    return isActive() && (mType == ERRAND_SWIFT || isLimit()) && !isFulfilled(_mission);
}

std::string Errand::getText() const
{
    const std::string goal = std::to_string(mGoal);
    switch (mType)
    {
    case ERRAND_SHADOWS:  return "影を " + goal + "体 しずめてほしい";
    case ERRAND_SWIFT:    return "帰り火を " + goal + "%より多く のこして もどってほしい";
    case ERRAND_NAMED:    return "名うての影を しずめてほしい";
    case ERRAND_CAREFUL:  return mGoal == 0 ? "罠を ひとつも 踏まずに もどってほしい" : "踏む罠は " + goal + "つまでに してほしい";
    case ERRAND_FRUGAL:   return mGoal == 0 ? "道具を ひとつも 使わずに もどってほしい" : "使う道具は " + goal + "つまでに してほしい";
    case ERRAND_WANDER:   return "寄り道の場所を " + goal + "か所 たずねてほしい";
    case ERRAND_TOGETHER: return "仲間を だれも 倒れさせないでほしい";
    case ERRAND_COINS:    return "ルクを " + goal + " 拾ってきてほしい";
    case ERRAND_LAMPS:    return "消えた道灯を " + goal + "基 ともしてほしい";
    default:              return "";
    }
}

std::string Errand::getProgress(const Mission& _mission) const
{
    if (!isActive())
    {
        return "";
    }
    if (isBroken(_mission))
    {
        return "はたせず";
    }
    switch (mType)
    {
    case ERRAND_SHADOWS: return "影 " + std::to_string(std::min(mCount, mGoal)) + "/" + std::to_string(mGoal);
    case ERRAND_SWIFT:   return "余裕 " + std::to_string(turnsToSpare(_mission));
    case ERRAND_NAMED:   return isFulfilled(_mission) ? "はたした" : "名うての影";
    case ERRAND_CAREFUL: return "罠 あと" + std::to_string(mGoal - mCount);
    case ERRAND_FRUGAL:  return "道具 あと" + std::to_string(mGoal - mCount);
    case ERRAND_WANDER:  return "寄り道 " + std::to_string(std::min(mCount, mGoal)) + "/" + std::to_string(mGoal);
    case ERRAND_TOGETHER: return "仲間 無事";
    case ERRAND_COINS:   return "ルク " + std::to_string(std::min(mCount, mGoal)) + "/" + std::to_string(mGoal);
    case ERRAND_LAMPS:   return "道灯 " + std::to_string(std::min(mCount, mGoal)) + "/" + std::to_string(mGoal);
    default:             return "";
    }
}
