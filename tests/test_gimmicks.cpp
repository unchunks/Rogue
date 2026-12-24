#include <cassert>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "SDL2/SDL.h"
#include "Core/EventBus.h"
#include "Core/GameEvents.h"
#include "Gameplay/Commands/PlayerCommands.h"
#include "Gameplay/Dungeon/HiddenItemSystem.h"
#include "Gameplay/Dungeon/LampOilSystem.h"
#include "Gameplay/Dungeon/ShadowNest.h"
#include "Gameplay/Dungeon/Trap.h"
#include "Gameplay/Dungeon/TrapSystem.h"
#include "GenerateDungeon/Const.h"
#include "GenerateDungeon/Enemy.h"
#include "GenerateDungeon/EnemyFactory.h"
#include "GenerateDungeon/Player.h"
#include "GenerateDungeon/Room.h"

// Headless test stubs required by Character.cpp / Tile.cpp
SDL_Renderer* gRenderer = nullptr;
LTexture gTileTexture;
SDL_Rect gTileClips[TOTAL_TILE_SPRITES];
std::mt19937 random_engine(42);
std::uniform_int_distribution<int> random_num(0, 32767);

static void fillFloorMap(CELL_TYPE floorMap[FLOOR_H][FLOOR_W], CELL_TYPE type)
{
    for (int y = 0; y < FLOOR_H; ++y)
    {
        for (int x = 0; x < FLOOR_W; ++x)
        {
            floorMap[y][x] = type;
        }
    }
}

void test_lamp_oil_system()
{
    std::cout << "Testing LampOilSystem..." << std::endl;

    Player player(0, 0, 100, 20, 20);
    assert(player.getOil() == OIL_MAX);
    assert(!player.isOutOfOil());

    EventBus bus;
    std::vector<std::string> logs;
    bus.Subscribe<LogMessageEvent>([&](const LogMessageEvent& e)
    {
        logs.push_back(e.message);
    });

    LampOilSystem lampOil;
    lampOil.SubscribeTo(bus, player);

    // 9 turns should not decay yet; 10th turn decays 100 -> 99
    for (int i = 0; i < OIL_DECAY_INTERVAL - 1; ++i)
    {
        lampOil.OnTurnEnd(player, &bus);
    }
    assert(player.getOil() == OIL_MAX);

    lampOil.OnTurnEnd(player, &bus);
    assert(player.getOil() == OIL_MAX - 1);

    // Decay down to 20 -> warning
    player.setOil(21);
    logs.clear();
    for (int i = 0; i < OIL_DECAY_INTERVAL; ++i)
    {
        lampOil.OnTurnEnd(player, &bus);
    }
    assert(player.getOil() == 20);
    assert(!logs.empty() && logs.back().find("ランタンの油が 残り少ない") != std::string::npos);

    // Decay down to 10 -> critical warning
    player.setOil(11);
    logs.clear();
    for (int i = 0; i < OIL_DECAY_INTERVAL; ++i)
    {
        lampOil.OnTurnEnd(player, &bus);
    }
    assert(player.getOil() == 10);
    assert(!logs.empty() && logs.back().find("ランタンの灯が 消えそうだ！") != std::string::npos);

    // Decay down to 0 -> starvation damage and no Wait regeneration
    player.setOil(1);
    player.setNowHP(50);
    logs.clear();
    for (int i = 0; i < OIL_DECAY_INTERVAL; ++i)
    {
        lampOil.OnTurnEnd(player, &bus);
    }
    assert(player.getOil() == 0);
    assert(player.isOutOfOil());
    // At 0, OnTurnEnd immediately applies 1 starvation damage
    assert(player.getNowHP() == 49);

    // WaitCommand must NOT regenerate HP while starving
    CELL_TYPE floorMap[FLOOR_H][FLOOR_W];
    fillFloorMap(floorMap, FLOOR);
    std::vector<Tile> tiles;
    tiles.reserve(TOTAL_TILES);
    for (int i = 0; i < TOTAL_TILES; ++i)
    {
        tiles.emplace_back((i % FLOOR_W) * TILE_W, (i / FLOOR_W) * TILE_H, FLOOR);
    }
    std::vector<Enemy> enemies;
    int turnCount = 0;
    DungeonContext ctx{player, enemies, tiles, floorMap, &bus, turnCount};
    WaitCommand waitCmd;
    waitCmd.Execute(ctx);
    assert(player.getNowHP() == 49);

    // OilRestoreEvent restores oil and allows regeneration again
    bus.Publish(OilRestoreEvent{50});
    assert(player.getOil() == 50);
    assert(!player.isOutOfOil());
    waitCmd.Execute(ctx);
    assert(player.getNowHP() == 50);

    // Starvation to 0 HP kills the player
    player.setOil(0);
    player.setNowHP(1);
    lampOil.OnTurnEnd(player, &bus);
    assert(player.getNowHP() == 0);
    assert(player.getState() == DEAD);

    // Reset restores oil to max
    player.reset();
    assert(player.getOil() == OIL_MAX);

    std::cout << "[PASS] LampOilSystem tests passed!" << std::endl;
}

void test_trap_spawning_and_effects()
{
    std::cout << "Testing TrapSystem..." << std::endl;

    CELL_TYPE floorMap[FLOOR_H][FLOOR_W];
    fillFloorMap(floorMap, FLOOR);
    floorMap[5][5] = STEP; // Stairs

    std::vector<Ivec2> forbidden = {Ivec2(2, 2), Ivec2(3, 3), Ivec2(4, 4)};
    int cursor = 0;
    std::vector<Ivec2> candidates = {
        Ivec2(5, 5), // stairs - must be skipped
        Ivec2(2, 2), // forbidden - must be skipped
        Ivec2(3, 3), // forbidden - must be skipped
        Ivec2(10, 10), Ivec2(11, 10), Ivec2(12, 10), Ivec2(13, 10), Ivec2(14, 10)
    };

    TrapSystem traps;
    traps.InitFloor(1, floorMap, forbidden, [&]() -> Ivec2
    {
        Ivec2 p = candidates[cursor % candidates.size()];
        ++cursor;
        return p;
    });

    assert(static_cast<int>(traps.GetTraps().size()) == TRAP_BASE_PER_FLOOR);
    for (const auto& t : traps.GetTraps())
    {
        assert(!t.isRevealed());
        assert(t.getPos() != Ivec2(5, 5));
        assert(t.getPos() != Ivec2(2, 2));
        assert(t.getPos() != Ivec2(3, 3));
    }

    EventBus bus;
    Player player(0, 0, 100, 20, 20);
    std::vector<Enemy> enemies;
    auto dummyWarp = [&]() { return Ivec2(20, 20); };
    auto isFree = [&](Ivec2 p) { return p != player.getDataPos(); };
    int spawnedFromTrap = 0;
    auto spawnEnemyAt = [&](Ivec2 p)
    {
        Enemy e(DEKA, 100 + spawnedFromTrap++);
        e.setDataPos(p);
        enemies.push_back(e);
    };

    // 1. Poison trap
    traps.Clear();
    traps.AddTrap(Trap(TRAP_POISON, Ivec2(10, 10)));
    player.setDataPos(Ivec2(10, 10));
    assert(traps.OnPlayerSteppedOn(Ivec2(10, 10), player, enemies, floorMap, dummyWarp, isFree, spawnEnemyAt, &bus));
    assert(traps.GetTraps()[0].isRevealed());
    assert(player.isPoisoned());
    assert(player.getPoisonTurns() == TRAP_POISON_TURNS);

    int hpBefore = player.getNowHP();
    traps.TickStatus(player, &bus);
    assert(player.getNowHP() == hpBefore - TRAP_POISON_DAMAGE);
    assert(player.getPoisonTurns() == TRAP_POISON_TURNS - 1);

    // 2. Sleep trap (2-3 turns)
    traps.Clear();
    player.clearStatusConditions();
    traps.AddTrap(Trap(TRAP_SLEEP, Ivec2(11, 10)));
    player.setDataPos(Ivec2(11, 10));
    assert(traps.OnPlayerSteppedOn(Ivec2(11, 10), player, enemies, floorMap, dummyWarp, isFree, spawnEnemyAt, &bus));
    assert(player.isSleeping());
    assert(player.getSleepTurns() >= TRAP_SLEEP_MIN_TURNS && player.getSleepTurns() <= TRAP_SLEEP_MAX_TURNS);
    int sleepTurns = player.getSleepTurns();
    for (int i = 0; i < sleepTurns; ++i)
    {
        assert(player.consumeSleep());
    }
    assert(!player.isSleeping());

    // 3. Warp trap
    traps.Clear();
    traps.AddTrap(Trap(TRAP_WARP, Ivec2(12, 10)));
    player.setDataPos(Ivec2(12, 10));
    assert(traps.OnPlayerSteppedOn(Ivec2(12, 10), player, enemies, floorMap, dummyWarp, isFree, spawnEnemyAt, &bus));
    assert(player.getDataPos() == Ivec2(20, 20));

    // 4. Blast trap: damages player + adjacent enemy, not distant enemy
    traps.Clear();
    enemies.clear();
    Enemy adjEnemy(YUMMY, 1);
    adjEnemy.setDataPos(Ivec2(16, 15));
    Enemy farEnemy(YUMMY, 2);
    farEnemy.setDataPos(Ivec2(25, 25));
    enemies.push_back(adjEnemy);
    enemies.push_back(farEnemy);

    traps.AddTrap(Trap(TRAP_BLAST, Ivec2(15, 15)));
    player.setDataPos(Ivec2(15, 15));
    player.setNowHP(100);
    int adjHpBefore = enemies[0].getNowHP();
    int farHpBefore = enemies[1].getNowHP();
    assert(traps.OnPlayerSteppedOn(Ivec2(15, 15), player, enemies, floorMap, dummyWarp, isFree, spawnEnemyAt, &bus));
    assert(player.getNowHP() == 100 - TRAP_BLAST_DAMAGE);
    assert(enemies[0].getNowHP() == adjHpBefore - TRAP_BLAST_DAMAGE);
    assert(enemies[1].getNowHP() == farHpBefore);

    // 5. Monster trap: spawns 2-3 enemies and deactivates
    traps.Clear();
    enemies.clear();
    spawnedFromTrap = 0;
    traps.AddTrap(Trap(TRAP_SHADOW, Ivec2(18, 18)));
    player.setDataPos(Ivec2(18, 18));
    assert(traps.OnPlayerSteppedOn(Ivec2(18, 18), player, enemies, floorMap, dummyWarp, isFree, spawnEnemyAt, &bus));
    assert(spawnedFromTrap >= TRAP_SHADOW_MIN_SPAWN && spawnedFromTrap <= TRAP_SHADOW_MAX_SPAWN);
    assert(static_cast<int>(enemies.size()) == spawnedFromTrap);
    // Stepping again should not re-trigger
    assert(!traps.OnPlayerSteppedOn(Ivec2(18, 18), player, enemies, floorMap, dummyWarp, isFree, spawnEnemyAt, &bus));

    std::cout << "[PASS] TrapSystem tests passed!" << std::endl;
}

void test_hidden_items_and_shadow_nest()
{
    std::cout << "Testing HiddenItemSystem, Search, and ShadowNest..." << std::endl;

    EventBus bus;
    TrapSystem traps;
    traps.AddTrap(Trap(TRAP_POISON, Ivec2(10, 11))); // adjacent to (10,10)
    traps.AddTrap(Trap(TRAP_POISON, Ivec2(15, 15))); // far away

    HiddenItemSystem hidden;
    hidden.AddHiddenItem(ITEM_HEAL_MEDIUM, Ivec2(11, 10)); // adjacent
    hidden.AddHiddenItem(ITEM_HEAL_LARGE, Ivec2(20, 20));  // far away

    std::vector<Ivec2> revealedItems;
    int trapsFound = traps.TryRevealAdjacent(Ivec2(10, 10), 100, &bus);
    int itemsFound = hidden.TryRevealAdjacent(Ivec2(10, 10), 100, [&](ITEM_TYPE type, Ivec2 pos)
    {
        assert(type == ITEM_HEAL_MEDIUM);
        revealedItems.push_back(pos);
    }, &bus);

    assert(trapsFound == 1);
    assert(traps.GetTraps()[0].isRevealed());
    assert(!traps.GetTraps()[1].isRevealed());
    assert(itemsFound == 1);
    assert(revealedItems.size() == 1 && revealedItems[0] == Ivec2(11, 10));
    assert(hidden.GetHiddenItems().size() == 1);

    // ShadowNest
    CELL_TYPE floorMap[FLOOR_H][FLOOR_W];
    fillFloorMap(floorMap, FLOOR);
    Room startRoom(2, 2, 5, 5);
    Room targetRoom(15, 15, 6, 6);
    ShadowNest mh;
    mh.InitFloor(3, {startRoom, targetRoom}, Ivec2(3, 3), 100);
    assert(mh.HasShadowNest());
    assert(mh.GetRoom().x == targetRoom.x);
    assert(!mh.IsTriggered());

    std::vector<Ivec2> mhSpawns;
    bool mhEventFired = false;
    bus.Subscribe<ShadowNestEvent>([&](const ShadowNestEvent& e)
    {
        mhEventFired = true;
        assert(e.spawnedCount >= SHADOW_NEST_MIN_ENEMIES && e.spawnedCount <= SHADOW_NEST_MAX_ENEMIES);
    });

    // Outside room -> does not trigger
    assert(!mh.CheckAndTrigger(Ivec2(3, 3), floorMap, [](Ivec2) { return false; }, [&](Ivec2 p) { mhSpawns.push_back(p); }, &bus));
    assert(!mhEventFired);

    // Inside room -> triggers once
    assert(mh.CheckAndTrigger(Ivec2(16, 16), floorMap, [](Ivec2) { return false; }, [&](Ivec2 p) { mhSpawns.push_back(p); }, &bus));
    assert(mh.IsTriggered());
    assert(mhEventFired);
    assert(static_cast<int>(mhSpawns.size()) >= SHADOW_NEST_MIN_ENEMIES);

    // Re-entering room does not trigger again
    size_t countAfterFirst = mhSpawns.size();
    assert(!mh.CheckAndTrigger(Ivec2(17, 17), floorMap, [](Ivec2) { return false; }, [&](Ivec2 p) { mhSpawns.push_back(p); }, &bus));
    assert(mhSpawns.size() == countAfterFirst);

    std::cout << "[PASS] HiddenItemSystem and ShadowNest tests passed!" << std::endl;
}

void test_oil_saver_and_new_traps()
{
    std::cout << "Testing oil saver and new traps..." << std::endl;

    // 油じょうず: 減る速さが半分、大きな油つぼ: 上限が増える
    Player saver(0, 0, 100, 20, 20);
    saver.setMaxOil(OIL_MAX + 30);
    saver.setOil(saver.getMaxOil());
    saver.setAbility(ABILITY_OIL_SAVER);
    LampOilSystem oil;
    for (int i = 0; i < OIL_DECAY_INTERVAL * 4; ++i)
    {
        oil.OnTurnEnd(saver, nullptr);
    }
    assert(saver.getOil() == OIL_MAX + 28);

    CELL_TYPE floorMap[FLOOR_H][FLOOR_W];
    fillFloorMap(floorMap, FLOOR);
    std::vector<Enemy> enemies;
    const auto step = [&](TRAP_TYPE _type, Player& _player) {
        TrapSystem traps;
        traps.AddTrap(Trap(_type, Ivec2(5, 5)));
        _player.setDataPos(Ivec2(5, 5));
        assert(traps.OnPlayerSteppedOn(Ivec2(5, 5), _player, enemies, floorMap, nullptr, nullptr, nullptr, nullptr));
    };

    Player player(0, 0, 100, 20, 20);
    player.setSkillSlot(0, SKILL_LANTERN_BASH);
    player.setSkillSlot(1, SKILL_NONE);
    step(TRAP_OIL_LEAK, player);
    assert(player.getOil() == OIL_MAX - TRAP_OIL_LEAK_AMOUNT);
    step(TRAP_SKILL_SEAL, player);
    assert(player.getSkillCooldown(0) == TRAP_SKILL_SEAL_TURNS);
    assert(player.getSkillCooldown(1) == 0);
    step(TRAP_WEB, player);
    assert(player.isStunned());

    for (int i = 0; i < static_cast<int>(TRAP_TYPE_NUMBER); ++i)
    {
        assert(Trap::GetTypeName(static_cast<TRAP_TYPE>(i)) != "罠");
    }

    std::cout << "[PASS] Oil saver and new trap tests passed!" << std::endl;
}

/// @brief どの土地のどの深さでも影が選べて、主が混ざらないこと
void test_shadow_habitats()
{
    for (int realm = 0; realm < static_cast<int>(REALM_TYPE_NUMBER); ++realm)
    {
        for (int depth = 1; depth <= 40; ++depth)
        {
            const auto shadows = EnemyFactory::shadowsOf(static_cast<REALM_TYPE>(realm), depth);
            assert(!shadows.empty());
            for (const ENEMY_TYPE type : shadows)
            {
                assert(type < ENEMY_NORMAL_NUMBER);
            }
        }
    }
    std::cout << "test_shadow_habitats passed\n";
}

int main()
{
    test_shadow_habitats();
    test_lamp_oil_system();
    test_trap_spawning_and_effects();
    test_hidden_items_and_shadow_nest();
    test_oil_saver_and_new_traps();

    std::cout << "\n=== All Dungeon Gimmick tests passed successfully! ===" << std::endl;
    return 0;
}
