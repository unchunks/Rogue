#include "Core/AudioSystem.h"

void AudioSystem::SetResources(ResourceManager* _resources)
{
    mResources = _resources;
}

void AudioSystem::SubscribeTo(EventBus& _bus)
{
    _bus.Subscribe<CombatEvent>([this](const CombatEvent& evt)
    {
        if (evt.isCritical)
        {
            PlaySE(SoundEffect::CRITICAL_HIT);
        }
        else if (evt.defenderDied && !evt.targetIsPlayer)
        {
            PlaySE(SoundEffect::ENEMY_DEFEATED);
        }
        else
        {
            PlaySE(SoundEffect::ATTACK);
        }

        if (evt.defenderDied && !evt.targetIsPlayer)
        {
            mLastCombatDefeatTick = SDL_GetTicks();
        }
    });

    _bus.Subscribe<EnemyDefeatedEvent>([this](const EnemyDefeatedEvent&)
    {
        Uint32 now = SDL_GetTicks();
        if (now - mLastCombatDefeatTick > 50)
        {
            PlaySE(SoundEffect::ENEMY_DEFEATED);
        }
    });

    _bus.Subscribe<HealEvent>([this](const HealEvent& evt)
    {
        // 自動微回復(+1)での連打音を防ぎ、アイテム・わざ回復で再生
        if (evt.amount > 1)
        {
            PlaySE(SoundEffect::HEAL);
        }
    });

    _bus.Subscribe<RescueEvent>([this](const RescueEvent&)
    {
        PlaySE(SoundEffect::RESCUE);
    });

    _bus.Subscribe<ItemPickupEvent>([this](const ItemPickupEvent&)
    {
        PlaySE(SoundEffect::ITEM_PICKUP);
    });

    _bus.Subscribe<FloorTransitionEvent>([this](const FloorTransitionEvent& evt)
    {
        if (evt.currentFloor > 1)
        {
            PlaySE(SoundEffect::STAIRS);
        }
    });

    _bus.Subscribe<LevelUpEvent>([this](const LevelUpEvent&)
    {
        PlaySE(SoundEffect::LEVEL_UP);
    });

    _bus.Subscribe<TrapTriggeredEvent>([this](const TrapTriggeredEvent&)
    {
        PlaySE(SoundEffect::ATTACK);
    });

    _bus.Subscribe<MonsterHouseEvent>([this](const MonsterHouseEvent&)
    {
        PlaySE(SoundEffect::CRITICAL_HIT);
    });
}

void AudioSystem::PlaySE(SoundEffect _se)
{
    if (!mResources)
    {
        return;
    }

    mResources->PlaySound(getSoundFile(_se), getSoundVolume(_se));
}

void AudioSystem::OnSceneChanged(ResourceManager& _resources, SCENE _scene)
{
    switch (_scene)
    {
    case START:
    case HOME:
    case DUNGEON_MENU:
        _resources.PlayMusic("BGM.mp3", -1);
        break;
    case DUNGEON_AREA_DIVIDE:
    case DUNGEON_RRA:
        _resources.PlayMusic("dungeon.ogg", -1);
        break;
    case CONGRATULATIONS:
    case GAME_OVER:
    default:
        _resources.StopMusic();
        break;
    }
}

const char* AudioSystem::getSoundFile(SoundEffect _se)
{
    switch (_se)
    {
    case SoundEffect::ATTACK:
    case SoundEffect::CRITICAL_HIT:
    case SoundEffect::ENEMY_DEFEATED:
    case SoundEffect::HEAL:
    case SoundEffect::RESCUE:
    case SoundEffect::ITEM_PICKUP:
    case SoundEffect::STAIRS:
    case SoundEffect::LEVEL_UP:
    default:
        return "click.mp3";
    }
}

int AudioSystem::getSoundVolume(SoundEffect _se)
{
    switch (_se)
    {
    case SoundEffect::ATTACK:
        return 72;
    case SoundEffect::CRITICAL_HIT:
        return 128;
    case SoundEffect::ENEMY_DEFEATED:
        return 108;
    case SoundEffect::HEAL:
        return 64;
    case SoundEffect::RESCUE:
        return 118;
    case SoundEffect::ITEM_PICKUP:
        return 82;
    case SoundEffect::STAIRS:
        return 96;
    case SoundEffect::LEVEL_UP:
        return 128;
    default:
        return 96;
    }
}
