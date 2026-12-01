#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <string>

#include "SDL2/SDL.h"
#include "GenerateDungeon/Const.h"
#include "GenerateDungeon/Enum.h"
#include "GenerateDungeon/Mission.h"
#include "GenerateDungeon/Player.h"
#include "Meta/MetaSession.h"
#include "Meta/MissionBoard.h"
#include "Meta/Profile.h"
#include "Meta/SaveManager.h"

// Character.cpp / Tile.cpp が参照するグローバル変数のスタブ
SDL_Renderer* gRenderer = nullptr;
LTexture gTileTexture;
SDL_Rect gTileClips[TOTAL_TILE_SPRITES];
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

    // 救助3体, 使用80/200ターン(残り120), 5フロア, 倍率100%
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
    assert(profile.getRank() == RANK_NORMAL);
    assert(profile.getCoins() == 0);
    assert(profile.getPlayerLevel() == 1);
    assert(profile.getPlayerMaxHP() == PLAYER_HP);

    MissionResult res;
    res.missionName = "こもれびの森";
    res.rescueTarget = 2;
    res.rescuedCount = 2;
    res.turnsUsed = 50;
    res.turnLimit = 160;
    res.floorReached = 3;
    res.totalFloors = 3;

    profile.applyMissionVictory(res, 100);
    assert(res.victory);
    assert(res.coinsEarned > 0);
    assert(res.rankPointsEarned >= RANK_THRESHOLD_BRONZE);
    assert(res.rankedUp);
    assert(res.oldRank == RANK_NORMAL);
    assert(res.newRank == RANK_BRONZE);
    assert(profile.getRank() == RANK_BRONZE);
    assert(profile.getMissionsCleared() == 1);
    assert(res.leveledUp);
    assert(profile.getPlayerLevel() >= 2);
    assert(profile.getPlayerMaxHP() == PLAYER_HP + (profile.getPlayerLevel() - 1) * LEVEL_UP_HP_BONUS);
    assert(profile.getPlayerSTR() == PLAYER_STR + (profile.getPlayerLevel() - 1) * LEVEL_UP_STR_BONUS);
    assert(profile.getPlayerVIT() == PLAYER_VIT + (profile.getPlayerLevel() - 1) * LEVEL_UP_VIT_BONUS);

    // 敗北で所持ポケ半減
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
    assert(missing.getRank() == RANK_NORMAL);
    assert(missing.getPlayerLevel() == 1);

    // 2. 正常セーブ＆ロードのラウンドトリップ
    Profile original;
    original.setRank(RANK_SILVER);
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
    assert(loaded.getRank() == RANK_SILVER);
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
    assert(session.getProfile().getRank() >= RANK_BRONZE);
    assert(session.isMissionUnlocked(2));

    // プレイヤーへのステータス・倉庫・わざ/特性カスタマイズ適用＆永続化確認
    session.getProfile().setPlayerAbility(ABILITY_TECHNICIAN);
    session.getProfile().setPlayerSkill(0, SKILL_FURY_SWIPES);
    session.getProfile().setPlayerSkill(1, SKILL_FLAMETHROWER);
    session.getProfile().setPlayerSkill(2, SKILL_EARTHQUAKE);
    session.getProfile().setPlayerSkill(3, SKILL_HEAL_BELL);
    assert(session.save());

    Player p(0, 0, PLAYER_HP, PLAYER_STR, PLAYER_VIT);
    session.applyProfileToPlayer(p);
    assert(p.level == session.getProfile().getPlayerLevel());
    assert(p.getMaxHP() == session.getProfile().getPlayerMaxHP());
    assert(p.getSTR() == session.getProfile().getPlayerSTR());
    assert(p.getAbility() == ABILITY_TECHNICIAN);
    assert(p.getSkillSlot(0) == SKILL_FURY_SWIPES);
    assert(p.getSkillSlot(1) == SKILL_FLAMETHROWER);
    assert(p.getSkillSlot(2) == SKILL_EARTHQUAKE);
    assert(p.getSkillSlot(3) == SKILL_HEAL_BELL);

    int loadedInv[ITEM_TYPE_NUMBER] = {0};
    session.loadStorageToInventory(loadedInv);
    assert(loadedInv[ITEM_HEAL_SMALL] == 2);
    assert(loadedInv[ITEM_HEAL_MEDIUM] == 1);

    // 再ロードして永続性確認
    session.getProfile().reset();
    assert(session.load());
    assert(session.getProfile().getStorageCount(ITEM_HEAL_SMALL) == 2);
    assert(session.getProfile().getRank() >= RANK_BRONZE);
    assert(session.getProfile().getPlayerAbility() == ABILITY_TECHNICIAN);
    assert(session.getProfile().getPlayerSkill(0) == SKILL_FURY_SWIPES);
    assert(session.getProfile().getPlayerSkill(3) == SKILL_HEAL_BELL);

    std::filesystem::remove(sessionPath, ec);
    std::cout << "[PASS] MissionBoard and MetaSession tests passed!" << std::endl;
}

int main()
{
    test_reward_calculation();
    test_profile_progression_and_defeat();
    test_save_load_roundtrip_and_corruption();
    test_mission_board_and_meta_session();

    std::cout << "\n=== All Meta tests passed successfully! ===" << std::endl;
    return 0;
}
