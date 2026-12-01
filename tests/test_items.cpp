#include <cassert>
#include <filesystem>
#include <iostream>
#include <random>
#include <vector>

#include "SDL2/SDL.h"
#include "Core/EventBus.h"
#include "Core/GameEvents.h"
#include "Gameplay/Items/ItemInventory.h"
#include "Gameplay/Items/ItemSystem.h"
#include "Gameplay/Pathfinding/AStarFinder.h"
#include "Gameplay/Skills/AbilitySystem.h"
#include "Gameplay/Skills/SkillSystem.h"
#include "Gameplay/Systems/EnemyAIController.h"
#include "Gameplay/Systems/TurnSystem.h"
#include "GenerateDungeon/Const.h"
#include "GenerateDungeon/Enemy.h"
#include "GenerateDungeon/Enum.h"
#include "GenerateDungeon/Item.h"
#include "GenerateDungeon/Mission.h"
#include "GenerateDungeon/Player.h"
#include "GenerateDungeon/Room.h"
#include "Meta/MetaSession.h"

// Stubs for global/static variables needed by Character.cpp and Tile.cpp
SDL_Renderer* gRenderer = nullptr;
LTexture gTileTexture;
SDL_Rect gTileClips[TOTAL_TILE_SPRITES];
std::random_device rd;
std::mt19937 random_engine(12345);
std::uniform_int_distribution<int> random_num(0, 32767);

namespace
{
void initOpenFloor(CELL_TYPE _floor[FLOOR_H][FLOOR_W], std::vector<Tile>& _tiles)
{
    for (int y = 0; y < FLOOR_H; ++y)
    {
        for (int x = 0; x < FLOOR_W; ++x)
        {
            _floor[y][x] = (x == 0 || y == 0 || x == FLOOR_W - 1 || y == FLOOR_H - 1) ? WALL_ALL : FLOOR;
        }
    }
    _tiles.clear();
    _tiles.reserve(TOTAL_TILES);
    for (int y = 0; y < FLOOR_H; ++y)
    {
        for (int x = 0; x < FLOOR_W; ++x)
        {
            _tiles.emplace_back(x * TILE_W, y * TILE_H, _floor[y][x]);
        }
    }
}
} // namespace

void test_inventory_add_remove_capacity()
{
    std::cout << "Testing ItemInventory add/remove/capacity..." << std::endl;

    ItemInventory inv;
    assert(inv.getCapacity() == BAG_CAPACITY);
    assert(inv.getUsedCapacity() == 0);
    assert(inv.getFreeCapacity() == BAG_CAPACITY);
    assert(!inv.isFull());

    // 通貨はバッグに入らない
    assert(!inv.add(ITEM_POKE_COIN, 50));
    assert(inv.getUsedCapacity() == 0);

    // 19個の通常アイテムを追加
    assert(inv.add(ITEM_ORAN_BERRY, 19));
    assert(inv.getCount(ITEM_ORAN_BERRY) == 19);
    assert(inv.getUsedCapacity() == 19);
    assert(inv.getFreeCapacity() == 1);

    // スタック可能なてつのトゲ(5本)は1枠のみ使用して20/20になる
    assert(inv.add(ITEM_IRON_THORN, 5));
    assert(inv.getCount(ITEM_IRON_THORN) == 5);
    assert(inv.getUsedCapacity() == 20);
    assert(inv.isFull());

    // すでに持っているてつのトゲへの追加は同枠にスタック可能
    assert(inv.add(ITEM_IRON_THORN, 3));
    assert(inv.getCount(ITEM_IRON_THORN) == 8);
    assert(inv.getUsedCapacity() == 20);

    // 満杯時は新規アイテムを追加できない
    assert(!inv.add(ITEM_APPLE, 1));
    assert(inv.getCount(ITEM_APPLE) == 0);

    // 削除で空きができる
    assert(inv.remove(ITEM_ORAN_BERRY, 2));
    assert(inv.getCount(ITEM_ORAN_BERRY) == 17);
    assert(inv.getUsedCapacity() == 18);
    assert(inv.add(ITEM_APPLE, 2));
    assert(inv.getUsedCapacity() == 20);

    // 所持数より多くは削除できない
    assert(!inv.remove(ITEM_APPLE, 3));
    assert(inv.getCount(ITEM_APPLE) == 2);

    // 配列ロードも上限を守る
    int raw[ITEM_TYPE_NUMBER] = {0};
    raw[ITEM_ORAN_BERRY] = 25;
    inv.loadFromArray(raw);
    assert(inv.getUsedCapacity() == BAG_CAPACITY);
    assert(inv.getCount(ITEM_ORAN_BERRY) == BAG_CAPACITY);

    std::cout << "[PASS] ItemInventory tests passed!" << std::endl;
}

void test_heal_amounts_and_pickup()
{
    std::cout << "Testing proportional heals and floor pickup..." << std::endl;

    // P4-1: maxHP 比例回復
    assert(Item::getHealAmountForType(ITEM_HEAL_SMALL, 120) == 40);
    assert(Item::getHealAmountForType(ITEM_HEAL_MEDIUM, 120) == 80);
    assert(Item::getHealAmountForType(ITEM_HEAL_LARGE, 120) == 120);
    assert(Item::getHealAmountForType(ITEM_ORAN_BERRY, 120) == 30);
    assert(Item::getHealAmountForType(ITEM_SITRUS_BERRY, 120) == 60);

    // 拾得（バッグ満杯時は床に残る、ポケはバッグ消費せず直接カウント）
    ItemInventory inv;
    inv.add(ITEM_HEAL_SMALL, BAG_CAPACITY);
    std::vector<Item> floorItems;
    floorItems.emplace_back(ITEM_ORAN_BERRY, Ivec2(5, 5));
    floorItems.emplace_back(ITEM_POKE_COIN, Ivec2(6, 6), 42);

    int coins = 0;
    EventBus bus;
    std::vector<std::string> logs;
    bus.Subscribe<LogMessageEvent>([&](const LogMessageEvent& e) {
        logs.push_back(e.message);
    });

    assert(!ItemSystem::PickUpAt(Ivec2(5, 5), floorItems, inv, coins, &bus));
    assert(floorItems.size() == 2); // 床に残る
    assert(!logs.empty() && logs.back().find("いっぱい") != std::string::npos);

    assert(ItemSystem::PickUpAt(Ivec2(6, 6), floorItems, inv, coins, &bus));
    assert(coins == 42);
    assert(floorItems.size() == 1);

    std::cout << "[PASS] Proportional heal and pickup tests passed!" << std::endl;
}

void test_item_effects_and_reviver_and_speed()
{
    std::cout << "Testing item effects (berries, apples, seeds, orbs, iron thorn)..." << std::endl;

    CELL_TYPE floor[FLOOR_H][FLOOR_W];
    std::vector<Tile> tiles;
    initOpenFloor(floor, tiles);

    Player player(0, 0, 120, 20, 20);
    player.setDataPos(Ivec2(10, 10));
    player.setDir(RIGHT);

    std::vector<Room> rooms;
    rooms.emplace_back(8, 8, 6, 6);   // プレイヤーがいる部屋 (x:8..13, y:8..13)
    rooms.emplace_back(20, 20, 6, 6); // 別の部屋

    std::vector<Enemy> enemies;
    enemies.emplace_back(YUMMY, 0); // HP 100, 正面 (11,10)
    enemies[0].setDataPos(Ivec2(11, 10));
    enemies.emplace_back(YUMMY, 1); // 同室内 (12,12)
    enemies[1].setDataPos(Ivec2(12, 12));
    enemies.emplace_back(YUMMY, 2); // 別室 (22,22)
    enemies[2].setDataPos(Ivec2(22, 22));

    std::vector<Item> floorItems;
    ItemInventory inv;
    EventBus bus;
    std::vector<std::string> logs;
    bus.Subscribe<LogMessageEvent>([&](const LogMessageEvent& e) {
        logs.push_back(e.message);
    });

    ItemUseContext ctx{
        player,
        enemies,
        floor,
        rooms,
        floorItems,
        inv,
        &bus,
        1,
        5,
        []() { return Ivec2(15, 15); },
        nullptr
    };

    // 1. オレンのみ (+30) & オボンのみ (+50% = +60)
    player.setNowHP(20);
    inv.add(ITEM_ORAN_BERRY, 1);
    ItemUseResult r = ItemSystem::UseItem(ITEM_ORAN_BERRY, ctx);
    assert(r.consumedTurn);
    assert(player.getNowHP() == 50);

    inv.add(ITEM_SITRUS_BERRY, 1);
    r = ItemSystem::UseItem(ITEM_SITRUS_BERRY, ctx);
    assert(r.consumedTurn);
    assert(player.getNowHP() == 110);

    // 2. リンゴ (+50) & おおきなリンゴ (満腹)
    player.setBelly(20);
    inv.add(ITEM_APPLE, 1);
    r = ItemSystem::UseItem(ITEM_APPLE, ctx);
    assert(r.consumedTurn);
    assert(player.getBelly() == 70);

    inv.add(ITEM_BIG_APPLE, 1);
    r = ItemSystem::UseItem(ITEM_BIG_APPLE, ctx);
    assert(r.consumedTurn);
    assert(player.getBelly() == BELLY_MAX);

    // 3. ばくれつのタネ（正面の敵に35ダメージ）
    inv.add(ITEM_BLAST_SEED, 1);
    const int hpBeforeBlast = enemies[0].getNowHP();
    r = ItemSystem::UseItem(ITEM_BLAST_SEED, ctx);
    assert(r.consumedTurn);
    assert(enemies[0].getNowHP() == hpBeforeBlast - BLAST_SEED_DAMAGE);

    // 4. てつのトゲ（直線に投げて固定25ダメージ、スタック消費）
    inv.add(ITEM_IRON_THORN, 3);
    const int hpBeforeThorn = enemies[0].getNowHP();
    r = ItemSystem::UseItem(ITEM_IRON_THORN, ctx);
    assert(r.consumedTurn);
    assert(enemies[0].getNowHP() == hpBeforeThorn - IRON_THORN_DAMAGE);
    assert(inv.getCount(ITEM_IRON_THORN) == 2);

    // 5. すいみんだま（同室の敵のみ3ターン睡眠）
    inv.add(ITEM_SLUMBER_ORB, 1);
    r = ItemSystem::UseItem(ITEM_SLUMBER_ORB, ctx);
    assert(r.consumedTurn);
    assert(enemies[0].isSleeping() && enemies[0].getSleepTurns() == SLUMBER_ORB_TURNS);
    assert(enemies[1].isSleeping() && enemies[1].getSleepTurns() == SLUMBER_ORB_TURNS);
    assert(!enemies[2].isSleeping());

    // 6. かなしばりだま（同室の敵のみ行動停止）
    inv.add(ITEM_PETRIFY_ORB, 1);
    r = ItemSystem::UseItem(ITEM_PETRIFY_ORB, ctx);
    assert(r.consumedTurn);
    assert(enemies[0].isStunned() && enemies[0].getAilment() == STATUS_AILMENT::PETRIFIED);
    assert(!enemies[2].isStunned());

    // 7. ワープだま
    inv.add(ITEM_WARP_ORB, 1);
    r = ItemSystem::UseItem(ITEM_WARP_ORB, ctx);
    assert(r.consumedTurn);
    assert(r.checkFloorPickups);
    assert(player.getDataPos() == Ivec2(15, 15));

    // 8. あなぬけのだま（中間階は次フロア、最終階は脱出）
    inv.add(ITEM_ESCAPE_ORB, 2);
    ctx.currentFloor = 2;
    r = ItemSystem::UseItem(ITEM_ESCAPE_ORB, ctx);
    assert(r.consumedTurn && r.advanceFloor && !r.escapeDungeon);
    ctx.currentFloor = 5;
    r = ItemSystem::UseItem(ITEM_ESCAPE_ORB, ctx);
    assert(r.consumedTurn && !r.advanceFloor && r.escapeDungeon);

    // 9. ふっかつのタネ（手動使用では消費しない / 死亡時にHP50%で自動復活）
    inv.add(ITEM_REVIVER_SEED, 1);
    r = ItemSystem::UseItem(ITEM_REVIVER_SEED, ctx);
    assert(!r.consumedTurn);
    assert(inv.getCount(ITEM_REVIVER_SEED) == 1);

    player.applyDirectDamage(999, false);
    assert(player.getState() == DEAD);
    assert(ItemSystem::TryConsumeReviverSeed(player, inv, &bus));
    assert(player.getState() == ALIVE);
    assert(player.getNowHP() == 60); // 120 * 50%
    assert(inv.getCount(ITEM_REVIVER_SEED) == 0);

    // 10. すばやさのタネ（10ターン2回行動）
    inv.add(ITEM_QUICK_SEED, 1);
    r = ItemSystem::UseItem(ITEM_QUICK_SEED, ctx);
    assert(r.consumedTurn);
    assert(player.isSpeedBoosted());
    assert(player.getSpeedBoostTurns() == QUICK_SEED_TURNS);

    TurnSystem turnSys;
    player.setAbility(ABILITY_NONE); // 特性ランダム要素を排除
    std::vector<Enemy> noEnemies;
    auto dummyGoal = []() { return Ivec2(15, 15); };
    auto dummyRespawn = [](int id) { return Enemy(DEKA, id); };

    // 1ターン分の2回行動をシミュレート
    turnSys.OnPlayerActionStarted();
    turnSys.Update(player, noEnemies, tiles, floor, dummyGoal, dummyRespawn, &bus);
    assert(turnSys.GetPhase() == TurnPhase::PLAYER_INPUT); // 1回目の後、敵ターンにならず再入力
    assert(player.getSpeedBoostTurns() == QUICK_SEED_TURNS);

    turnSys.OnPlayerActionStarted();
    turnSys.Update(player, noEnemies, tiles, floor, dummyGoal, dummyRespawn, &bus);
    assert(turnSys.GetPhase() == TurnPhase::ENEMY_ACTING); // 2回目の後に敵ターンへ
    assert(player.getSpeedBoostTurns() == QUICK_SEED_TURNS - 1);

    // 11. 捨てる
    inv.add(ITEM_ORAN_BERRY, 1);
    assert(ItemSystem::DropItem(ITEM_ORAN_BERRY, inv, floorItems, player.getDataPos(), &bus));
    assert(inv.getCount(ITEM_ORAN_BERRY) == 0);
    assert(!floorItems.empty() && floorItems.back().getType() == ITEM_ORAN_BERRY);

    std::cout << "[PASS] Item effects, Reviver Seed, and Quick Seed tests passed!" << std::endl;
}

void test_meta_carryover_and_floor_coins()
{
    std::cout << "Testing MetaSession bag carryover & floor coins..." << std::endl;

    const std::filesystem::path savePath = std::filesystem::temp_directory_path() / "rogue_test_items_meta.dat";
    std::error_code ec;
    std::filesystem::remove(savePath, ec);

    auto& session = MetaSession::Instance();
    session.setSavePath(savePath.string());
    session.getProfile().reset();
    session.getProfile().setStorageCount(ITEM_ORAN_BERRY, 25); // 容量20を超過
    session.getProfile().setStorageCount(ITEM_IRON_THORN, 5);

    ItemInventory bag;
    session.loadStorageToInventory(bag);
    assert(bag.getUsedCapacity() <= BAG_CAPACITY);
    assert(bag.getCount(ITEM_ORAN_BERRY) == 20);
    assert(bag.getCount(ITEM_IRON_THORN) == 0); // 20枠埋まったので残り5本と5個は倉庫に残留

    bag.remove(ITEM_ORAN_BERRY, 3); // 17個持ち帰り
    Mission m = session.getSelectedMission();
    m.addRescue();
    m.addRescue();
    m.addRescue();
    session.recordVictory(m, 3, bag, 123);

    // 倉庫には残留5 + 持ち帰り17 = 22個と てつのトゲ5本が残る
    assert(session.getProfile().getStorageCount(ITEM_ORAN_BERRY) == 22);
    assert(session.getProfile().getStorageCount(ITEM_IRON_THORN) == 5);
    assert(session.getLastResult().dungeonCoinsFound == 123);
    assert(session.getLastResult().coinsEarned >= 123);

    std::filesystem::remove(savePath, ec);
    std::cout << "[PASS] MetaSession carryover & floor coins tests passed!" << std::endl;
}

void test_floor_drop_tables()
{
    std::cout << "Testing floor drop tables..." << std::endl;

    bool sawDeepRare = false;
    for (int roll = 0; roll < 100; ++roll)
    {
        const ITEM_TYPE t = ItemSystem::RollFloorItemType(5, roll);
        assert(t >= 0 && t < ITEM_TYPE_NUMBER);
        if (t == ITEM_REVIVER_SEED || t == ITEM_HEAL_LARGE || t == ITEM_ESCAPE_ORB)
        {
            sawDeepRare = true;
        }
    }
    assert(sawDeepRare);

    std::cout << "[PASS] Floor drop table tests passed!" << std::endl;
}

int main()
{
    test_inventory_add_remove_capacity();
    test_heal_amounts_and_pickup();
    test_item_effects_and_reviver_and_speed();
    test_meta_carryover_and_floor_coins();
    test_floor_drop_tables();

    std::cout << "\n=== All Item tests passed successfully! ===" << std::endl;
    return 0;
}
