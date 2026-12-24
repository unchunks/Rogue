#include <algorithm>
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
#include "Gameplay/Commands/UseSkillCommand.h"
#include "Gameplay/Skills/AbilitySystem.h"
#include "Gameplay/Skills/Skill.h"
#include "Gameplay/Skills/SkillSystem.h"
#include "Gameplay/Systems/TurnSystem.h"
#include "Gameplay/Systems/EnemyAIController.h"
#include "GenerateDungeon/Player.h"
#include "GenerateDungeon/Enemy.h"

// Stubs for global/static variables needed by Character.cpp and LTexture.cpp
SDL_Renderer* gRenderer = nullptr;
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

void test_p3_skills_and_abilities()
{
    std::cout << "Testing P3-3 Skills and P3-4 Abilities..." << std::endl;

    // 1. 灯技倍率計算（基礎10 * 1.5 = 15）
    assert(CombatSystem::CalculateScaledDamage(20, 20, 1.5) == 15);
    assert(CombatSystem::CalculateScaledDamage(20, 20, 1.2) == 12);

    // 2. 気質ダメージ倍率・軽減・残り火テスト
    Player blazeUser(0, 0, 100, 20, 20);
    blazeUser.setAbility(ABILITY_FLARE_UP);
    bool triggered = false;
    assert(AbilitySystem::ApplyAttackerMultiplier(blazeUser, 20, triggered) == 20);
    assert(!triggered);

    // HP < 1/3 (30 < 33.3) で 燃えさかり発動 (+50% -> 30)
    blazeUser.setNowHP(30);
    assert(AbilitySystem::ApplyAttackerMultiplier(blazeUser, 20, triggered) == 30);
    assert(triggered);

    // 厚い殻 (-20% -> 16)
    Enemy toughEnemy(DEKA, 1);
    assert(toughEnemy.getAbility() == ABILITY_THICK_SHELL);
    assert(AbilitySystem::ApplyDefenderReduction(toughEnemy, 20, triggered) == 16);
    assert(triggered);

    // 残り火: 致死ダメージをHP1で1回だけ耐える
    Enemy emberEnemy(IRON, 2);
    assert(emberEnemy.getAbility() == ABILITY_EMBER_HEART);
    assert(AbilitySystem::TryEmberHeartSurvive(emberEnemy, 999) == true);
    assert(emberEnemy.getNowHP() == 1);
    assert(emberEnemy.getState() != DEAD);
    assert(emberEnemy.isEmberHeartUsed() == true);
    // 同じフロアでは2回目は発動しない
    assert(AbilitySystem::TryEmberHeartSurvive(emberEnemy, 999) == false);
    // フロア切り替えリセットで再び発動可能
    emberEnemy.resetFloorAbilityState();
    assert(AbilitySystem::TryEmberHeartSurvive(emberEnemy, 999) == true);

    // 3. プレイヤー灯技コマンド・クールダウン・ノックバック・しびれ
    CELL_TYPE dungeon[FLOOR_H][FLOOR_W];
    for (int y = 0; y < FLOOR_H; ++y)
    {
        for (int x = 0; x < FLOOR_W; ++x)
        {
            dungeon[y][x] = FLOOR;
        }
    }
    std::vector<Tile> tiles;
    tiles.reserve(TOTAL_TILES);
    for (int i = 0; i < TOTAL_TILES; ++i)
    {
        tiles.emplace_back((i % FLOOR_W) * TILE_W, (i / FLOOR_W) * TILE_H, FLOOR);
    }

    Player hero(0, 0, 100, 30, 20);
    hero.setDataPos(Ivec2(10, 10));
    hero.setDir(RIGHT);

    std::vector<Enemy> enemies;
    enemies.push_back(Enemy(YUMMY, 0));
    enemies[0].setDataPos(Ivec2(11, 10)); // 右隣 (11, 10)

    int turnCount = 0;
    EventBus bus;
    int skillEvents = 0;
    bus.Subscribe<SkillUsedEvent>([&](const SkillUsedEvent&) {
        skillEvents++;
    });

    DungeonContext ctx{hero, enemies, tiles, dungeon, &bus, turnCount};

    // Slot 0: 灯籠打ち (CD=2, ノックバック1マス)
    UseSkillCommand tackleCmd(0);
    assert(tackleCmd.Execute(ctx) == true);
    assert(turnCount == 1);
    assert(skillEvents == 1);
    assert(hero.getSkillCooldown(0) == 2);
    assert(!hero.canUseSkillSlot(0));
    if (enemies[0].getState() != DEAD)
    {
        assert(enemies[0].getDataPos() == Ivec2(12, 10));
    }

    // クールダウン中は不発でターン消費しない
    assert(tackleCmd.Execute(ctx) == false);
    assert(turnCount == 1);

    // 2回クールダウン経過で再使用可能
    hero.tickSpecialCooldown();
    assert(hero.getSkillCooldown(0) == 1);
    assert(!hero.canUseSkillSlot(0));
    hero.tickSpecialCooldown();
    assert(hero.getSkillCooldown(0) == 0);
    assert(hero.canUseSkillSlot(0));

    // Slot 1: 火花針 (直線4マス, しびれ付与)
    Enemy lineTarget(YUMMY, 1); // HP 100 なので耐える
    lineTarget.setDataPos(Ivec2(10, 13)); // 下へ3マス先
    enemies.push_back(lineTarget);
    hero.setDir(DOWN);

    UseSkillCommand thunderCmd(1);
    assert(thunderCmd.Execute(ctx) == true);
    assert(enemies[1].getNowHP() < 100);
    assert(enemies[1].isStunned());

    // しびれ状態の敵は EnemyAIController で行動スキップされる
    enemies[1].isMoved = true;
    auto dummyGoal = []() { return Ivec2(10, 13); };
    EnemyAIController::UpdateEnemy(enemies[1], hero, enemies, tiles, dungeon, dummyGoal, &bus);
    assert(!enemies[1].isStunned());
    assert(!enemies[1].isMoved);

    // Slot 3: いやしのひかり (自己HP回復)
    hero.setNowHP(50);
    UseSkillCommand healCmd(3);
    assert(healCmd.Execute(ctx) == true);
    assert(hero.getNowHP() == 90); // 50 + 40% of 100 = 90

    std::cout << "[PASS] P3-3 Skills and P3-4 Abilities tests passed!" << std::endl;
}

void test_expanded_skills_and_abilities()
{
    std::cout << "Testing Expanded 30 Skills and 16 Abilities..." << std::endl;

    // 1. 全30灯技・全16気質の定義と説明文が埋まっていること
    assert(static_cast<int>(SKILL_ID_NUMBER) == 31); // SKILL_NONE + 30種
    for (int i = 1; i < static_cast<int>(SKILL_ID_NUMBER); ++i)
    {
        const SkillData& s = SkillDatabase::Get(static_cast<SKILL_ID>(i));
        assert(s.id == static_cast<SKILL_ID>(i));
        assert(!s.name.empty());
        assert(!s.description.empty());
    }
    assert(static_cast<int>(ABILITY_TYPE_NUMBER) == 17); // ABILITY_NONE + 16種
    for (int i = 1; i < static_cast<int>(ABILITY_TYPE_NUMBER); ++i)
    {
        const auto ab = static_cast<ABILITY_TYPE>(i);
        assert(!AbilitySystem::GetAbilityName(ab).empty());
        assert(!AbilitySystem::GetAbilityDescription(ab).empty());
    }

    CELL_TYPE dungeon[FLOOR_H][FLOOR_W];
    for (int y = 0; y < FLOOR_H; ++y)
    {
        for (int x = 0; x < FLOOR_W; ++x)
        {
            dungeon[y][x] = FLOOR;
        }
    }

    // 2. 手わざ師 (+30% for powerMultiplier <= 1.3, not for 1.5)
    Player techHero(0, 0, 100, 20, 20);
    techHero.setAbility(ABILITY_FINE_HANDS);
    bool trig = false;
    assert(AbilitySystem::ApplyAttackerMultiplier(techHero, 20, trig, nullptr, 1.0) == 26);
    assert(trig);
    assert(AbilitySystem::ApplyAttackerMultiplier(techHero, 20, trig, nullptr, 1.5) == 20);
    assert(!trig);

    // 3. 見切りの目倍率 (2.25倍) & 清めの血 / 寝ずの番無効化
    Player sniper(0, 0, 100, 20, 20);
    sniper.setAbility(ABILITY_KEEN_EYE);
    assert(AbilitySystem::GetCritMultiplier(sniper) == ABILITY_KEEN_EYE_CRIT_MULTIPLIER);

    Player immuneHero(0, 0, 100, 20, 20);
    immuneHero.setAbility(ABILITY_CLEAN_BLOOD);
    immuneHero.applyPoison(5);
    assert(!immuneHero.isPoisoned());

    Player vitalHero(0, 0, 100, 20, 20);
    vitalHero.setAbility(ABILITY_NIGHT_WATCH);
    assert(!vitalHero.applySleep(3));
    assert(!vitalHero.isSleeping());

    // ねむりやしびれは重ねがけされず、解けたあともしばらくはかからない
    Player lockedHero(0, 0, 100, 20, 20);
    assert(lockedHero.applySleep(2));
    assert(!lockedHero.applySleep(5) && !lockedHero.applyStun(3));
    assert(lockedHero.getSleepTurns() == 2 && !lockedHero.isStunned());
    assert(lockedHero.consumeSleep() && lockedHero.consumeSleep());
    for (int i = 0; i < RECOVERY_GUARD_TURNS; ++i)
    {
        assert(!lockedHero.applySleep(3) && !lockedHero.applyStun(1));
        lockedHero.tickSpecialCooldown();
    }
    assert(lockedHero.applyStun(1));

    // 影には重ねがけできる
    Enemy lockedEnemy(DEKA, 0);
    assert(lockedEnemy.applyStun(1) && lockedEnemy.applySleep(3) && lockedEnemy.applySleep(5));
    assert(lockedEnemy.getSleepTurns() == 5);

    // 4. いがぐり（隣接反撃）＆ 灯すくい（15%回復）
    Player attacker(0, 0, 100, 20, 20);
    attacker.setDataPos(Ivec2(10, 10));
    Enemy roughEnemy(GURI, 0);
    roughEnemy.setAbility(ABILITY_BURR_COAT);
    roughEnemy.setDataPos(Ivec2(10, 11));
    const int hpBeforeReflect = attacker.getNowHP();
    AbilitySystem::ApplyOnHitContact(attacker, roughEnemy, nullptr);
    assert(attacker.getNowHP() == hpBeforeReflect - (100 / ABILITY_BURR_COAT_DIVISOR));

    attacker.setAbility(ABILITY_LIGHT_GLEANER);
    attacker.setNowHP(50);
    const int regen = AbilitySystem::TriggerLightGleaner(attacker, nullptr);
    assert(regen == 15);
    assert(attacker.getNowHP() == 65);

    // 5. 直線貫通（篝火の帯）で2体同時命中
    Player caster(0, 0, 100, 25, 20);
    caster.setAbility(ABILITY_NONE);
    caster.setDataPos(Ivec2(10, 10));
    caster.setDir(RIGHT);
    caster.setSkillSlot(0, SKILL_BONFIRE_WAVE);

    std::vector<Enemy> enemies;
    enemies.emplace_back(YUMMY, 0);
    enemies[0].setDataPos(Ivec2(11, 10));
    enemies.emplace_back(YUMMY, 1);
    enemies[1].setDataPos(Ivec2(13, 10));
    assert(SkillSystem::ExecutePlayerSkill(0, caster, enemies, dungeon, nullptr));
    assert(enemies[0].getNowHP() < enemies[0].getMaxHP());
    assert(enemies[1].getNowHP() < enemies[1].getMaxHP());

    // 6. 広範囲（地鳴り: 2マス範囲）・ドレイン（吸い根）・確定急所（三日月斬り）・倍速（追い風）
    enemies.emplace_back(YUMMY, 2);
    enemies[2].setDataPos(Ivec2(12, 12)); // 2マス斜め
    caster.setSkillSlot(1, SKILL_EARTH_RUMBLE);
    assert(SkillSystem::ExecutePlayerSkill(1, caster, enemies, dungeon, nullptr));
    assert(enemies[2].getNowHP() < enemies[2].getMaxHP());

    caster.setNowHP(50);
    caster.setSkillSlot(2, SKILL_ROOT_SIP);
    caster.setDir(RIGHT);
    assert(SkillSystem::ExecutePlayerSkill(2, caster, enemies, dungeon, nullptr));
    assert(caster.getNowHP() > 50);

    caster.setSkillSlot(3, SKILL_TAILWIND);
    assert(SkillSystem::ExecutePlayerSkill(3, caster, enemies, dungeon, nullptr));
    assert(caster.isSpeedBoosted());
    assert(caster.getSpeedBoostTurns() == SKILL_TAILWIND_TURNS);

    // 7. 味方全体回復＆状態異常解除（夜明けの鐘）
    caster.setNowHP(40);
    caster.applyPoison(4);
    std::vector<Partner> partners;
    partners.emplace_back(SPECIES_THUNDER_OWL, 1);
    partners[0].setNowHP(20);
    partners[0].applyPoison(4);
    caster.setSkillSlot(0, SKILL_DAWN_BELL);
    assert(SkillSystem::ExecutePlayerSkill(0, caster, enemies, dungeon, nullptr, &partners));
    assert(caster.getNowHP() == 70);
    assert(!caster.isPoisoned());
    assert(partners[0].getNowHP() > 20);
    assert(!partners[0].isPoisoned());

    std::cout << "[PASS] Expanded Skills and Abilities tests passed!" << std::endl;
}

void test_enemy_specs_and_threat()
{
    std::cout << "Testing enemy specs and threat scaling..." << std::endl;

    // 全種別に名前・手帳の説明・能力が入り、並びが列挙と一致していること
    for (int i = 0; i < static_cast<int>(ENEMY_TYPE_NUMBER); ++i)
    {
        const auto type = static_cast<ENEMY_TYPE>(i);
        const EnemySpec& spec = Enemy::GetSpec(type);
        assert(spec.type == type);
        assert(!spec.name.empty() && !spec.note.empty());
        assert(spec.hp > 0 && spec.str > 0 && spec.exp > 0);
        assert(spec.chargeName.empty() == !Enemy::IsBossType(type));

        const Enemy enemy(type, i);
        assert(enemy.isBoss() == Enemy::IsBossType(type));
        assert(enemy.getNowHP() == spec.hp && enemy.getSTR() == spec.str);
    }

    // 深さによる強化は HP を満たしたまま行い、コピーしても失われない
    Enemy strong(HUSK, 0);
    const int baseHp = strong.getMaxHP();
    strong.applyThreat(5);
    assert(strong.getMaxHP() == baseHp + baseHp * THREAT_HP_PERCENT * 5 / 100);
    assert(strong.getNowHP() == strong.getMaxHP());
    const Enemy copied(strong);
    assert(copied.getMaxHP() == strong.getMaxHP() && copied.getSTR() == strong.getSTR());

    std::cout << "[PASS] Enemy spec tests passed!" << std::endl;
}

void test_boss_charge_and_sealed_stairs()
{
    std::cout << "Testing boss charge attack and sealed stairs..." << std::endl;

    CELL_TYPE floor[FLOOR_H][FLOOR_W];
    std::vector<Tile> tiles;
    for (int y = 0; y < FLOOR_H; ++y)
    {
        for (int x = 0; x < FLOOR_W; ++x)
        {
            floor[y][x] = FLOOR;
            tiles.emplace_back(x * TILE_W, y * TILE_H, FLOOR);
        }
    }

    EventBus bus;
    int charges = 0;
    int releases = 0;
    bus.Subscribe<BossChargeEvent>([&](const BossChargeEvent&) { charges++; });
    bus.Subscribe<SkillUsedEvent>([&](const SkillUsedEvent& e) { if (e.slotIndex < 0) { releases++; } });

    Player player(0, 0, 500, 20, 20);
    player.setDataPos(Ivec2(10, 10));
    Enemy boss(BOSS_ANTLER, 0);
    boss.setDataPos(Ivec2(11, 10));

    // 大技は必ず1ターンの溜めを挟み、範囲の外へ逃げれば当たらない
    while (!boss.isCharging())
    {
        assert(charges == 0);
        EnemyAIController::UpdateBossCharge(boss, player, nullptr, &bus);
    }
    assert(charges == 1 && releases == 0);
    player.setDataPos(Ivec2(10 - BOSS_CHARGE_RANGE - 1, 10));
    const int hpBefore = player.getNowHP();
    assert(EnemyAIController::UpdateBossCharge(boss, player, nullptr, &bus));
    assert(!boss.isCharging() && releases == 1);
    assert(player.getNowHP() == hpBefore);

    // 範囲に残っていれば当たる
    player.setDataPos(Ivec2(10, 10));
    while (!boss.isCharging())
    {
        EnemyAIController::UpdateBossCharge(boss, player, nullptr, &bus);
    }
    EnemyAIController::UpdateBossCharge(boss, player, nullptr, &bus);
    assert(player.getNowHP() < hpBefore);

    // 主が生きているあいだは階段を降りられず、倒すと降りられる（主は戻ってこない）
    floor[10][10] = STEP;
    std::vector<Enemy> enemies = {boss};
    enemies[0].setDataPos(Ivec2(30, 30));
    TurnSystem turns;
    int goalCount = 0;
    const auto goal = [&]() { return (++goalCount % 2 == 0) ? Ivec2(30, 30) : Ivec2(33, 32); };
    const auto playOneTurn = [&]() {
        turns.OnPlayerActionStarted();
        for (int i = 0; i < 600 && turns.GetPhase() != TurnPhase::PLAYER_INPUT && turns.GetPhase() != TurnPhase::FLOOR_CLEARED; ++i)
        {
            turns.Update(player, enemies, tiles, floor, goal, &bus);
        }
    };
    playOneTurn();
    assert(turns.GetPhase() == TurnPhase::PLAYER_INPUT);
    enemies[0].setNowHP(0);
    enemies[0].setState(DEAD);
    floor[10][10] = FLOOR;
    playOneTurn();
    assert(enemies.empty());

    // ふつうの影も、倒したらその場でわき直さずにいなくなる
    enemies = {Enemy(DEKA, 1), Enemy(DEKA, 2)};
    enemies[0].setDataPos(Ivec2(30, 30));
    enemies[1].setDataPos(Ivec2(33, 32));
    enemies[0].setNowHP(0);
    enemies[0].setState(DEAD);
    playOneTurn();
    assert(enemies.size() == 1 && enemies[0].ID == 2);
    enemies.clear();

    // ねむりが解けたターンのあと、続けて動けるターン数
    player.clearStatusConditions();
    assert(player.applySleep(1) && player.consumeSleep());
    playOneTurn();
    int freeTurns = 0;
    while (player.isGuardedFromLock())
    {
        playOneTurn();
        freeTurns++;
    }
    assert(freeTurns == RECOVERY_GUARD_TURNS - 1);
    floor[10][10] = STEP;
    playOneTurn();
    assert(turns.GetPhase() == TurnPhase::FLOOR_CLEARED);

    std::cout << "[PASS] Boss tests passed!" << std::endl;
}

void test_new_abilities()
{
    std::cout << "Testing new abilities..." << std::endl;

    Player hero(0, 0, 100, 20, 20);
    Enemy target(YUMMY, 0);
    hero.setAbility(ABILITY_FINISHER);
    assert(AbilitySystem::ApplyFinisher(hero, target, 20) == 20);
    target.setNowHP(target.getMaxHP() / 2 - 1);
    assert(AbilitySystem::ApplyFinisher(hero, target, 20) == 26);

    hero.setAbility(ABILITY_INSPIRATION);
    int inspired = 0;
    for (int i = 0; i < 2000; ++i)
    {
        inspired += AbilitySystem::RollInspiration(hero) ? 1 : 0;
    }
    assert(inspired > 300 && inspired < 700);
    hero.setAbility(ABILITY_NONE);
    assert(!AbilitySystem::RollInspiration(hero));

    std::cout << "[PASS] New ability tests passed!" << std::endl;
}

void test_reached_tiles_match_hits()
{
    std::cout << "Testing reached tiles preview..." << std::endl;

    // 示したマスと、実際に当たるマスが、どの灯技・どの向きでも一致する
    CELL_TYPE cells[FLOOR_H][FLOOR_W];
    for (auto& row : cells) { for (auto& cell : row) { cell = FLOOR; } }
    const Ivec2 origin(20, 20);
    cells[20][23] = PILLAR; // 右の3マス先に壁
    for (int id = SKILL_LANTERN_BASH; id < SKILL_ID_NUMBER; ++id)
    {
        const SkillData& skill = SkillDatabase::Get(static_cast<SKILL_ID>(id));
        const bool attack = skill.shape != SkillShape::SELF && skill.shape != SkillShape::PARTY_HEAL;
        for (const DIRECTION dir : {LEFT, RIGHT, UP, DOWN})
        {
            const auto alone = SkillSystem::ReachedTiles(skill, origin, dir, {}, cells);
            if (!attack)
            {
                assert(alone.size() == 1 && alone.front() == origin);
                continue;
            }
            for (int y = origin.y - 6; y <= origin.y + 6; ++y)
            {
                for (int x = origin.x - 6; x <= origin.x + 6; ++x)
                {
                    const Ivec2 at(x, y);
                    if (at == origin || cells[y][x] != FLOOR)
                    {
                        continue;
                    }
                    Player hero(0, 0, 100, 20, 20);
                    hero.setDataPos(origin);
                    hero.setDir(dir);
                    hero.setSkillSlot(0, skill.id);
                    std::vector<Enemy> foes{Enemy(YUMMY, 0)};
                    foes[0].setDataPos(at);
                    foes[0].setAbility(ABILITY_NONE);
                    const int before = foes[0].getNowHP();
                    assert(SkillSystem::ExecutePlayerSkill(0, hero, foes, cells));
                    const bool hit = foes[0].getNowHP() < before || foes[0].isSleeping() || foes[0].getState() == DEAD;
                    const bool shown = std::find(alone.begin(), alone.end(), at) != alone.end();
                    assert(hit == shown);
                }
            }
        }
    }

    // 貫通しない直線は、手前の敵で止まる
    std::vector<Enemy> foes{Enemy(YUMMY, 0)};
    foes[0].setDataPos(origin + Ivec2(-2, 0));
    assert(SkillSystem::ReachedTiles(SkillDatabase::Get(SKILL_SPARK_NEEDLE), origin, LEFT, foes, cells).size() == 2);
    assert(SkillSystem::ReachedTiles(SkillDatabase::Get(SKILL_BONFIRE_WAVE), origin, LEFT, foes, cells).size() == 4);
    assert(SkillSystem::ReachedTiles(SkillDatabase::Get(SKILL_BONFIRE_WAVE), origin, RIGHT, {}, cells).size() == 2);

    std::cout << "[PASS] Reached tiles tests passed!" << std::endl;
}

int main()
{
    test_event_bus();
    test_combat_system();
    test_astar_finder();
    test_commands_and_turn();
    test_p3_combat_and_ai();
    test_p3_skills_and_abilities();
    test_expanded_skills_and_abilities();
    test_enemy_specs_and_threat();
    test_boss_charge_and_sealed_stairs();
    test_new_abilities();
    test_reached_tiles_match_hits();

    std::cout << "\n=== All Architecture tests passed successfully! ===" << std::endl;
    return 0;
}
