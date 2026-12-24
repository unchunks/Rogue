#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <string>

#include "SDL2/SDL.h"
#include "GenerateDungeon/Const.h"
#include "GenerateDungeon/Enemy.h"
#include "GenerateDungeon/Enum.h"
#include "GenerateDungeon/Item.h"
#include "GenerateDungeon/Mission.h"
#include "GenerateDungeon/Player.h"
#include "Meta/MetaSession.h"
#include "Meta/MissionBoard.h"
#include "Meta/Profile.h"
#include "Meta/SaveManager.h"

// Character.cpp / LTexture.cpp が参照するグローバル変数のスタブ
SDL_Renderer* gRenderer = nullptr;
std::random_device rd;
std::mt19937 random_engine(rd());
std::uniform_int_distribution<int> random_num(0, 32767);

namespace
{
std::filesystem::path makeTempSavePath(const std::string& _name)
{
    return std::filesystem::temp_directory_path() / _name;
}
} // namespace

void test_reward_calculation()
{
    std::cout << "Testing reward calculation..." << std::endl;

    // 迷い子の発見3体, 使用80/200ターン(残り120), 5フロア, 倍率100%
    const RewardCalculation r1 = Profile::calculateVictoryReward(3, 80, 200, 5, 100);
    const int expectedCoins1 =
        3 * REWARD_COINS_PER_RESCUE +
        5 * REWARD_COINS_PER_FLOOR +
        120 * REWARD_COINS_PER_REMAINING_TURN;
    const int expectedPoints1 =
        3 * REWARD_POINTS_PER_RESCUE +
        5 * REWARD_POINTS_PER_FLOOR +
        (120 / REWARD_POINTS_TURN_BONUS_DIV);
    const int expectedExp1 =
        3 * REWARD_EXP_PER_RESCUE +
        5 * REWARD_EXP_PER_FLOOR +
        (120 / REWARD_EXP_TURN_BONUS_DIV);

    assert(r1.coins == expectedCoins1);
    assert(r1.rankPoints == expectedPoints1);
    assert(r1.exp == expectedExp1);

    // 倍率150%
    const RewardCalculation r2 = Profile::calculateVictoryReward(3, 80, 200, 5, 150);
    assert(r2.coins == (expectedCoins1 * 150) / 100);
    assert(r2.rankPoints == (expectedPoints1 * 150) / 100);
    assert(r2.exp == (expectedExp1 * 150) / 100);

    // 残りターン0でもマイナスにならない
    const RewardCalculation r3 = Profile::calculateVictoryReward(2, 250, 200, 3, 100);
    assert(r3.coins == 2 * REWARD_COINS_PER_RESCUE + 3 * REWARD_COINS_PER_FLOOR);
    assert(r3.rankPoints == 2 * REWARD_POINTS_PER_RESCUE + 3 * REWARD_POINTS_PER_FLOOR);

    std::cout << "[PASS] Reward calculation tests passed!" << std::endl;
}

void test_profile_progression_and_defeat()
{
    std::cout << "Testing profile progression and defeat..." << std::endl;

    Profile profile;
    assert(profile.getRank() == RANK_SPARK);
    assert(profile.getCoins() == 0);
    assert(profile.getPlayerLevel() == 1);
    assert(profile.getPlayerMaxHP() == PLAYER_HP);

    MissionResult res;
    res.missionName = "木もれ日の森";
    res.rescueTarget = 2;
    res.rescuedCount = 2;
    res.turnsUsed = 50;
    res.turnLimit = 160;
    res.floorReached = 3;
    res.totalFloors = 3;

    profile.applyMissionVictory(res, 100);
    assert(res.victory);
    assert(res.coinsEarned > 0);
    assert(res.rankPointsEarned >= RANK_THRESHOLD_WICK);
    assert(res.rankedUp);
    assert(res.oldRank == RANK_SPARK);
    assert(res.newRank == RANK_WICK);
    assert(profile.getRank() == RANK_WICK);
    assert(profile.getMissionsCleared() == 1);
    assert(res.leveledUp);
    assert(profile.getPlayerLevel() >= 2);
    assert(profile.getPlayerMaxHP() == PLAYER_HP + (profile.getPlayerLevel() - 1) * LEVEL_UP_HP_BONUS);
    assert(profile.getPlayerSTR() == PLAYER_STR + (profile.getPlayerLevel() - 1) * LEVEL_UP_STR_BONUS);
    assert(profile.getPlayerVIT() == PLAYER_VIT + (profile.getPlayerLevel() - 1) * LEVEL_UP_VIT_BONUS);

    // 敗北で所持ルク半減
    profile.setCoins(101);
    MissionResult failRes;
    failRes.missionName = "試練";
    failRes.defeatReason = "時間切れ";
    profile.applyMissionDefeat(failRes);
    assert(!failRes.victory);
    assert(failRes.coinsLost == 50);
    assert(profile.getCoins() == 51);
    assert(profile.getMissionsFailed() == 1);

    std::cout << "[PASS] Profile progression and defeat tests passed!" << std::endl;
}

void test_save_load_roundtrip_and_corruption()
{
    std::cout << "Testing SaveManager round-trip and corrupt file handling..." << std::endl;

    const std::filesystem::path savePath = makeTempSavePath("rogue_test_meta_save.dat");
    std::error_code ec;
    std::filesystem::remove(savePath, ec);

    // 1. 存在しないファイル -> 初期プロフィールでfalse
    Profile missing;
    missing.setCoins(999);
    assert(!SaveManager::load(missing, savePath.string()));
    assert(missing.getCoins() == 0);
    assert(missing.getRank() == RANK_SPARK);
    assert(missing.getPlayerLevel() == 1);

    // 2. 正常セーブ＆ロードのラウンドトリップ
    Profile original;
    original.setRank(RANK_CANDLE);
    original.setRankPoints(345);
    original.setCoins(1234);
    original.setMissionsCleared(7);
    original.setMissionsFailed(2);
    original.setPlayerLevel(4);
    original.setPlayerExp(65);
    original.setStorageCount(ITEM_HEAL_SMALL, 5);
    original.setStorageCount(ITEM_HEAL_MEDIUM, 2);
    original.setStorageCount(ITEM_HEAL_LARGE, 1);

    assert(SaveManager::save(original, savePath.string()));

    Profile loaded;
    assert(SaveManager::load(loaded, savePath.string()));
    assert(loaded.getRank() == RANK_CANDLE);
    assert(loaded.getRankPoints() == 345);
    assert(loaded.getCoins() == 1234);
    assert(loaded.getMissionsCleared() == 7);
    assert(loaded.getMissionsFailed() == 2);
    assert(loaded.getPlayerLevel() == 4);
    assert(loaded.getPlayerExp() == 65);
    assert(loaded.getStorageCount(ITEM_HEAL_SMALL) == 5);
    assert(loaded.getStorageCount(ITEM_HEAL_MEDIUM) == 2);
    assert(loaded.getStorageCount(ITEM_HEAL_LARGE) == 1);

    // 3. 破損ファイル（不正な文字列） -> クラッシュせず初期化してfalse
    {
        std::ofstream bad(savePath, std::ios::trunc);
        bad << "not_a_valid_save_file_content\n";
    }
    Profile corruptLoaded;
    corruptLoaded.setCoins(500);
    assert(!SaveManager::load(corruptLoaded, savePath.string()));
    assert(corruptLoaded.getCoins() == 0);
    assert(corruptLoaded.getPlayerLevel() == 1);

    // 4. 破損ファイル（不正な数値・負の値） -> 初期化してfalse
    {
        std::ofstream badNum(savePath, std::ios::trunc);
        badNum << "version=1\ncoins=-50\nrank=0\n";
    }
    assert(!SaveManager::load(corruptLoaded, savePath.string()));
    assert(corruptLoaded.getCoins() == 0);

    // 5. 日本語を含むフォルダーでも保存・読み込みできる（한 は Windows の日本語の文字コードにない字）
    const std::filesystem::path wideDir = makeTempSavePath("") / std::filesystem::u8path("rogue_test_あそび_한");
    std::filesystem::create_directories(wideDir);
    assert(SaveManager::save(original, wideDir / "save.dat"));
    Profile wideLoaded;
    assert(SaveManager::load(wideLoaded, wideDir / "save.dat"));
    assert(wideLoaded.getCoins() == 1234);
    std::filesystem::remove(wideDir / "save.dat", ec);
    std::filesystem::remove(wideDir, ec);

    std::filesystem::remove(savePath, ec);
    std::cout << "[PASS] SaveManager tests passed!" << std::endl;
}

void test_mission_board_and_meta_session()
{
    std::cout << "Testing MissionBoard and MetaSession..." << std::endl;

    const auto offers = MissionBoard::getAvailableMissions();
    assert(offers.size() >= 3);

    const std::filesystem::path sessionPath = makeTempSavePath("rogue_test_meta_session.dat");
    std::error_code ec;
    std::filesystem::remove(sessionPath, ec);

    auto& session = MetaSession::Instance();
    session.setSavePath(sessionPath.string());
    session.getProfile().reset();

    // 初期ランク(ノーマル)では初級・中級のみ解放、上級以降はロック
    assert(session.isMissionUnlocked(0));
    assert(session.isMissionUnlocked(1));
    assert(!session.isMissionUnlocked(2));

    // セッションで勝利記録 -> 自動セーブ＆倉庫同期＆成長反映
    session.selectIndex(0);
    Mission m = session.getSelectedMission();
    m.addRescue();
    m.addRescue();
    m.getTurnCountRef() = 40;
    int inv[ITEM_TYPE_NUMBER] = {2, 1, 0};
    session.recordVictory(m, 3, inv);

    assert(session.getProfile().getStorageCount(ITEM_HEAL_SMALL) == 2);
    assert(session.getProfile().getStorageCount(ITEM_HEAL_MEDIUM) == 1);
    assert(session.getProfile().getRank() >= RANK_WICK);
    assert(session.isMissionUnlocked(2));

    // プレイヤーへのステータス・倉庫・灯技/気質カスタマイズ適用＆永続化確認
    session.getProfile().setPlayerAbility(ABILITY_FINE_HANDS);
    session.getProfile().setPlayerSkill(0, SKILL_FEATHER_FLURRY);
    session.getProfile().setPlayerSkill(1, SKILL_BONFIRE_WAVE);
    session.getProfile().setPlayerSkill(2, SKILL_EARTH_RUMBLE);
    session.getProfile().setPlayerSkill(3, SKILL_DAWN_BELL);
    assert(session.save());

    Player p(0, 0, PLAYER_HP, PLAYER_STR, PLAYER_VIT);
    session.applyProfileToPlayer(p);
    assert(p.level == session.getProfile().getPlayerLevel());
    assert(p.getMaxHP() == session.getProfile().getPlayerMaxHP());
    assert(p.getSTR() == session.getProfile().getPlayerSTR());
    assert(p.getAbility() == ABILITY_FINE_HANDS);
    assert(p.getSkillSlot(0) == SKILL_FEATHER_FLURRY);
    assert(p.getSkillSlot(1) == SKILL_BONFIRE_WAVE);
    assert(p.getSkillSlot(2) == SKILL_EARTH_RUMBLE);
    assert(p.getSkillSlot(3) == SKILL_DAWN_BELL);

    int loadedInv[ITEM_TYPE_NUMBER] = {0};
    session.loadStorageToInventory(loadedInv);
    assert(loadedInv[ITEM_HEAL_SMALL] == 2);
    assert(loadedInv[ITEM_HEAL_MEDIUM] == 1);

    // 再ロードして永続性確認
    session.getProfile().reset();
    assert(session.load());
    assert(session.getProfile().getStorageCount(ITEM_HEAL_SMALL) == 2);
    assert(session.getProfile().getRank() >= RANK_WICK);
    assert(session.getProfile().getPlayerAbility() == ABILITY_FINE_HANDS);
    assert(session.getProfile().getPlayerSkill(0) == SKILL_FEATHER_FLURRY);
    assert(session.getProfile().getPlayerSkill(3) == SKILL_DAWN_BELL);

    std::filesystem::remove(sessionPath, ec);
    std::cout << "[PASS] MissionBoard and MetaSession tests passed!" << std::endl;
}

void test_mission_structure()
{
    std::cout << "Testing mission structure..." << std::endl;

    const auto offers = MissionBoard::getAvailableMissions();
    assert(offers.size() >= 12 && offers.size() <= static_cast<size_t>(MAX_MISSION_KINDS));
    for (const auto& offer : offers)
    {
        assert(!offer.title.empty() && !offer.client.empty() && !offer.story.empty() && !offer.clearText.empty());

        Mission mission = offer.mission;
        if (mission.isEndless())
        {
            continue;
        }
        // 各階で現れた迷い子を全員見つけて降りると、最後の階でちょうど全員になる
        for (int floor = 1; floor <= mission.getFloorCount(); ++floor)
        {
            assert(!mission.isComplete());
            const int lost = mission.getLostOnesForFloor(floor);
            assert(floor < mission.getFloorCount() || lost >= 1);
            for (int i = 0; i < lost; ++i)
            {
                mission.addRescue();
            }
            if (mission.getBossForFloor(floor) != ENEMY_TYPE_NUMBER)
            {
                assert(!mission.isComplete());
                mission.markBossDefeated();
            }
        }
        assert(mission.getRescuedCount() == mission.getRescueTarget());
        assert(mission.isComplete());

        // 途中の迷い子を見のがしても、最後の階に全員が残っている
        const Mission untouched = offer.mission;
        assert(untouched.getLostOnesForFloor(untouched.getFloorCount()) == untouched.getRescueTarget());

        // 影の数は深いほど増え、上限を超えない。主のいる階では少なくする
        for (int floor = 1; floor <= untouched.getFloorCount(); ++floor)
        {
            const bool boss = untouched.getBossForFloor(floor) != ENEMY_TYPE_NUMBER;
            const int count = untouched.getEnemyCountForFloor(floor);
            assert(count >= ENEMY_COUNT_BASE && count <= (boss ? ENEMY_COUNT_WITH_BOSS : ENEMY_COUNT_MAX));
            assert(boss || floor == 1 || untouched.getBossForFloor(floor - 1) != ENEMY_TYPE_NUMBER || count >= untouched.getEnemyCountForFloor(floor - 1));
        }
    }

    // 底なしの夜: 終わりがなく、土地が移り変わり、5階ごとに主が出る
    const Mission endless = offers.back().mission;
    assert(endless.isEndless() && !endless.isComplete());
    assert(endless.getRealmForFloor(1) != endless.getRealmForFloor(4));
    assert(endless.getBossForFloor(4) == ENEMY_TYPE_NUMBER);
    assert(Enemy::IsBossType(endless.getBossForFloor(5)));
    assert(Enemy::IsBossType(endless.getBossForFloor(40)));
    assert(endless.getThreatForFloor(21) > endless.getThreatForFloor(1));
    assert(endless.getEnemyCountForFloor(21) > endless.getEnemyCountForFloor(1));
    assert(endless.getEnemyCountForFloor(98) == ENEMY_COUNT_MAX);

    std::cout << "[PASS] Mission structure tests passed!" << std::endl;
}

void test_inn_facilities()
{
    std::cout << "Testing shop, workshop and handbook..." << std::endl;

    Profile profile;
    assert(!profile.buyItem(ITEM_HEAL_SMALL));
    profile.setCoins(1000);
    assert(profile.buyItem(ITEM_HEAL_SMALL, 2));
    assert(profile.getCoins() == 1000 - Item::getPriceForType(ITEM_HEAL_SMALL) * 2);
    assert(profile.getStorageCount(ITEM_HEAL_SMALL) == 2);
    assert(!profile.buyItem(ITEM_LUK_COIN));

    // 品ぞろえはランクで増え、売り物には必ず値段がある
    size_t previous = 0;
    for (int r = 0; r < static_cast<int>(RANK_COUNT); ++r)
    {
        const auto items = Profile::getShopItems(static_cast<KEEPER_RANK>(r));
        assert(items.size() >= previous);
        previous = items.size();
        for (ITEM_TYPE type : items)
        {
            assert(Item::getPriceForType(type) > 0);
        }
    }

    // 強化は値段が上がっていき、上限で止まる
    const int baseHp = profile.getPlayerMaxHP();
    const int firstCost = profile.getUpgradeCost(UPGRADE_HP);
    profile.setCoins(firstCost);
    assert(profile.buyUpgrade(UPGRADE_HP));
    assert(profile.getCoins() == 0);
    assert(profile.getPlayerMaxHP() == baseHp + UPGRADE_HP_PER_LEVEL);
    assert(profile.getUpgradeCost(UPGRADE_HP) > firstCost);
    assert(!profile.buyUpgrade(UPGRADE_HP));
    profile.setUpgradeLevel(UPGRADE_HP, 999);
    assert(profile.getUpgradeLevel(UPGRADE_HP) == Profile::getUpgradeMaxLevel(UPGRADE_HP));
    assert(profile.getUpgradeCost(UPGRADE_HP) == 0);

    // 保存して読みなおしても、手帳・強化・最深記録が残る
    const std::string path = "test_inn_save.dat";
    profile.setUpgradeLevel(UPGRADE_OIL, 2);
    profile.setMissionClearCount(3, 4);
    profile.setEnemyDefeatCount(BOSS_YONAKA, 2);
    profile.setBestDepth(17);
    assert(SaveManager::save(profile, path));
    Profile loaded;
    assert(SaveManager::load(loaded, path));
    assert(loaded.getMaxOil() == OIL_MAX + 2 * UPGRADE_OIL_PER_LEVEL);
    assert(loaded.getMissionClearCount(3) == 4);
    assert(loaded.getEnemyDefeatCount(BOSS_YONAKA) == 2);
    assert(loaded.getBestDepth() == 17);

    // 旧版のセーブ（道具16種・仲間の名前が古い）も読め、仲間は新しい名前になる
    {
        std::ofstream old(path, std::ios::trunc);
        old << "version=2\nrank=2\nrank_points=310\ncoins=77\nitem_0=3\nitem_15=0\n"
            << "roster_count=2\n"
            << "roster_0_species=3\nroster_0_level=4\nroster_0_exp=5\nroster_0_ability=8\nroster_0_skill1=2\nroster_0_skill2=3\nroster_0_name=OLD\n"
            << "roster_1_species=0\nroster_1_level=1\nroster_1_exp=0\nroster_1_ability=11\nroster_1_skill1=9\nroster_1_skill2=10\nroster_1_name=OLD\n"
            << "party_count=1\nparty_0=1\n";
    }
    assert(SaveManager::load(loaded, path));
    assert(loaded.getCoins() == 77 && loaded.getStorageCount(ITEM_HEAL_SMALL) == 3);
    assert(loaded.getRank() == RANK_CANDLE);
    assert(loaded.getRoster().size() == 2 && loaded.getRoster()[0].level == 4);
    assert(loaded.getRoster()[0].name == Partner::GetSpeciesInfo(SPECIES_THUNDER_OWL).name);
    assert(loaded.getRoster()[1].name == Partner::GetSpeciesInfo(SPECIES_LEAF_FAWN).name);
    assert(loaded.getUpgradeLevel(UPGRADE_HP) == 0 && loaded.getBestDepth() == 0);

    std::error_code ec;
    std::filesystem::remove(path, ec);
    std::cout << "[PASS] Inn facility tests passed!" << std::endl;
}

int main()
{
    test_reward_calculation();
    test_profile_progression_and_defeat();
    test_save_load_roundtrip_and_corruption();
    test_mission_board_and_meta_session();
    test_mission_structure();
    test_inn_facilities();

    std::cout << "\n=== All Meta tests passed successfully! ===" << std::endl;
    return 0;
}
