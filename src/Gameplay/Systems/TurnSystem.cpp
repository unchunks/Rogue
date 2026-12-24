#include "TurnSystem.h"

#include <algorithm>

#include "EnemyAIController.h"
#include "CombatSystem.h"
#include "Gameplay/Party/PartnerAIController.h"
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
    mQuickStepBonusUsed = false;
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
    EventBus* eventBus,
    std::vector<Partner>* partners)
{
    if (PartnerAIController::IsPartyDefeated(player))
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
                if (enemy.getState() != DEAD)
                {
                    otherChars.push_back(static_cast<Character>(enemy));
                }
            }
            if (partners != nullptr)
            {
                for (const auto& partner : *partners)
                {
                    if (partner.getState() != DEAD)
                    {
                        otherChars.push_back(static_cast<Character>(partner));
                    }
                }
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
            const bool sealed = std::any_of(enemies.begin(), enemies.end(), [](const Enemy& _enemy) {
                return _enemy.isBoss() && _enemy.getState() != DEAD;
            });
            const bool onStairs = (floor[playerPos.y][playerPos.x] == STEP);
            const std::string lockReason = sealed ? "階段は 主の気配に ふさがれている！" : mStairsLock;
            if (onStairs && !lockReason.empty() && eventBus)
            {
                eventBus->Publish(LogMessageEvent{lockReason});
            }
            if (onStairs && lockReason.empty())
            {
                mQuickStepBonusUsed = false;
                mPhase = TurnPhase::FLOOR_CLEARED;
                return;
            }

            // はやて飴、または 気質「駆け足」による追加行動（1ターン1回まで）
            if (!mQuickStepBonusUsed && player.isSpeedBoosted())
            {
                mQuickStepBonusUsed = true;
                mPhase = TurnPhase::PLAYER_INPUT;
                if (eventBus)
                {
                    eventBus->Publish(LogMessageEvent{"風に のって もう一度 動ける！"});
                }
                return;
            }
            if (!mQuickStepBonusUsed && AbilitySystem::RollQuickStepExtraAction(player))
            {
                mQuickStepBonusUsed = true;
                mPhase = TurnPhase::PLAYER_INPUT;
                if (eventBus)
                {
                    eventBus->Publish(AbilityTriggeredEvent{
                        player.getName(),
                        ABILITY_QUICK_STEP,
                        AbilitySystem::GetAbilityName(ABILITY_QUICK_STEP)
                    });
                    eventBus->Publish(LogMessageEvent{"駆け足で もう一度 動ける！"});
                }
                return;
            }
            mQuickStepBonusUsed = false;
            if (player.isSpeedBoosted())
            {
                player.tickSpeedBoost();
                if (!player.isSpeedBoosted() && eventBus)
                {
                    eventBus->Publish(LogMessageEvent{"追い風が やんだ！"});
                }
            }

            // 味方フェイズ（灯守行動後に各パートナーが行動）
            if (partners != nullptr)
            {
                for (auto& partner : *partners)
                {
                    PartnerAIController::UpdatePartner(partner, player, *partners, enemies, floor, eventBus);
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
            EnemyAIController::UpdateEnemy(enemy, player, enemies, tileSet, floor, getRandomGoal, eventBus, partners);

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
                    if (enemy.tickPoison())
                    {
                        const int pDmg = enemy.applyDirectDamage(TRAP_POISON_DAMAGE, false);
                        if (eventBus && pDmg > 0)
                        {
                            const Ivec2 ePos = enemy.getDataPos();
                            eventBus->Publish(CombatEvent{
                                "どく",
                                enemy.getName(),
                                pDmg,
                                enemy.getState() == DEAD,
                                false,
                                false,
                                ePos.x,
                                ePos.y
                            });
                            eventBus->Publish(LogMessageEvent{
                                enemy.getName() + "は どくで " + std::to_string(pDmg) + "のダメージを受けた！"
                            });
                            if (enemy.getState() == DEAD)
                            {
                                eventBus->Publish(LogMessageEvent{enemy.getName() + "を倒した！"});
                            }
                        }
                    }
                }
            }

            // パートナーのどくダメージ処理
            if (partners != nullptr)
            {
                for (auto& partner : *partners)
                {
                    if (partner.getState() != DEAD && partner.tickPoison())
                    {
                        const int pDmg = partner.applyDirectDamage(TRAP_POISON_DAMAGE, false);
                        if (eventBus && pDmg > 0)
                        {
                            const Ivec2 pPos = partner.getDataPos();
                            eventBus->Publish(CombatEvent{
                                "どく",
                                partner.getName(),
                                pDmg,
                                partner.getState() == DEAD,
                                false,
                                true,
                                pPos.x,
                                pPos.y
                            });
                            eventBus->Publish(LogMessageEvent{
                                partner.getName() + "は どくで " + std::to_string(pDmg) + "のダメージを受けた！"
                            });
                        }
                    }
                }
            }

            // 倒れたパートナーへのログ通知（ミッションは灯守生存なら継続）
            if (partners != nullptr)
            {
                for (auto& partner : *partners)
                {
                    if (partner.getState() == DEAD && !partner.hasLoggedFaint())
                    {
                        partner.markFaintLogged();
                        if (eventBus)
                        {
                            const Ivec2 pPos = partner.getDataPos();
                            eventBus->Publish(LogMessageEvent{partner.getName() + "は たおれた…"});
                            eventBus->Publish(PartnerFaintedEvent{partner.getName(), pPos.x, pPos.y});
                        }
                    }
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
                            pos.y,
                            enemy.getEnemyType()
                        });
                    }
                    if (IN_MISSION_EXP_ENABLED)
                    {
                        CombatSystem::ProcessExpGain(player, enemy.EXP, eventBus);
                    }
                    if (!enemy.isBoss())
                    {
                        enemy = respawnEnemy(enemy.ID);
                    }
                }
            }
            // ボスは一度倒したら戻ってこない
            enemies.erase(std::remove_if(enemies.begin(), enemies.end(), [](const Enemy& _enemy) {
                return _enemy.isBoss() && _enemy.getState() == DEAD;
            }), enemies.end());

            // プレイヤーターンへ移行（灯守が倒れた場合のみ敗北）
            if (PartnerAIController::IsPartyDefeated(player))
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
