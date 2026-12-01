#include "TurnSystem.h"
#include "EnemyAIController.h"
#include "CombatSystem.h"
#include "Gameplay/Skills/AbilitySystem.h"

TurnSystem::TurnSystem()
    : mPhase(TurnPhase::PLAYER_INPUT)
    , mTurnCount(0)
{
}

void TurnSystem::Reset()
{
    mPhase = TurnPhase::PLAYER_INPUT;
    mTurnCount = 0;
    mSwiftBonusUsed = false;
}

void TurnSystem::StartPlayerTurn()
{
    mPhase = TurnPhase::PLAYER_INPUT;
}

void TurnSystem::OnPlayerActionStarted()
{
    mTurnCount++;
    mPhase = TurnPhase::PLAYER_ACTING;
}

void TurnSystem::Update(
    Player& player,
    std::vector<Enemy>& enemies,
    const std::vector<Tile>& tileSet,
    CELL_TYPE floor[FLOOR_H][FLOOR_W],
    RandomGoalFunc getRandomGoal,
    RespawnFunc respawnEnemy,
    EventBus* eventBus)
{
    if (player.getState() == DEAD)
    {
        mPhase = TurnPhase::GAME_OVER;
        return;
    }

    if (mPhase == TurnPhase::PLAYER_ACTING)
    {
        // プレイヤーの移動中処理
        if (!player.onTileCenter())
        {
            std::vector<Character> otherChars;
            for (const auto& enemy : enemies)
            {
                otherChars.push_back(static_cast<Character>(enemy));
            }
            player.move(tileSet, otherChars);
        }

        // タイル中央に到着したか
        if (player.onTileCenter())
        {
            player.isMoved = false;
            player.tickSpecialCooldown();

            // 階段判定
            Ivec2 playerPos = player.getDataPos();
            if (floor[playerPos.y][playerPos.x] == STEP)
            {
                mSwiftBonusUsed = false;
                mPhase = TurnPhase::FLOOR_CLEARED;
                return;
            }

            // P4: すばやさのタネ、または P3-4: 特性「すばやい」による追加行動（1ターン1回まで）
            if (!mSwiftBonusUsed && player.isSpeedBoosted())
            {
                mSwiftBonusUsed = true;
                mPhase = TurnPhase::PLAYER_INPUT;
                if (eventBus)
                {
                    eventBus->Publish(LogMessageEvent{"ばいそくで もう1かい こうどうできる！"});
                }
                return;
            }
            if (!mSwiftBonusUsed && AbilitySystem::RollSwiftExtraAction(player))
            {
                mSwiftBonusUsed = true;
                mPhase = TurnPhase::PLAYER_INPUT;
                if (eventBus)
                {
                    eventBus->Publish(AbilityTriggeredEvent{
                        player.getName(),
                        ABILITY_SWIFT,
                        AbilitySystem::GetAbilityName(ABILITY_SWIFT)
                    });
                    eventBus->Publish(LogMessageEvent{"すばやいで もう一度 行動できる！"});
                }
                return;
            }
            mSwiftBonusUsed = false;
            if (player.isSpeedBoosted())
            {
                player.tickSpeedBoost();
                if (!player.isSpeedBoosted() && eventBus)
                {
                    eventBus->Publish(LogMessageEvent{"すばやさの こうかが きれた！"});
                }
            }

            // 敵ターンの開始
            mPhase = TurnPhase::ENEMY_ACTING;
            for (auto& e : enemies)
            {
                e.isMoved = true;
            }
        }
    }
    else if (mPhase == TurnPhase::ENEMY_ACTING)
    {
        bool allEnemiesOnCenter = true;

        for (auto& enemy : enemies)
        {
            EnemyAIController::UpdateEnemy(enemy, player, enemies, tileSet, floor, getRandomGoal, eventBus);

            if (enemy.onTileCenter())
            {
                enemy.isMoved = false;
            }
            else
            {
                allEnemiesOnCenter = false;
            }
        }

        // 全ての敵が行動完了（タイル中央に到着）したら
        if (allEnemiesOnCenter)
        {
            for (auto& enemy : enemies)
            {
                if (enemy.getState() != DEAD)
                {
                    enemy.tickSpecialCooldown();
                }
            }

            // 倒された敵のEXP付与・撃破イベント通知・リスポーン
            for (auto& enemy : enemies)
            {
                if (enemy.getState() == DEAD)
                {
                    if (eventBus)
                    {
                        const Ivec2 pos = enemy.getDataPos();
                        eventBus->Publish(EnemyDefeatedEvent{
                            enemy.ID,
                            enemy.getName(),
                            enemy.EXP,
                            pos.x,
                            pos.y
                        });
                    }
                    if (IN_MISSION_EXP_ENABLED)
                    {
                        CombatSystem::ProcessExpGain(player, enemy.EXP, eventBus);
                    }
                    enemy = respawnEnemy(enemy.ID);
                }
            }

            // プレイヤーターンへ移行
            if (player.getState() == DEAD)
            {
                mPhase = TurnPhase::GAME_OVER;
            }
            else
            {
                mPhase = TurnPhase::PLAYER_INPUT;
            }
        }
    }
}
