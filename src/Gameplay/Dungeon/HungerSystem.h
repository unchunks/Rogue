#pragma once

#include "Core/EventBus.h"
#include "GenerateDungeon/Player.h"

/// @brief プレイヤーのおなか（満腹度）の減少・警告・空腹ダメージ・回復を管理するシステム
class HungerSystem
{
public:
    HungerSystem() = default;

    /// @brief ミッション開始時にターン経過カウンタと警告状態を初期化する
    void Reset();

    /// @brief BellyRestoreEvent を購読し、アイテムからの満腹度回復を反映する
    void SubscribeTo(EventBus& _bus, Player& _player);

    /// @brief 1ターン終了時の満腹度減少・警告ログ・空腹ダメージを処理する
    void OnTurnEnd(Player& _player, EventBus* _eventBus);

    /// @brief 満腹度を回復し、ログを出力する（リンゴ等のアイテム用）
    int RestoreBelly(Player& _player, int _amount, EventBus* _eventBus);

    int GetTurnsSinceDecay() const { return mTurnsSinceDecay; }

private:
    void syncWarningFlags(int _belly);

    int mTurnsSinceDecay = 0;
    bool mWarned20 = false;
    bool mWarned10 = false;
    bool mWarned0 = false;
};
