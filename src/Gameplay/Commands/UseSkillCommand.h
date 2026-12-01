#pragma once

#include "Gameplay/Commands/ICommand.h"
#include "Gameplay/Skills/SkillSystem.h"

/// @brief プレイヤーのわざスロット（0..3）を使用するコマンド
class UseSkillCommand : public ICommand
{
public:
    explicit UseSkillCommand(int _slotIndex)
        : mSlotIndex(_slotIndex)
    {
    }

    bool Execute(DungeonContext& _context) override
    {
        if (SkillSystem::ExecutePlayerSkill(
                mSlotIndex,
                _context.player,
                _context.enemies,
                _context.floor,
                _context.eventBus,
                _context.partners))
        {
            _context.turnCounter++;
            return true;
        }
        return false;
    }

private:
    int mSlotIndex;
};
