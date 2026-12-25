#pragma once

#include <functional>
#include <vector>

#include <SDL.h>

#include "Ivec2.h"
#include "Core/EventBus.h"
#include "Gameplay/Dungeon/Trap.h"
#include "GenerateDungeon/Const.h"
#include "GenerateDungeon/Enemy.h"
#include "GenerateDungeon/Enum.h"
#include "GenerateDungeon/Player.h"

/// @brief ダンジョン内のワナの配置・発動・発見・状態異常進行・描画を管理するシステム
class TrapSystem
{
public:
    using RandomPosFunc = std::function<Ivec2()>;
    using IsTileFreeFunc = std::function<bool(Ivec2)>;
    using SpawnEnemyFunc = std::function<void(Ivec2)>;

    TrapSystem() = default;

    /// @brief フロア開始時にワナを生成する（階段・迷い子・道具・開始位置は除外）
    void InitFloor(
        int _floorNum,
        const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
        const std::vector<Ivec2>& _forbiddenPositions,
        const RandomPosFunc& _getRandomPos,
        int _extra = 0
    );

    /// @brief 指定位置にワナを手動追加する（テスト用）
    void AddTrap(const Trap& _trap);

    /// @brief すべてのワナを見えるようにする
    void RevealAll();

    /// @brief 全ワナをクリアする
    void Clear();

    /// @brief プレイヤーが指定マスを踏んだ時にワナを発動する（敵は発動しない）
    bool OnPlayerSteppedOn(
        Ivec2 _pos,
        Player& _player,
        std::vector<Enemy>& _enemies,
        const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
        const RandomPosFunc& _findWarpTile,
        const IsTileFreeFunc& _isTileFreeForSpawn,
        const SpawnEnemyFunc& _spawnEnemyAt,
        EventBus* _eventBus
    );

    /// @brief ターン終了時にワナ由来の状態異常（どく）を進行させる
    void TickStatus(Player& _player, EventBus* _eventBus);

    /// @brief 指定位置の周囲（8方向+足元）にある未発見ワナを確率で発見する
    int TryRevealAdjacent(Ivec2 _centerPos, int _chancePercent, EventBus* _eventBus);

    /// @brief 発見済みのワナをタイル上に描画する
    void Render(SDL_Renderer* _renderer, const SDL_Rect& _camera) const;

    const std::vector<Trap>& GetTraps() const { return mTraps; }

private:
    bool hasTrapAt(Ivec2 _pos) const;
    void triggerTrapEffect(
        Trap& _trap,
        Player& _player,
        std::vector<Enemy>& _enemies,
        const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
        const RandomPosFunc& _findWarpTile,
        const IsTileFreeFunc& _isTileFreeForSpawn,
        const SpawnEnemyFunc& _spawnEnemyAt,
        EventBus* _eventBus
    );

    std::vector<Trap> mTraps;
};
