#pragma once

#include <functional>
#include <vector>

#include "Ivec2.h"
#include "Core/EventBus.h"
#include "GenerateDungeon/Const.h"
#include "GenerateDungeon/Enum.h"

struct HiddenItemEntry
{
    ITEM_TYPE type = ITEM_HEAL_SMALL;
    Ivec2 pos{0, 0};
};

/// @brief キラキラ表示なしの隠しアイテム配置と「さがす」/待機での発見を管理するシステム
class HiddenItemSystem
{
public:
    using RandomPosFunc = std::function<Ivec2()>;
    using RevealItemFunc = std::function<void(ITEM_TYPE, Ivec2)>;

    HiddenItemSystem() = default;

    /// @brief フロア開始時に隠しアイテムを配置する（階段・開始位置・通常アイテム等は除外）
    void InitFloor(
        int _floorNum,
        const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
        const std::vector<Ivec2>& _forbiddenPositions,
        const RandomPosFunc& _getRandomPos
    );

    /// @brief テスト・手動追加用
    void AddHiddenItem(ITEM_TYPE _type, Ivec2 _pos);

    /// @brief 周囲（8方向+足元）の隠しアイテムを確率で発見し、コールバック経由で通常アイテムへ変換する
    int TryRevealAdjacent(
        Ivec2 _centerPos,
        int _chancePercent,
        const RevealItemFunc& _onReveal,
        EventBus* _eventBus
    );

    void Clear();
    const std::vector<HiddenItemEntry>& GetHiddenItems() const { return mHiddenItems; }

private:
    bool hasHiddenItemAt(Ivec2 _pos) const;

    std::vector<HiddenItemEntry> mHiddenItems;
};
