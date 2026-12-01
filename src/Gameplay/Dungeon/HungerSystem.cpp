#include "Gameplay/Dungeon/HungerSystem.h"

#include "Core/GameEvents.h"
#include "GenerateDungeon/Const.h"

void HungerSystem::Reset()
{
    mTurnsSinceDecay = 0;
    mWarned20 = false;
    mWarned10 = false;
    mWarned0 = false;
}

void HungerSystem::SubscribeTo(EventBus& _bus, Player& _player)
{
    _bus.Subscribe<BellyRestoreEvent>([this, &_bus, &_player](const BellyRestoreEvent& _evt)
    {
        RestoreBelly(_player, _evt.amount, &_bus);
    });
}

void HungerSystem::syncWarningFlags(int _belly)
{
    if (_belly > HUNGER_WARNING_LOW)
    {
        mWarned20 = false;
    }
    if (_belly > HUNGER_WARNING_CRITICAL)
    {
        mWarned10 = false;
    }
    if (_belly > 0)
    {
        mWarned0 = false;
    }
}

void HungerSystem::OnTurnEnd(Player& _player, EventBus* _eventBus)
{
    if (_player.getState() == DEAD)
    {
        return;
    }

    syncWarningFlags(_player.getBelly());

    ++mTurnsSinceDecay;
    if (mTurnsSinceDecay >= HUNGER_DECAY_INTERVAL)
    {
        mTurnsSinceDecay = 0;
        if (_player.getBelly() > 0)
        {
            const int nextBelly = _player.getBelly() - 1;
            _player.setBelly(nextBelly);

            if (nextBelly == 0 && !mWarned0)
            {
                mWarned0 = true;
                mWarned10 = true;
                mWarned20 = true;
                if (_eventBus)
                {
                    _eventBus->Publish(LogMessageEvent{"おなかが ペコペコだ！ HPが減っていく！"});
                }
            }
            else if (nextBelly <= HUNGER_WARNING_CRITICAL && !mWarned10)
            {
                mWarned10 = true;
                mWarned20 = true;
                if (_eventBus)
                {
                    _eventBus->Publish(LogMessageEvent{"おなかが ペコペコだ！"});
                }
            }
            else if (nextBelly <= HUNGER_WARNING_LOW && !mWarned20)
            {
                mWarned20 = true;
                if (_eventBus)
                {
                    _eventBus->Publish(LogMessageEvent{"おなかが すいてきた…"});
                }
            }
        }
    }

    if (_player.isStarving())
    {
        const int dmg = _player.applyDirectDamage(HUNGER_STARVE_DAMAGE, false);
        if (_eventBus && dmg > 0)
        {
            _eventBus->Publish(LogMessageEvent{"おなかが ペコペコで HPが " + std::to_string(dmg) + " へった！"});
        }
    }
}

int HungerSystem::RestoreBelly(Player& _player, int _amount, EventBus* _eventBus)
{
    const int restored = _player.restoreBelly(_amount);
    syncWarningFlags(_player.getBelly());
    if (_eventBus && restored > 0)
    {
        _eventBus->Publish(LogMessageEvent{"おなかが " + std::to_string(restored) + " 回復した！"});
    }
    return restored;
}
