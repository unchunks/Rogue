#pragma once

#include <memory>
#include <stdexcept>

#include "AreaDivide.h"
#include "Hall.h"
#include "RRA.h"
#include "Enum.h"

// GoF Strategy:
// ダンジョン生成アルゴリズムを共通インターフェースで扱う。
// Dungeon は「どの生成方式か」を意識せず、generate()/getRoom() 等だけを使う。
class IDungeonGenerationStrategy
{
public:
    virtual ~IDungeonGenerationStrategy() = default;

    virtual const char* name() const = 0;
    virtual void generate() = 0;
    virtual void copyTo(CELL_TYPE floor[FLOOR_H][FLOOR_W]) const = 0;
    virtual int roomCount() const = 0;
    virtual Room roomAt(int index) const = 0;
    virtual Ivec2 randomFloorDataPos() = 0;
};

template <class TGenerator>
class DungeonGenerationStrategy final : public IDungeonGenerationStrategy
{
public:
    explicit DungeonGenerationStrategy(const char* strategyName)
        : mName(strategyName)
    {
    }

    const char* name() const override
    {
        return mName;
    }

    void generate() override
    {
        mGenerator.generate();
    }

    void copyTo(CELL_TYPE floor[FLOOR_H][FLOOR_W]) const override
    {
        for (int y = 0; y < FLOOR_H; y++)
            for (int x = 0; x < FLOOR_W; x++)
                floor[y][x] = mGenerator.buff[y + 1][x + 1];
    }

    int roomCount() const override
    {
        return mGenerator.getRoomNum();
    }

    Room roomAt(int index) const override
    {
        return mGenerator.getRoom(index);
    }

    Ivec2 randomFloorDataPos() override
    {
        return mGenerator.getRandomFloorDataPos();
    }

private:
    const char* mName;
    TGenerator mGenerator;
};

/// @brief 階の地形のつくり
enum class FLOOR_LAYOUT
{
    PATHS,  // 石畳の道（部屋と通路）
    CAVE,   // けもの道（入り組んだ洞窟）
    HALL,   // 大きな広間
    HOLLOW  // 小さな休み場
};

// 生成方式の生成責務を一箇所に集める Factory。
// 新しい生成方式を追加するときは Dungeon 本体ではなくここを拡張する。
class DungeonGenerationStrategyFactory
{
public:
    static std::unique_ptr<IDungeonGenerationStrategy> create(SCENE scene)
    {
        switch (scene)
        {
        case DUNGEON_AREA_DIVIDE:
            return create(FLOOR_LAYOUT::PATHS);
        case DUNGEON_RRA:
            return create(FLOOR_LAYOUT::CAVE);
        default:
            throw std::invalid_argument("Scene is not a dungeon generation scene");
        }
    }

    static std::unique_ptr<IDungeonGenerationStrategy> create(FLOOR_LAYOUT layout)
    {
        switch (layout)
        {
        case FLOOR_LAYOUT::CAVE:
            return std::make_unique<DungeonGenerationStrategy<RRA>>("RRA");
        case FLOOR_LAYOUT::HALL:
            return std::make_unique<DungeonGenerationStrategy<GreatHall>>("GreatHall");
        case FLOOR_LAYOUT::HOLLOW:
            return std::make_unique<DungeonGenerationStrategy<RestHollow>>("RestHollow");
        case FLOOR_LAYOUT::PATHS:
        default:
            return std::make_unique<DungeonGenerationStrategy<AreaDivide>>("AreaDivide");
        }
    }
};
