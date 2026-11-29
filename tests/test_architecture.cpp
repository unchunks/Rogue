#include <iostream>
#include <cassert>
#include <vector>
#include <memory>
#include <random>

#include "SDL2/SDL.h"
#include "Core/EventBus.h"
#include "Core/GameEvents.h"
#include "Gameplay/Systems/CombatSystem.h"
#include "Gameplay/Pathfinding/AStarFinder.h"
#include "Gameplay/Commands/PlayerCommands.h"
#include "Gameplay/Systems/TurnSystem.h"
#include "GenerateDungeon/Player.h"
#include "GenerateDungeon/Enemy.h"

// Stubs for global/static variables needed by Character.cpp and Tile.cpp
SDL_Renderer* gRenderer = nullptr;
LTexture gTileTexture;
SDL_Rect gTileClips[TOTAL_TILE_SPRITES];
std::random_device rd;
std::mt19937 random_engine(rd());
std::uniform_int_distribution<int> random_num(0, 32767);

void test_event_bus()
{
    std::cout << "Testing EventBus..." << std::endl;
    EventBus bus;

    int logCount = 0;
    std::string lastMessage;
    bus.Subscribe<LogMessageEvent>([&](const LogMessageEvent& e) {
        logCount++;
        lastMessage = e.message;
    });

    int combatCount = 0;
    bus.Subscribe<CombatEvent>([&](const CombatEvent& e) {
        combatCount++;
        assert(e.damage == 15);
    });

    bus.Publish(LogMessageEvent{"Hello Rogue"});
    assert(logCount == 1);
    assert(lastMessage == "Hello Rogue");

    bus.Publish(CombatEvent{"Hero", "Enemy", 15, false});
    assert(combatCount == 1);
    assert(logCount == 1); // 別の型には影響しない

    std::cout << "[PASS] EventBus tests passed!" << std::endl;
}

void test_combat_system()
{
    std::cout << "Testing CombatSystem..." << std::endl;

    // 1. ダメージ計算式: ATK - (DEF / 2)、最低1
    assert(CombatSystem::CalculateDamage(20, 20) == 10);
    assert(CombatSystem::CalculateDamage(10, 20) == 1); // 10 - 10 = 0 -> 最低1
    assert(CombatSystem::CalculateDamage(5, 30) == 1);  // 5 - 15 = -10 -> 最低1
    assert(CombatSystem::CalculateDamage(25, 6) == 22); // 25 - 3 = 22

    // 2. レベルアップと経験値
    Player hero(0, 0, 100, 20, 20);
    EventBus bus;
    bool leveledUp = false;
    bus.Subscribe<LevelUpEvent>([&](const LevelUpEvent& e) {
        leveledUp = true;
        assert(e.newLevel == 2);
        assert(e.maxHp == 110);
        assert(e.str == 22);
        assert(e.vit == 22);
    });

    // Lv1 -> Lv2 は 100 EXP
    bool result = CombatSystem::ProcessExpGain(hero, 50, &bus);
    assert(!result);
    assert(!leveledUp);
    assert(hero.level == 1);

    result = CombatSystem::ProcessExpGain(hero, 50, &bus);
    assert(result);
    assert(leveledUp);
    assert(hero.level == 2);
    assert(hero.getMaxHP() == 110);

    // 3. 自然回復処理
    hero.receiveDamage(50);
    int hpBeforeHeal = hero.getNowHP();
    CombatSystem::ProcessHeal(hero, 5, &bus);
    assert(hero.getNowHP() == hpBeforeHeal + 5);

    std::cout << "[PASS] CombatSystem tests passed!" << std::endl;
}

void test_astar_finder()
{
    std::cout << "Testing AStarFinder..." << std::endl;

    CELL_TYPE dungeon[FLOOR_H][FLOOR_W];
    for (int y = 0; y < FLOOR_H; y++)
    {
        for (int x = 0; x < FLOOR_W; x++)
        {
            dungeon[y][x] = WALL_ALL;
        }
    }

    // 床の通路を作成 (5,5) から (5,9)
    for (int y = 5; y <= 9; y++)
    {
        dungeon[y][5] = FLOOR;
    }

    AStarFinder finder;
    auto path = finder.FindPath(dungeon, Ivec2(5, 5), Ivec2(5, 9));

    assert(!path.empty());
    assert(path.front() == Ivec2(5, 5));
    assert(path.back() == Ivec2(5, 9));
    assert(path.size() == 5);

    // スタート == ゴール
    auto samePath = finder.FindPath(dungeon, Ivec2(5, 5), Ivec2(5, 5));
    assert(samePath.size() == 1);
    assert(samePath.front() == Ivec2(5, 5));

    // 壁で塞がれて到達不能なケース
    auto blockedPath = finder.FindPath(dungeon, Ivec2(5, 5), Ivec2(0, 0));
    assert(blockedPath.empty());

    std::cout << "[PASS] AStarFinder tests passed!" << std::endl;
}

void test_commands_and_turn()
{
    std::cout << "Testing Commands and TurnSystem..." << std::endl;

    CELL_TYPE dungeon[FLOOR_H][FLOOR_W];
    for (int y = 0; y < FLOOR_H; y++)
    {
        for (int x = 0; x < FLOOR_W; x++)
        {
            dungeon[y][x] = FLOOR;
        }
    }

    std::vector<Tile> tiles;
    for (int i = 0; i < TOTAL_TILES; i++)
    {
        tiles.push_back(Tile((i % FLOOR_W) * TILE_W, (i / FLOOR_W) * TILE_H, FLOOR));
    }

    Player player(0, 0, 100, 20, 20);
    player.setDataPos(Ivec2(10, 10));

    std::vector<Enemy> enemies;
    enemies.push_back(Enemy(DEKA, 0));
    enemies[0].setDataPos(Ivec2(10, 11)); // player の下マス

    int turnCount = 0;
    EventBus bus;

    DungeonContext ctx{
        player,
        enemies,
        tiles,
        dungeon,
        &bus,
        turnCount
    };

    // 下方向に敵がいるので MoveOrAttackCommand(DOWN) でバンプアタックが発生
    int enemyInitialHp = enemies[0].getNowHP();
    MoveOrAttackCommand cmd(DOWN);
    cmd.Execute(ctx);

    assert(turnCount == 1);
    assert(enemies[0].getNowHP() < enemyInitialHp);

    // WaitCommand で足踏み
    WaitCommand waitCmd;
    waitCmd.Execute(ctx);
    assert(turnCount == 2);

    std::cout << "[PASS] Commands and TurnSystem tests passed!" << std::endl;
}

void test_p3_combat_and_ai()
{
    std::cout << "Testing P3 Combat and Enemy AI..." << std::endl;

    // 1. canPursue() specification test: only GURI and TATSU can pursue
    Enemy guri(GURI, 0);
    Enemy tatsu(TATSU, 1);
    Enemy deka(DEKA, 2);
    Enemy jelyf(JELYF, 3);
    Enemy yummy(YUMMY, 4);
    Enemy crystal(CRYSTAL, 5);
    Enemy spider(GROSSPIDER, 6);
    Enemy iron(IRON, 7);
    Enemy ball(BALL, 8);

    assert(guri.canPursue() == true);
    assert(tatsu.canPursue() == true);
    assert(deka.canPursue() == false);
    assert(jelyf.canPursue() == false);
    assert(yummy.canPursue() == false);
    assert(crystal.canPursue() == false);
    assert(spider.canPursue() == false);
    assert(iron.canPursue() == false);
    assert(ball.canPursue() == false);

    // 2. Special cooldown tick test
    Player hero(0, 0, 100, 20, 20);
    assert(hero.getSpecialCooldown() == 0);
    assert(hero.canUseSpecial() == true);
    hero.tickSpecialCooldown(); // at 0, should stay 0
    assert(hero.getSpecialCooldown() == 0);

    // 3. Attack with variance & critical hit check
    hero.setDataPos(Ivec2(5, 5));
    Enemy target(DEKA, 10);
    target.setDataPos(Ivec2(5, 6));
    int prevHp = target.getNowHP();
    std::string log = hero.attack(target);
    assert(!log.empty());
    assert(target.getNowHP() < prevHp);
    int damage = prevHp - target.getNowHP();
    assert(damage >= 1);
    // Log should contain the damage number
    assert(log.find(std::to_string(damage)) != std::string::npos);

    // 4. Enemy attack delegation
    Enemy attackerEnemy(GURI, 11);
    attackerEnemy.setDataPos(Ivec2(5, 6));
    int prevHeroHp = hero.getNowHP();
    std::string enemyLog = attackerEnemy.attack(hero);
    assert(!enemyLog.empty());
    assert(hero.getNowHP() < prevHeroHp);

    std::cout << "[PASS] P3 Combat and Enemy AI tests passed!" << std::endl;
}

int main()
{
    test_event_bus();
    test_combat_system();
    test_astar_finder();
    test_commands_and_turn();
    test_p3_combat_and_ai();

    std::cout << "\n=== All Architecture tests passed successfully! ===" << std::endl;
    return 0;
}
