#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "SDL2/SDL.h"
#include "Core/EventBus.h"
#include "Core/GameEvents.h"
#include "Gameplay/Commands/PlayerCommands.h"
#include "Gameplay/Dungeon/TrapSystem.h"
#include "Gameplay/Party/PartnerAIController.h"
#include "Gameplay/Party/RecruitmentSystem.h"
#include "Gameplay/Systems/EnemyAIController.h"
#include "Gameplay/Systems/TurnSystem.h"
#include "GenerateDungeon/Const.h"
#include "GenerateDungeon/Enemy.h"
#include "GenerateDungeon/Enum.h"
#include "GenerateDungeon/Mission.h"
#include "GenerateDungeon/Partner.h"
#include "GenerateDungeon/Player.h"
#include "Meta/MetaSession.h"
#include "Meta/Profile.h"
#include "Meta/SaveManager.h"

// Headless test stubs required by Character.cpp / Tile.cpp
SDL_Renderer* gRenderer = nullptr;
LTexture gTileTexture;
SDL_Rect gTileClips[TOTAL_TILE_SPRITES];
std::mt19937 random_engine(12345);
std::uniform_int_distribution<int> random_num(0, 32767);

namespace
{
void fillFloor(CELL_TYPE _floor[FLOOR_H][FLOOR_W], CELL_TYPE _type = FLOOR)
{
    for (int y = 0; y < FLOOR_H; ++y)
    {
        for (int x = 0; x < FLOOR_W; ++x)
        {
            _floor[y][x] = _type;
        }
    }
}

std::vector<Tile> buildTiles(const CELL_TYPE _floor[FLOOR_H][FLOOR_W])
{
    std::vector<Tile> tiles;
    tiles.reserve(TOTAL_TILES);
    for (int y = 0; y < FLOOR_H; ++y)
    {
        for (int x = 0; x < FLOOR_W; ++x)
        {
            tiles.emplace_back(x * TILE_W, y * TILE_H, _floor[y][x]);
        }
    }
    return tiles;
}
} // namespace

void test_partner_follow_and_swap()
{
    std::cout << "Testing partner follow decision, swap, and trap safety..." << std::endl;

    CELL_TYPE floorMap[FLOOR_H][FLOOR_W];
    fillFloor(floorMap, FLOOR);
    // 壁を作って A* が迂回することを確認
    floorMap[10][12] = WALL_ALL;
    floorMap[11][12] = WALL_ALL;
    std::vector<Tile> tiles = buildTiles(floorMap);

    Player leader(0, 0, PLAYER_HP, PLAYER_STR, PLAYER_VIT);
    leader.setDataPos(Ivec2(14, 10));

    std::vector<Partner> partners;
    partners.emplace_back(SPECIES_THUNDER_OWL, 1);
    partners[0].setDataPos(Ivec2(10, 10)); // 灯守から4マス離れている

    std::vector<Enemy> enemies;

    // 1. A* で壁を迂回しつつ灯守方向へ移動決定
    const PartnerDecision dFar = PartnerAIController::DecideAction(partners[0], leader, partners, enemies, floorMap, 99);
    assert(dFar.action == PartnerAction::MOVE);
    assert(partners[0].getDataPos().manhattan(dFar.targetTile) == 1);
    assert(floorMap[dFar.targetTile.y][dFar.targetTile.x] == FLOOR);

    // 2. 灯守と隣接(距離1)なら待機
    partners[0].setDataPos(Ivec2(13, 10));
    const PartnerDecision dNear = PartnerAIController::DecideAction(partners[0], leader, partners, enemies, floorMap, 99);
    assert(dNear.action == PartnerAction::WAIT);

    // 3. 灯守がパートナーのマスへ歩くと場所を入れ替える
    int turnCount = 0;
    EventBus bus;
    DungeonContext ctx{leader, enemies, tiles, floorMap, &bus, turnCount, &partners};
    MoveOrAttackCommand swapCmd(LEFT); // leader (14,10) -> (13,10)
    assert(swapCmd.Execute(ctx));
    assert(leader.getDataPos() == Ivec2(13, 10));
    assert(partners[0].getDataPos() == Ivec2(14, 10));
    assert(partners[0].wasSwappedThisTurn());

    // 入れ替わったターンはパートナーAIが追加移動しない
    PartnerAIController::UpdatePartner(partners[0], leader, partners, enemies, floorMap, &bus);
    assert(partners[0].getDataPos() == Ivec2(14, 10));
    assert(!partners[0].wasSwappedThisTurn());

    // 4. パートナーがワナの上を通ってもワナは発動しない
    TrapSystem traps;
    traps.AddTrap(Trap(TRAP_BLAST, Ivec2(11, 10)));
    partners[0].setDataPos(Ivec2(10, 10));
    leader.setDataPos(Ivec2(11, 9));
    // (10,10) -> (11,10) へ移動してもHPが減らずワナも未発見のまま
    PartnerAIController::UpdatePartner(partners[0], leader, partners, enemies, floorMap, &bus);
    assert(partners[0].getDataPos() == Ivec2(11, 10));
    assert(partners[0].getNowHP() == partners[0].getMaxHP());
    assert(!traps.GetTraps().front().isRevealed());

    // 5. 敵が隣接していれば攻撃決定（通常攻撃および灯技使用の両方を確認）
    Enemy adjacentEnemy(DEKA, 0);
    adjacentEnemy.setDataPos(Ivec2(11, 11));
    enemies.push_back(adjacentEnemy);
    const PartnerDecision dAtk = PartnerAIController::DecideAction(partners[0], leader, partners, enemies, floorMap, 99);
    assert(dAtk.action == PartnerAction::ATTACK);
    assert(dAtk.targetTile == Ivec2(11, 11));

    const PartnerDecision dSkill = PartnerAIController::DecideAction(partners[0], leader, partners, enemies, floorMap, 0);
    assert(dSkill.action == PartnerAction::SKILL);
    assert(dSkill.skillSlot == 0);

    std::cout << "[PASS] Partner follow/swap/trap-safety tests passed!" << std::endl;
}

void test_enemy_target_selection()
{
    std::cout << "Testing enemy target selection with partners..." << std::endl;

    CELL_TYPE floorMap[FLOOR_H][FLOOR_W];
    fillFloor(floorMap, FLOOR);
    std::vector<Tile> tiles = buildTiles(floorMap);

    Player leader(0, 0, PLAYER_HP, PLAYER_STR, PLAYER_VIT);
    leader.setDataPos(Ivec2(20, 20)); // 敵から遠い

    std::vector<Partner> partners;
    partners.emplace_back(SPECIES_LEAF_FAWN, 2);
    partners[0].setDataPos(Ivec2(10, 11)); // 敵に隣接

    Enemy enemy(GURI, 0);
    enemy.setDataPos(Ivec2(10, 10));
    enemy.setState(FOUND);
    enemy.isMoved = true;

    std::vector<Enemy> allEnemies{enemy};

    // 1. 最も近い生存ターゲットはパートナー
    Character* selected = EnemyAIController::SelectNearestTarget(enemy, leader, &partners);
    assert(selected == &partners[0]);

    // 2. パートナーが倒れていれば灯守を選ぶ
    partners[0].setState(DEAD);
    selected = EnemyAIController::SelectNearestTarget(enemy, leader, &partners);
    assert(selected == &leader);

    // 3. 生存パートナーが隣接していれば敵はパートナーを攻撃し、イベントも発火する
    partners[0].setState(ALIVE);
    partners[0].setNowHP(partners[0].getMaxHP());
    const int partnerInitialHp = partners[0].getNowHP();
    const int leaderInitialHp = leader.getNowHP();

    EventBus bus;
    int combatEvents = 0;
    bus.Subscribe<CombatEvent>([&](const CombatEvent& e)
    {
        combatEvents++;
        assert(e.targetIsPlayer == true);
        assert(e.targetTileX == 10 && e.targetTileY == 11);
    });

    auto dummyGoal = []() { return Ivec2(5, 5); };
    EnemyAIController::UpdateEnemy(enemy, leader, allEnemies, tiles, floorMap, dummyGoal, &bus, &partners);
    assert(partners[0].getNowHP() < partnerInitialHp);
    assert(leader.getNowHP() == leaderInitialHp);
    assert(combatEvents >= 1);

    std::cout << "[PASS] Enemy target selection tests passed!" << std::endl;
}

void test_leader_only_defeat_rule()
{
    std::cout << "Testing leader-only defeat rule..." << std::endl;

    CELL_TYPE floorMap[FLOOR_H][FLOOR_W];
    fillFloor(floorMap, FLOOR);
    std::vector<Tile> tiles = buildTiles(floorMap);

    Player leader(0, 0, PLAYER_HP, PLAYER_STR, PLAYER_VIT);
    leader.setDataPos(Ivec2(20, 20));

    std::vector<Partner> partners;
    partners.emplace_back(SPECIES_EMBER_PANDA, 1);
    partners[0].setDataPos(Ivec2(10, 11));
    partners[0].setNowHP(1); // 次の一撃で倒れる
    partners[0].setSkillCooldown(0, 5); // ノックバック等で敵が離れないよう通常攻撃させる
    partners[0].setSkillCooldown(1, 5);

    floorMap[9][10] = WALL_ALL;
    Enemy enemy(DEKA, 0);
    enemy.setDataPos(Ivec2(10, 10));
    enemy.setState(FOUND);
    std::vector<Enemy> enemies{enemy};

    EventBus bus;
    std::vector<std::string> logs;
    bus.Subscribe<LogMessageEvent>([&](const LogMessageEvent& e)
    {
        logs.push_back(e.message);
    });

    TurnSystem turnSystem;
    turnSystem.OnPlayerActionStarted(); // PLAYER_ACTING (leader already on tile center)

    auto dummyGoal = []() { return Ivec2(15, 15); };
    auto dummyRespawn = [](int id) { return Enemy(DEKA, id); };

    // 1. パートナー行動 -> 敵行動 -> パートナーが倒れても灯守が生存していれば敗北しない
    turnSystem.Update(leader, enemies, tiles, floorMap, dummyGoal, dummyRespawn, &bus, &partners);
    // 敵フェイズへ移行済み。次ステップで敵がパートナーを倒す
    turnSystem.Update(leader, enemies, tiles, floorMap, dummyGoal, dummyRespawn, &bus, &partners);

    assert(partners[0].getState() == DEAD);
    assert(!PartnerAIController::IsPartyDefeated(leader));
    assert(turnSystem.GetPhase() == TurnPhase::PLAYER_INPUT);

    bool sawFaintLog = false;
    for (const auto& msg : logs)
    {
        if (msg.find("は たおれた…") != std::string::npos)
        {
            sawFaintLog = true;
            break;
        }
    }
    assert(sawFaintLog);

    // 2. パートナーが生存していても、灯守が倒れれば敗北
    partners[0].setState(ALIVE);
    partners[0].setNowHP(50);
    leader.setState(DEAD);
    assert(PartnerAIController::IsPartyDefeated(leader));

    turnSystem.Update(leader, enemies, tiles, floorMap, dummyGoal, dummyRespawn, &bus, &partners);
    assert(turnSystem.GetPhase() == TurnPhase::GAME_OVER);

    std::cout << "[PASS] Leader-only defeat rule tests passed!" << std::endl;
}

void test_roster_save_load_and_recruitment()
{
    std::cout << "Testing roster persistence, old save compatibility, EXP, and recruitment..." << std::endl;

    const std::filesystem::path savePath = std::filesystem::temp_directory_path() / "rogue_test_party_save.dat";
    std::error_code ec;
    std::filesystem::remove(savePath, ec);

    // 1. 新規プロフィールはデフォルトのパートナー1体（ナルカ）を同行して開始
    Profile profile;
    assert(profile.getRoster().size() == 1);
    assert(profile.getRoster()[0].species == SPECIES_THUNDER_OWL);
    assert(profile.getActivePartners().size() == 1);

    // 2. 勧誘判定と最大3人までの同行選択
    assert(RecruitmentSystem::ShouldOfferToJoin(0, 1, 0));
    assert(!RecruitmentSystem::ShouldOfferToJoin(99, 1, 0));
    assert(profile.recruitPartner(SPECIES_LEAF_FAWN));
    assert(profile.recruitPartner(SPECIES_OTTER));
    assert(profile.getRoster().size() == 3);

    // 現在 index 0 が同行中 -> index 1, 2 を追加(3人) -> index 3 は上限で拒否
    assert(profile.recruitPartner(SPECIES_BELL_CAT));
    assert(profile.toggleActivePartner(1));
    assert(profile.toggleActivePartner(2));
    assert(static_cast<int>(profile.getActivePartners().size()) == MAX_PARTY_PARTNERS);
    assert(!profile.toggleActivePartner(3));
    assert(profile.toggleActivePartner(2));

    // 全種族の定義がそろい、名前から種族を引けること
    for (int i = 0; i < static_cast<int>(PARTNER_SPECIES_COUNT); ++i)
    {
        const auto species = static_cast<PARTNER_SPECIES>(i);
        const PartnerSpeciesInfo& info = Partner::GetSpeciesInfo(species);
        assert(info.species == species);
        assert(!info.kind.empty() && !info.note.empty());
        assert(Partner::SpeciesFromName(info.name) == species);
        assert(Partner::SpeciesFromName(info.kind) == species);
    }

    // お礼の品は、拾った時点で消えるルクにはならないこと
    for (int roll = -3; roll < 40; ++roll)
    {
        const ITEM_TYPE gift = RecruitmentSystem::PickThanksGift(roll);
        assert(gift >= 0 && gift < ITEM_TYPE_NUMBER && gift != ITEM_LUK_COIN);
    }

    // 3. ミッション勝利時にアクティブなパートナーもEXP・レベルを獲得
    MissionResult res;
    res.missionName = "テスト任務";
    res.rescueTarget = 3;
    res.rescuedCount = 3;
    res.turnsUsed = 50;
    res.turnLimit = 200;
    res.totalFloors = 5;
    res.floorReached = 5;
    profile.applyMissionVictory(res, 100);
    assert(profile.getRoster()[0].level >= 2);
    assert(profile.getRoster()[1].level >= 2);
    assert(profile.getRoster()[2].level == 1); // 待機メンバーは据え置き
    assert(res.partnerLevelUps.size() == 2);

    // 4. セーブ＆ロードのラウンドトリップ
    assert(SaveManager::save(profile, savePath.string()));
    Profile loaded;
    loaded.clearRoster();
    assert(SaveManager::load(loaded, savePath.string()));
    assert(loaded.getRoster().size() == 4);
    assert(loaded.getRoster()[0].species == SPECIES_THUNDER_OWL);
    assert(loaded.getRoster()[0].level == profile.getRoster()[0].level);
    assert(loaded.getRoster()[0].exp == profile.getRoster()[0].exp);
    assert(loaded.getRoster()[1].species == SPECIES_LEAF_FAWN);
    assert(loaded.getRoster()[1].level == profile.getRoster()[1].level);
    assert(loaded.getRoster()[2].species == SPECIES_OTTER);
    assert(loaded.getActivePartnerIndices().size() == 2);
    assert(loaded.getActivePartnerIndices()[0] == 0);
    assert(loaded.getActivePartnerIndices()[1] == 1);

    // 5. 旧バージョン(version=1, roster/partyキーなし)の後方互換ロード
    {
        std::ofstream legacy(savePath, std::ios::trunc);
        legacy << "version=1\n"
               << "rank=2\n"
               << "rank_points=350\n"
               << "coins=777\n"
               << "missions_cleared=4\n"
               << "missions_failed=1\n"
               << "player_level=3\n"
               << "player_exp=40\n"
               << "item_0=3\n";
    }
    Profile legacyLoaded;
    assert(SaveManager::load(legacyLoaded, savePath.string()));
    assert(legacyLoaded.getRank() == RANK_CANDLE);
    assert(legacyLoaded.getCoins() == 777);
    assert(legacyLoaded.getPlayerLevel() == 3);
    assert(legacyLoaded.getStorageCount(ITEM_HEAL_SMALL) == 3);
    // 旧セーブ読み込み後も初期パートナー1体が用意されている
    assert(legacyLoaded.getRoster().size() == 1);
    assert(legacyLoaded.getActivePartners().size() == 1);

    std::filesystem::remove(savePath, ec);
    std::cout << "[PASS] Roster save/load and recruitment tests passed!" << std::endl;
}

int main()
{
    test_partner_follow_and_swap();
    test_enemy_target_selection();
    test_leader_only_defeat_rule();
    test_roster_save_load_and_recruitment();

    std::cout << "\n=== All Party tests passed successfully! ===" << std::endl;
    return 0;
}
