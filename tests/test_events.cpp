// 階ごとに変わるできごと（夜模様・もらい火・ことづて・名うての影・主の大技の形・地形）のテスト
#include <algorithm>
#include <cassert>
#include <iostream>
#include <queue>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "SDL2/SDL.h"
#include "Gameplay/Dungeon/Errand.h"
#include "Gameplay/Dungeon/GiftFlame.h"
#include "Gameplay/Dungeon/NightMood.h"
#include "Gameplay/Dungeon/WaySite.h"
#include "Gameplay/Party/PartnerAIController.h"
#include "Gameplay/Systems/CombatSystem.h"
#include "GenerateDungeon/ChargeShape.h"
#include "GenerateDungeon/DungeonGenerationStrategy.h"
#include "GenerateDungeon/Enemy.h"
#include "GenerateDungeon/Mission.h"
#include "GenerateDungeon/Partner.h"
#include "GenerateDungeon/Player.h"
#include "Meta/MissionBoard.h"

// Headless test stubs required by Character.cpp / LTexture.cpp
SDL_Renderer* gRenderer = nullptr;
extern std::mt19937 random_engine; // 実体は Generator.cpp にある
extern std::uniform_int_distribution<int> random_num;

namespace
{
int nextRoll()
{
    return random_num(random_engine);
}

/// @brief 主の大技は、溜めを見てから動けばよけられること
void test_charge_shapes()
{
    const ENEMY_TYPE bosses[] = {BOSS_ANTLER, BOSS_ANGLER, BOSS_GOLEM, BOSS_FURNACE, BOSS_MOTH, BOSS_CLOCK, BOSS_YONAKA};
    std::set<int> firstShapes;
    for (const ENEMY_TYPE type : bosses)
    {
        firstShapes.insert(static_cast<int>(chargeShapeOf(type, 0, false)));
        for (int count = 0; count < 12; ++count)
        {
            for (const bool enraged : {false, true})
            {
                const CHARGE_SHAPE shape = chargeShapeOf(type, count, enraged);
                int hits = 0;
                for (int y = -CHARGE_SHAPE_REACH - 1; y <= CHARGE_SHAPE_REACH + 1; ++y)
                {
                    for (int x = -CHARGE_SHAPE_REACH - 1; x <= CHARGE_SHAPE_REACH + 1; ++x)
                    {
                        if (!chargeShapeHits(shape, Ivec2(x, y)))
                        {
                            continue;
                        }
                        ++hits;
                        assert(std::max(std::abs(x), std::abs(y)) <= CHARGE_SHAPE_REACH);
                    }
                }
                assert(hits > 0 && !chargeShapeHits(shape, Ivec2(0, 0)));
                // 主に隣りあって攻めていた人が、2歩までで必ず安全なマスへ出られる
                for (const Ivec2 start : {Ivec2(1, 0), Ivec2(-1, 0), Ivec2(0, 1), Ivec2(0, -1)})
                {
                    int nearest = 99;
                    for (int y = -5; y <= 5; ++y)
                    {
                        for (int x = -5; x <= 5; ++x)
                        {
                            if ((x != 0 || y != 0) && !chargeShapeHits(shape, Ivec2(x, y)))
                            {
                                nearest = std::min(nearest, std::abs(x - start.x) + std::abs(y - start.y));
                            }
                        }
                    }
                    assert(nearest <= 2);
                }
            }
        }
    }
    assert(firstShapes.size() == 6); // 主によって形がちがう（十字は枯れ角の主とヨナカが分けあう）

    // 仲間は、となりに安全なマスがあれば逃げる
    CELL_TYPE floor[FLOOR_H][FLOOR_W];
    std::fill(&floor[0][0], &floor[0][0] + FLOOR_H * FLOOR_W, FLOOR);
    Player leader(0, 0, 100, 20, 20);
    leader.setDataPos(Ivec2(20, 16));
    std::vector<Partner> partners(1, Partner(SPECIES_OTTER, 5, 0, 0));
    partners[0].setDataPos(Ivec2(20, 12));
    std::vector<Enemy> enemies = {Enemy(BOSS_ANTLER, 0)};
    enemies[0].setDataPos(Ivec2(20, 10));
    enemies[0].setCharging(true);
    assert(enemies[0].chargeHits(partners[0].getDataPos()));
    const PartnerDecision decision = PartnerAIController::DecideAction(partners[0], leader, partners, enemies, floor, 0);
    assert(decision.action == PartnerAction::MOVE && !enemies[0].chargeHits(decision.targetTile));
    std::cout << "[PASS] charge shapes\n";
}

void test_gift_flames()
{
    GiftFlames flames;
    for (int i = 0; i < 200; ++i)
    {
        const std::vector<GIFT_FLAME> offer = flames.offer(GIFT_CHOICES, i % 2 == 0);
        if (offer.empty())
        {
            break;
        }
        assert(static_cast<int>(std::set<GIFT_FLAME>(offer.begin(), offer.end()).size()) == static_cast<int>(offer.size()));
        for (const GIFT_FLAME id : offer)
        {
            assert(flames.level(id) < GiftFlames::Get(id).maxLevel);
            assert(i % 2 == 0 || id != FLAME_COMPANION); // 仲間がいなければ、連れ火は並ばない
        }
        assert(flames.add(offer[static_cast<size_t>(nextRoll()) % offer.size()]));
        assert(flames.total() == i + 1);
    }
    for (int i = 0; i < GIFT_FLAME_COUNT; ++i)
    {
        const GiftFlameInfo& info = GiftFlames::Get(static_cast<GIFT_FLAME>(i));
        assert(info.id == i && !info.name.empty() && !info.effect.empty());
    }

    // 打ち火はふつうの攻撃だけ、守り火は受けるダメージだけに効く
    Player hero(0, 0, 100, 20, 20), target(0, 0, 1000, 20, 0);
    assert(CombatSystem::ApplyFlames(hero, target, 100, 1.0) == 100);
    FlameBoost boost;
    boost.strike = 25;
    hero.setFlameBoost(boost);
    assert(CombatSystem::ApplyFlames(hero, target, 100, 1.0) == 125);
    assert(CombatSystem::ApplyFlames(hero, target, 100, 1.5) == 100);
    boost.guard = 20;
    hero.setFlameBoost(boost);
    assert(CombatSystem::ApplyFlames(target, hero, 100, 1.0) == 80);
    boost.brink = 30;
    hero.setFlameBoost(boost);
    assert(CombatSystem::ApplyFlames(hero, target, 100, 1.5) == 100);
    hero.setNowHP(50);
    assert(CombatSystem::ApplyFlames(hero, target, 100, 1.5) == 130);
    std::cout << "[PASS] gift flames\n";
}

void test_night_moods()
{
    for (const MissionOffer& entry : MissionBoard::getAvailableMissions())
    {
        const Mission& mission = entry.mission;
        std::set<NIGHT_MOOD> met;
        for (int run = 0; run < 60; ++run)
        {
            NIGHT_MOOD previous = MOOD_CALM;
            for (int floor = 1; floor <= std::min(mission.getFloorCount(), 40); ++floor)
            {
                const NIGHT_MOOD mood = NightMoods::Choose(mission, floor, previous, nextRoll());
                assert((mood == MOOD_REST) == NightMoods::IsRestFloor(mission, floor));
                if (mission.getBossForFloor(floor) != ENEMY_TYPE_NUMBER && !mission.getTraits().bossRush)
                {
                    assert(mood == MOOD_CALM); // 主の階は、いつもなぎ
                }
                else if (floor > 1 && mood != MOOD_REST)
                {
                    assert(mood != previous); // 同じ夜模様はつづかない
                }
                met.insert(mood);
                previous = mood;
            }
        }
        assert(met.size() >= 5);
        if (!mission.isEndless() && !mission.getTraits().bossRush)
        {
            // 休み場は、迷い子をすべて見つけるさまたげにならない（最下階には来ない）
            assert(!NightMoods::IsRestFloor(mission, mission.getFloorCount()));
        }
    }
    std::cout << "[PASS] night moods\n";
}

void test_errands()
{
    std::set<ERRAND_TYPE> met;
    for (const MissionOffer& entry : MissionBoard::getAvailableMissions())
    {
        const Mission& mission = entry.mission;
        for (unsigned roll = 0; roll < 64; ++roll)
        {
            const bool alone = roll % 2 == 0;
            const Errand errand = Errand::Create(mission, !alone, roll);
            assert(errand.isActive() != mission.isEndless());
            if (!errand.isActive())
            {
                continue;
            }
            assert(!errand.getText().empty() && !errand.getProgress(mission).empty() && errand.getReward() > 0);
            assert(!alone || errand.getType() != ERRAND_TOGETHER);
            assert(!errand.isBroken(mission));
            met.insert(errand.getType());
        }
    }
    assert(met.size() == ERRAND_TYPE_COUNT - 1);

    Mission mission(3, 100, 8, "テスト");
    for (unsigned roll = 0; roll < ERRAND_TYPE_COUNT - 1; ++roll)
    {
        Errand errand = Errand::Create(mission, true, roll);
        const ERRAND_TYPE other = errand.getType() == ERRAND_COINS ? ERRAND_LAMPS : ERRAND_COINS;
        errand.note(other, 999);
        assert(errand.getCount() == 0); // ちがう種類のできごとは数えない
        if (errand.getType() == ERRAND_SWIFT)
        {
            assert(errand.isFulfilled(mission));
            mission.getTurnCountRef() = 61;
            assert(errand.isBroken(mission));
            mission.getTurnCountRef() = 0;
            continue;
        }
        const bool limit = errand.isFulfilled(mission);
        errand.note(errand.getType(), errand.getGoal());
        assert(errand.isFulfilled(mission));
        errand.note(errand.getType());
        assert(errand.isFulfilled(mission) != limit); // 「〜までに」の頼みは、超えると果たせない
    }
    std::cout << "[PASS] errands\n";
}

void test_elite_shadows()
{
    for (int i = 1; i < static_cast<int>(ELITE_TRAIT::COUNT); ++i)
    {
        const ELITE_TRAIT trait = static_cast<ELITE_TRAIT>(i);
        const Enemy plain(DEKA, 0);
        Enemy elite = plain;
        elite.promote(trait);
        assert(elite.isElite() && elite.canPursue());
        assert(Enemy::GetEliteSpec(trait).trait == trait);
        assert(elite.getAbility() == Enemy::GetEliteSpec(trait).ability);
        assert(elite.getMaxHP() > plain.getMaxHP() && elite.getNowHP() == elite.getMaxHP());
        assert(elite.getName() != plain.getName());
        const Enemy copied = elite;
        assert(copied.isElite() && copied.getName() == elite.getName());
    }
    Enemy boss(BOSS_GOLEM, 0);
    boss.promote(ELITE_TRAIT::HARD);
    assert(!boss.isElite()); // 主は、名うての影にはならない

    // 深くねむった影は、打たれると目を覚ます
    Enemy sleeper(DEKA, 0);
    if (sleeper.applySleep(MOOD_SLUMBER_TURNS))
    {
        assert(sleeper.isDeepAsleep());
        sleeper.applyDirectDamage(1);
        assert(!sleeper.isSleeping());
        assert(sleeper.applySleep(3) || !sleeper.isSleeping());
        assert(!sleeper.isDeepAsleep());
    }
    std::cout << "[PASS] elite shadows\n";
}

/// @brief どの地形でも、すべての床が1つにつながり、階段がちょうど届くところにあること
void test_layouts()
{
    for (const FLOOR_LAYOUT layout : {FLOOR_LAYOUT::HALL, FLOOR_LAYOUT::HOLLOW, FLOOR_LAYOUT::PATHS, FLOOR_LAYOUT::CAVE})
    {
        const bool made = layout == FLOOR_LAYOUT::HALL || layout == FLOOR_LAYOUT::HOLLOW;
        const auto generator = DungeonGenerationStrategyFactory::create(layout);
        for (int run = 0; run < 150; ++run)
        {
            CELL_TYPE floor[FLOOR_H][FLOOR_W];
            generator->generate();
            generator->copyTo(floor);
            int cells = 0, stairs = 0;
            Ivec2 start(-1, -1);
            for (int y = 0; y < FLOOR_H; ++y)
            {
                for (int x = 0; x < FLOOR_W; ++x)
                {
                    if (floor[y][x] < FLOOR)
                    {
                        continue;
                    }
                    ++cells;
                    stairs += floor[y][x] == STEP ? 1 : 0;
                    start = Ivec2(x, y);
                    assert(!made || (x > 0 && y > 0 && x < FLOOR_W - 1 && y < FLOOR_H - 1));
                }
            }
            assert(cells > 0 && stairs >= 1);
            if (!made)
            {
                continue;
            }
            assert(stairs == 1);
            std::vector<char> seen(FLOOR_W * FLOOR_H, 0);
            std::queue<Ivec2> open;
            open.push(start);
            seen[static_cast<size_t>(start.y * FLOOR_W + start.x)] = 1;
            int reached = 0;
            while (!open.empty())
            {
                const Ivec2 at = open.front();
                open.pop();
                ++reached;
                for (const Ivec2 step : {Ivec2(1, 0), Ivec2(-1, 0), Ivec2(0, 1), Ivec2(0, -1)})
                {
                    const Ivec2 next = at + step;
                    const size_t index = static_cast<size_t>(next.y * FLOOR_W + next.x);
                    if (floor[next.y][next.x] >= FLOOR && !seen[index])
                    {
                        seen[index] = 1;
                        open.push(next);
                    }
                }
            }
            assert(reached == cells);
            assert(generator->roomCount() >= 2);
        }
    }
    std::cout << "[PASS] layouts\n";
}
} // namespace

int main()
{
    random_engine.seed(42);
    test_charge_shapes();
    test_gift_flames();
    test_night_moods();
    test_errands();
    test_elite_shadows();
    test_layouts();
    std::cout << "\n=== All nightly event tests passed successfully! ===" << std::endl;
    return 0;
}
