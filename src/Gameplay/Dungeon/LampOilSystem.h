#pragma once

#include "Core/EventBus.h"
#include "GenerateDungeon/Player.h"

/// @brief プレイヤーのランタンの油の減少・警告・油切れのダメージ・回復を管理するシステム
class LampOilSystem
{
public:
    LampOilSystem() = default;

    /// @brief ミッション開始時にターン経過カウンタと警告状態を初期化する
    void Reset();

    /// @brief OilRestoreEvent を購読し、道具からの油の残量回復を反映する
    void SubscribeTo(EventBus& _bus, Player& _player);

    /// @brief 1ターン終了時の油の残量減少・警告ログ・油切れのダメージを処理する
    void OnTurnEnd(Player& _player, EventBus* _eventBus);

    /// @brief 油の残量を回復し、ログを出力する（灯り油等の道具用）
    int RestoreOil(Player& _player, int _amount, EventBus* _eventBus);

    int GetTurnsSinceDecay() const { return mTurnsSinceDecay; }

    /// @brief 油が減る速さ（%）。100 がふつう
    void SetDrainPercent(int _percent) { mDrainPercent = _percent; }

private:
    void syncWarningFlags(int _oil);

    int mTurnsSinceDecay = 0;
    int mDrainPercent = 100;
    int mDrainCarry = 0;    // 100 たまるごとに、減るまでの時間が1ターン進む
    bool mWarned20 = false;
    bool mWarned10 = false;
    bool mWarned0 = false;
};
