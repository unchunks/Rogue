#pragma once

#include <memory>
#include "ICommand.h"
#include "../Systems/CombatSystem.h"

// プレイヤーの方向移動・前方の敵への攻撃（Bump Attack）コマンド
class MoveOrAttackCommand : public ICommand
{
public:
    explicit MoveOrAttackCommand(DIRECTION direction)
        : mDirection(direction)
    {
    }

    bool Execute(DungeonContext& context) override
    {
        context.turnCounter++;
        context.player.isMoved = true;
        context.player.setDir(mDirection);

        Ivec2 frontPos = context.player.getFrontDataPos();
        Enemy* targetEnemy = context.FindEnemyAt(frontPos);

        if (context.player.onTileCenter() && targetEnemy != nullptr)
        {
            // 攻撃実行
            CombatSystem::ExecuteAttack(context.player, *targetEnemy, context.eventBus);
        }
        else
        {
            // 移動処理
            std::vector<Character> otherChars;
            for (const auto& enemy : context.enemies)
            {
                otherChars.push_back(static_cast<Character>(enemy));
            }
            context.player.move(context.tileSet, otherChars);
        }

        // 自然回復判定: おなかが空っぽの時は回復しない
        if (!context.player.isStarving() && (!context.player.isMoved || context.turnCounter % 3 == 0))
        {
            CombatSystem::ProcessHeal(context.player, 1, context.eventBus);
        }

        return true;
    }

private:
    DIRECTION mDirection;
};

// 待機（足踏み）コマンド
class WaitCommand : public ICommand
{
public:
    bool Execute(DungeonContext& context) override
    {
        context.turnCounter++;
        context.player.isMoved = false;

        // 足踏み時はおなかが空っぽでなければ1回復
        if (!context.player.isStarving())
        {
            CombatSystem::ProcessHeal(context.player, 1, context.eventBus);
        }

        return true;
    }
};

// 周囲のワナ・隠しアイテムをさぐるコマンド（P8）
class SearchCommand : public ICommand
{
public:
    bool Execute(DungeonContext& context) override
    {
        context.turnCounter++;
        context.player.isMoved = false;
        return true;
    }
};
