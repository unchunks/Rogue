#pragma once

#include <functional>
#include <string>
#include <vector>

#include "Ivec2.h"
#include "Core/EventBus.h"
#include "Gameplay/Items/ItemInventory.h"
#include "GenerateDungeon/Const.h"
#include "GenerateDungeon/Enemy.h"
#include "GenerateDungeon/Enum.h"
#include "GenerateDungeon/Item.h"
#include "GenerateDungeon/Player.h"
#include "GenerateDungeon/Room.h"

struct ItemUseContext
{
    Player& player;
    std::vector<Enemy>& enemies;
    const CELL_TYPE (*floor)[FLOOR_W] = nullptr;
    const std::vector<Room>& rooms;
    std::vector<Item>& floorItems;
    ItemInventory& inventory;
    EventBus* eventBus = nullptr;
    int currentFloor = 1;
    int totalFloors = LAST_FLOOR;
    std::function<Ivec2()> getRandomPos = nullptr;
    std::function<int(int)> restoreOil = nullptr;
    std::function<void()> revealMap = nullptr;            // 星図: この階の地図を明かす
    std::function<void(int)> healPartners = nullptr;      // みんなの鍋: 同行している仲間を回復する
    std::function<bool(Ivec2&)> findLostOne = nullptr;    // 呼び子の笛: 近くの迷い子に隣りあう場所を探す
};

struct ItemUseResult
{
    bool consumedTurn = false;
    bool advanceFloor = false;
    bool escapeDungeon = false;
    bool checkFloorPickups = false;
};

/// @brief 道具使用・効果適用・ドロップ・生成テーブルを担当するシステム
class ItemSystem
{
public:
    /// @brief バッグ内の指定道具を使用する
    static ItemUseResult UseItem(ITEM_TYPE _type, ItemUseContext& _ctx);

    /// @brief バッグ内の道具を1個足元に捨てる（1ターン消費）
    static bool DropItem(
        ITEM_TYPE _type,
        ItemInventory& _inventory,
        std::vector<Item>& _floorItems,
        Ivec2 _pos,
        EventBus* _eventBus = nullptr
    );

    /// @brief プレイヤーが倒れたときに「命の火種」があれば自動消費して復活させる
    static bool TryConsumeLifeEmber(
        Player& _player,
        ItemInventory& _inventory,
        EventBus* _eventBus = nullptr
    );

    /// @brief 足元の道具を拾う（ルクは _collectedCoins に加算、袋満杯時は床に残す）
    static bool PickUpAt(
        Ivec2 _pos,
        std::vector<Item>& _floorItems,
        ItemInventory& _inventory,
        int& _collectedCoins,
        EventBus* _eventBus = nullptr,
        double _coinMultiplier = 1.0
    );

    /// @brief 階層と乱数(0..99)からドロップ道具種別を抽選する
    static ITEM_TYPE RollFloorItemType(int _floorNum, int _roll100);

    /// @brief 種別に応じた個数（羽矢の本数・ルクの金額等）を決定する
    static int RollItemAmount(ITEM_TYPE _type);

    /// @brief 指定階層のフロア道具一覧を生成する
    static std::vector<Item> GenerateFloorItems(
        int _floorNum,
        const std::function<Ivec2()>& _getRandomPos
    );

    /// @brief 敵撃破時のドロップ抽選を行い、当選すれば床に配置する
    static bool TryDropEnemyItem(
        int _floorNum,
        Ivec2 _pos,
        std::vector<Item>& _floorItems,
        const std::string& _enemyName,
        EventBus* _eventBus = nullptr,
        int _bonusPercent = 0
    );

    /// @brief 2座標が同じ部屋内にあるか判定する
    static bool IsInSameRoom(Ivec2 _a, Ivec2 _b, const std::vector<Room>& _rooms);
};
