#include "Gameplay/Dungeon/LampOilSystem.h"

#include "Core/GameEvents.h"
#include "GenerateDungeon/Const.h"

void LampOilSystem::Reset()
{
    mTurnsSinceDecay = 0;
    mDrainPercent = 100;
    mDrainCarry = 0;
    mWarned20 = false;
    mWarned10 = false;
    mWarned0 = false;
}

void LampOilSystem::SubscribeTo(EventBus& _bus, Player& _player)
{
    _bus.Subscribe<OilRestoreEvent>([this, &_bus, &_player](const OilRestoreEvent& _evt)
    {
        RestoreOil(_player, _evt.amount, &_bus);
    });
}

void LampOilSystem::syncWarningFlags(int _oil)
{
    if (_oil > OIL_WARNING_LOW)
    {
        mWarned20 = false;
    }
    if (_oil > OIL_WARNING_CRITICAL)
    {
        mWarned10 = false;
    }
    if (_oil > 0)
    {
        mWarned0 = false;
    }
}

void LampOilSystem::OnTurnEnd(Player& _player, EventBus* _eventBus)
{
    if (_player.getState() == DEAD)
    {
        return;
    }

    syncWarningFlags(_player.getOil());

    mDrainCarry += mDrainPercent;
    mTurnsSinceDecay += mDrainCarry / 100;
    mDrainCarry %= 100;
    const int interval = (_player.getAbility() == ABILITY_OIL_SAVER)
        ? OIL_DECAY_INTERVAL * ABILITY_OIL_SAVER_INTERVAL_MULTIPLIER
        : OIL_DECAY_INTERVAL;
    if (mTurnsSinceDecay >= interval)
    {
        mTurnsSinceDecay = 0;
        if (_player.getOil() > 0)
        {
            const int nextOil = _player.getOil() - 1;
            _player.setOil(nextOil);

            if (nextOil == 0 && !mWarned0)
            {
                mWarned0 = true;
                mWarned10 = true;
                mWarned20 = true;
                if (_eventBus)
                {
                    _eventBus->Publish(LogMessageEvent{"ランタンの灯が 消えた！ 夜の冷たさが 体力を奪っていく！"});
                }
            }
            else if (nextOil <= OIL_WARNING_CRITICAL && !mWarned10)
            {
                mWarned10 = true;
                mWarned20 = true;
                if (_eventBus)
                {
                    _eventBus->Publish(LogMessageEvent{"ランタンの灯が 消えそうだ！"});
                }
            }
            else if (nextOil <= OIL_WARNING_LOW && !mWarned20)
            {
                mWarned20 = true;
                if (_eventBus)
                {
                    _eventBus->Publish(LogMessageEvent{"ランタンの油が 残り少ない…"});
                }
            }
        }
    }

    if (_player.isOutOfOil())
    {
        const int dmg = _player.applyDirectDamage(OIL_EMPTY_DAMAGE, false);
        if (_eventBus && dmg > 0)
        {
            _eventBus->Publish(LogMessageEvent{"夜の冷たさで HPが " + std::to_string(dmg) + " 減った！"});
        }
    }
}

int LampOilSystem::RestoreOil(Player& _player, int _amount, EventBus* _eventBus)
{
    const int restored = _player.restoreOil(_amount);
    syncWarningFlags(_player.getOil());
    if (_eventBus && restored > 0)
    {
        _eventBus->Publish(LogMessageEvent{"油が " + std::to_string(restored) + " 増えて 灯が明るくなった！"});
    }
    return restored;
}
