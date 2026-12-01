#pragma once

#include <functional>
#include <vector>

#include "Ivec2.h"
#include "Core/EventBus.h"
#include "GenerateDungeon/Const.h"
#include "GenerateDungeon/DungeonGenerationStrategy.h"
#include "GenerateDungeon/Enum.h"
#include "GenerateDungeon/Room.h"

/// @brief モンスターハウスの抽選・進入検知・一斉スポーンを管理するシステム
class MonsterHouse
{
public:
    using IsOccupiedFunc = std::function<bool(Ivec2)>;
    using SpawnEnemyFunc = std::function<void(Ivec2)>;

    MonsterHouse() = default;

    /// @brief フロア生成結果からモンスターハウス部屋を確率で設定する
    void InitFloor(int _floorNum, const IDungeonGenerationStrategy& _generator, Ivec2 _playerStartPos);

    /// @brief 部屋リストを直接渡して初期化する（テスト・汎用用途向け）
    void InitFloor(int _floorNum, const std::vector<Room>& _rooms, Ivec2 _playerStartPos, int _forcedChancePercent = -1);

    /// @brief 状態をリセットする
    void Reset();

    /// @brief プレイヤーがモンスターハウスに初進入したか判定し、進入時のみ敵を一斉配置する
    bool CheckAndTrigger(
        Ivec2 _playerPos,
        const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
        const IsOccupiedFunc& _isOccupied,
        const SpawnEnemyFunc& _spawnEnemyAt,
        EventBus* _eventBus
    );

    bool HasMonsterHouse() const { return mHasMonsterHouse; }
    bool IsTriggered() const { return mTriggered; }
    Room GetRoom() const { return mRoom; }
    bool IsInsideRoom(Ivec2 _pos) const;

private:
    bool mHasMonsterHouse = false;
    bool mTriggered = false;
    Room mRoom{};
};
