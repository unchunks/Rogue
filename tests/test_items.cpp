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
    assert(!inv.add(ITEM_LUK_COIN, 50));
    assert(inv.getUsedCapacity() == 0);

    // 19個の通常道具を追加
    assert(inv.add(ITEM_FIREFLY_BERRY, 19));
    assert(inv.getCount(ITEM_FIREFLY_BERRY) == 19);
    assert(inv.getUsedCapacity() == 19);
    assert(inv.getFreeCapacity() == 1);

    // スタック可能な羽矢(5本)は1枠のみ使用して20/20になる
    assert(inv.add(ITEM_FEATHER_DART, 5));
    assert(inv.getCount(ITEM_FEATHER_DART) == 5);
    assert(inv.getUsedCapacity() == 20);
    assert(inv.isFull());

    // すでに持っている羽矢への追加は同枠にスタック可能
    assert(inv.add(ITEM_FEATHER_DART, 3));
    assert(inv.getCount(ITEM_FEATHER_DART) == 8);
    assert(inv.getUsedCapacity() == 20);

    // 満杯時は新規道具を追加できない
    assert(!inv.add(ITEM_LAMP_OIL, 1));
    assert(inv.getCount(ITEM_LAMP_OIL) == 0);

    // 削除で空きができる
    assert(inv.remove(ITEM_FIREFLY_BERRY, 2));
    assert(inv.getCount(ITEM_FIREFLY_BERRY) == 17);
    assert(inv.getUsedCapacity() == 18);
    assert(inv.add(ITEM_LAMP_OIL, 2));
    assert(inv.getUsedCapacity() == 20);

    // 所持数より多くは削除できない
    assert(!inv.remove(ITEM_LAMP_OIL, 3));
    assert(inv.getCount(ITEM_LAMP_OIL) == 2);

    // 配列ロードも上限を守る
    int raw[ITEM_TYPE_NUMBER] = {0};
    raw[ITEM_FIREFLY_BERRY] = 25;
    inv.loadFromArray(raw);
    assert(inv.getUsedCapacity() == BAG_CAPACITY);
    assert(inv.getCount(ITEM_FIREFLY_BERRY) == BAG_CAPACITY);

    std::cout << "[PASS] ItemInventory tests passed!" << std::endl;
}

void test_heal_amounts_and_pickup()
{
    std::cout << "Testing proportional heals and floor pickup..." << std::endl;

    // maxHP 比例回復
    assert(Item::getHealAmountForType(ITEM_HEAL_SMALL, 120) == 40);
    assert(Item::getHealAmountForType(ITEM_HEAL_MEDIUM, 120) == 80);
    assert(Item::getHealAmountForType(ITEM_HEAL_LARGE, 120) == 120);
    assert(Item::getHealAmountForType(ITEM_FIREFLY_BERRY, 120) == 30);
    assert(Item::getHealAmountForType(ITEM_AMBER_PLUM, 120) == 60);

    // 拾得（バッグ満杯時は床に残る、ルクはバッグ消費せず直接カウント）
    ItemInventory inv;
    inv.add(ITEM_HEAL_SMALL, BAG_CAPACITY);
    std::vector<Item> floorItems;
    floorItems.emplace_back(ITEM_FIREFLY_BERRY, Ivec2(5, 5));
    floorItems.emplace_back(ITEM_LUK_COIN, Ivec2(6, 6), 42);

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

void test_item_effects_and_life_ember_and_speed()
{
    std::cout << "Testing item effects (berries, lamp oil, embers, bells, darts)..." << std::endl;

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

    // 1. ほたる苺 (+30) & こはく梅 (+50% = +60)
    player.setNowHP(20);
    inv.add(ITEM_FIREFLY_BERRY, 1);
    ItemUseResult r = ItemSystem::UseItem(ITEM_FIREFLY_BERRY, ctx);
    assert(r.consumedTurn);
    assert(player.getNowHP() == 50);

    inv.add(ITEM_AMBER_PLUM, 1);
    r = ItemSystem::UseItem(ITEM_AMBER_PLUM, ctx);
    assert(r.consumedTurn);
    assert(player.getNowHP() == 110);

    // 2. 灯り油 (+50) & 上灯り油 (満腹)
    player.setOil(20);
    inv.add(ITEM_LAMP_OIL, 1);
    r = ItemSystem::UseItem(ITEM_LAMP_OIL, ctx);
    assert(r.consumedTurn);
    assert(player.getOil() == 70);

    inv.add(ITEM_FINE_LAMP_OIL, 1);
    r = ItemSystem::UseItem(ITEM_FINE_LAMP_OIL, ctx);
    assert(r.consumedTurn);
    assert(player.getOil() == OIL_MAX);

    // 3. かんしゃく玉（正面の敵に35ダメージ）
    inv.add(ITEM_FIRECRACKER, 1);
    const int hpBeforeBlast = enemies[0].getNowHP();
    r = ItemSystem::UseItem(ITEM_FIRECRACKER, ctx);
    assert(r.consumedTurn);
    assert(enemies[0].getNowHP() == hpBeforeBlast - FIRECRACKER_DAMAGE);

    // 4. 羽矢（直線に投げて固定25ダメージ、スタック消費）
    inv.add(ITEM_FEATHER_DART, 3);
    const int hpBeforeDart = enemies[0].getNowHP();
    r = ItemSystem::UseItem(ITEM_FEATHER_DART, ctx);
    assert(r.consumedTurn);
    assert(enemies[0].getNowHP() == hpBeforeDart - FEATHER_DART_DAMAGE);
    assert(inv.getCount(ITEM_FEATHER_DART) == 2);

    // 5. 子守りオルゴール（同室の敵のみ3ターン睡眠）
    inv.add(ITEM_LULLABY_BOX, 1);
    r = ItemSystem::UseItem(ITEM_LULLABY_BOX, ctx);
    assert(r.consumedTurn);
    assert(enemies[0].isSleeping() && enemies[0].getSleepTurns() == LULLABY_BOX_TURNS);
    assert(enemies[1].isSleeping() && enemies[1].getSleepTurns() == LULLABY_BOX_TURNS);
    assert(!enemies[2].isSleeping());

    // 6. しずめ鈴（同室の敵のみ行動停止）
    inv.add(ITEM_HUSH_BELL, 1);
    r = ItemSystem::UseItem(ITEM_HUSH_BELL, ctx);
    assert(r.consumedTurn);
    assert(enemies[0].isStunned() && enemies[0].getAilment() == STATUS_AILMENT::PETRIFIED);
    assert(!enemies[2].isStunned());

    // 7. 跳び鏡
    inv.add(ITEM_LEAP_MIRROR, 1);
    r = ItemSystem::UseItem(ITEM_LEAP_MIRROR, ctx);
    assert(r.consumedTurn);
    assert(r.checkFloorPickups);
    assert(player.getDataPos() == Ivec2(15, 15));

    // 8. 帰り糸（中間階は次フロア、最終階は脱出）
    inv.add(ITEM_HOMING_THREAD, 2);
    ctx.currentFloor = 2;
    r = ItemSystem::UseItem(ITEM_HOMING_THREAD, ctx);
    assert(r.consumedTurn && r.advanceFloor && !r.escapeDungeon);
    ctx.currentFloor = 5;
    r = ItemSystem::UseItem(ITEM_HOMING_THREAD, ctx);
    assert(r.consumedTurn && !r.advanceFloor && r.escapeDungeon);

    // 9. 命の火種（手動使用では消費しない / 死亡時にHP50%で自動復活）
    inv.add(ITEM_LIFE_EMBER, 1);
    r = ItemSystem::UseItem(ITEM_LIFE_EMBER, ctx);
    assert(!r.consumedTurn);
    assert(inv.getCount(ITEM_LIFE_EMBER) == 1);

    player.applyDirectDamage(999, false);
    assert(player.getState() == DEAD);
    assert(ItemSystem::TryConsumeLifeEmber(player, inv, &bus));
    assert(player.getState() == ALIVE);
    assert(player.getNowHP() == 60); // 120 * 50%
    assert(inv.getCount(ITEM_LIFE_EMBER) == 0);

    // 10. はやて飴（10ターン2回行動）
    inv.add(ITEM_SWIFT_CANDY, 1);
    r = ItemSystem::UseItem(ITEM_SWIFT_CANDY, ctx);
    assert(r.consumedTurn);
    assert(player.isSpeedBoosted());
    assert(player.getSpeedBoostTurns() == SWIFT_CANDY_TURNS);

    TurnSystem turnSys;
    player.setAbility(ABILITY_NONE); // 気質ランダム要素を排除
    std::vector<Enemy> noEnemies;
    auto dummyGoal = []() { return Ivec2(15, 15); };
    auto dummyRespawn = [](int id) { return Enemy(DEKA, id); };

    // 1ターン分の2回行動をシミュレート
    turnSys.OnPlayerActionStarted();
    turnSys.Update(player, noEnemies, tiles, floor, dummyGoal, dummyRespawn, &bus);
    assert(turnSys.GetPhase() == TurnPhase::PLAYER_INPUT); // 1回目の後、敵ターンにならず再入力
    assert(player.getSpeedBoostTurns() == SWIFT_CANDY_TURNS);

    turnSys.OnPlayerActionStarted();
    turnSys.Update(player, noEnemies, tiles, floor, dummyGoal, dummyRespawn, &bus);
    assert(turnSys.GetPhase() == TurnPhase::ENEMY_ACTING); // 2回目の後に敵ターンへ
    assert(player.getSpeedBoostTurns() == SWIFT_CANDY_TURNS - 1);

    // 11. 捨てる
    inv.add(ITEM_FIREFLY_BERRY, 1);
    assert(ItemSystem::DropItem(ITEM_FIREFLY_BERRY, inv, floorItems, player.getDataPos(), &bus));
    assert(inv.getCount(ITEM_FIREFLY_BERRY) == 0);
    assert(!floorItems.empty() && floorItems.back().getType() == ITEM_FIREFLY_BERRY);

    std::cout << "[PASS] Item effects, LifeEmber Seed, and Quick Seed tests passed!" << std::endl;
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
    session.getProfile().setStorageCount(ITEM_FIREFLY_BERRY, 25); // 容量20を超過
    session.getProfile().setStorageCount(ITEM_FEATHER_DART, 5);

    ItemInventory bag;
    session.loadStorageToInventory(bag);
    assert(bag.getUsedCapacity() <= BAG_CAPACITY);
    assert(bag.getCount(ITEM_FIREFLY_BERRY) == 20);
    assert(bag.getCount(ITEM_FEATHER_DART) == 0); // 20枠埋まったので残り5本と5個は倉庫に残留

    bag.remove(ITEM_FIREFLY_BERRY, 3); // 17個持ち帰り
    Mission m = session.getSelectedMission();
    m.addRescue();
    m.addRescue();
    m.addRescue();
    session.recordVictory(m, 3, bag, 123);

    // 倉庫には残留5 + 持ち帰り17 = 22個と 羽矢5本が残る
    assert(session.getProfile().getStorageCount(ITEM_FIREFLY_BERRY) == 22);
    assert(session.getProfile().getStorageCount(ITEM_FEATHER_DART) == 5);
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
        if (t == ITEM_LIFE_EMBER || t == ITEM_HEAL_LARGE || t == ITEM_HOMING_THREAD)
        {
            sawDeepRare = true;
        }
    }
    assert(sawDeepRare);

    std::cout << "[PASS] Floor drop table tests passed!" << std::endl;
}

void test_new_items()
{
    std::cout << "Testing new items..." << std::endl;

    CELL_TYPE floor[FLOOR_H][FLOOR_W];
    std::vector<Tile> tiles;
    initOpenFloor(floor, tiles);

    Player player(0, 0, 120, 20, 20);
    player.setDataPos(Ivec2(10, 10));
    std::vector<Room> rooms;
    std::vector<Enemy> enemies;
    enemies.emplace_back(YUMMY, 0);
    enemies[0].setDataPos(Ivec2(12, 12));
    enemies.emplace_back(YUMMY, 1);
    enemies[1].setDataPos(Ivec2(14, 10));
    std::vector<Item> floorItems;
    ItemInventory inv;
    bool revealed = false;
    int partnerHeal = 0;
    ItemUseContext ctx{player, enemies, floor, rooms, floorItems, inv};
    ctx.revealMap = [&]() { revealed = true; };
    ctx.healPartners = [&](int _amount) { partnerHeal = _amount; };
    const auto use = [&](ITEM_TYPE _type) {
        inv.add(_type, 1);
        assert(ItemSystem::UseItem(_type, ctx).consumedTurn);
        assert(inv.getCount(_type) == 0);
    };

    // 名前・説明・値段がすべてそろっていること
    for (int i = 0; i < static_cast<int>(ITEM_TYPE_NUMBER); ++i)
    {
        const auto type = static_cast<ITEM_TYPE>(i);
        assert(Item::getNameForType(type) != "道具");
        assert(!Item::getDescriptionForType(type).empty());
        assert(Item::isCurrency(type) == (Item::getPriceForType(type) == 0));
    }

    use(ITEM_ICE_BALL);
    assert(enemies[0].getNowHP() == YUMMY_HP - ICE_BALL_DAMAGE);
    assert(enemies[1].getNowHP() == YUMMY_HP);
    use(ITEM_STAR_CHART);
    assert(revealed);
    use(ITEM_POWER_TEA);
    use(ITEM_GUARD_TEA);
    assert(player.getSTR() == 20 + TEA_STATUS_BONUS && player.getVIT() == 20 + TEA_STATUS_BONUS);
    player.applyPoison(5);
    player.setNowHP(50);
    use(ITEM_CLEAR_WATER);
    assert(!player.isPoisoned() && player.getNowHP() == 50 + CLEAR_WATER_HEAL);
    player.setSkillCooldown(2, 7);
    use(ITEM_WIND_SPRING);
    assert(player.getSkillCooldown(2) == 0);
    use(ITEM_PARTY_STEW);
    assert(partnerHeal == PARTY_STEW_HEAL && player.getNowHP() == 50 + CLEAR_WATER_HEAL + PARTY_STEW_HEAL);

    // 呼び子の笛: 迷い子がいれば そばへ、いなければ その場のまま
    use(ITEM_CALLING_WHISTLE);
    assert(player.getDataPos() == Ivec2(10, 10));
    ctx.findLostOne = [](Ivec2& _dest) { _dest = Ivec2(20, 20); return true; };
    use(ITEM_CALLING_WHISTLE);
    assert(player.getDataPos() == Ivec2(20, 20));

    // お宝鼻: 拾うルクが増える
    int coins = 0;
    floorItems.emplace_back(ITEM_LUK_COIN, Ivec2(3, 3), 40);
    assert(ItemSystem::PickUpAt(Ivec2(3, 3), floorItems, inv, coins, nullptr, ABILITY_TREASURE_NOSE_MULTIPLIER));
    assert(coins == 60);

    std::cout << "[PASS] New item tests passed!" << std::endl;
}

int main()
{
    test_inventory_add_remove_capacity();
    test_heal_amounts_and_pickup();
    test_item_effects_and_life_ember_and_speed();
    test_meta_carryover_and_floor_coins();
    test_floor_drop_tables();
    test_new_items();

    std::cout << "\n=== All Item tests passed successfully! ===" << std::endl;
    return 0;
}
