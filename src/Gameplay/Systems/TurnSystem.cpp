#include "TurnSystem.h"
#include "EnemyAIController.h"
#include "CombatSystem.h"

TurnSystem::TurnSystem()
    : mPhase(TurnPhase::PLAYER_INPUT)
    , mTurnCount(0)
{
}

void TurnSystem::Reset()
{
    mPhase = TurnPhase::PLAYER_INPUT;
    mTurnCount = 0;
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
                mPhase = TurnPhase::FLOOR_CLEARED;
                return;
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

            // 倒された敵のEXP付与とリスポーン
            for (auto& enemy : enemies)
            {
                if (enemy.getState() == DEAD)
                {
                    CombatSystem::ProcessExpGain(player, enemy.EXP, eventBus);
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
