#pragma once

#include <iostream>
#include <memory>
#include <vector>
#include <SDL.h>
#include <SDL_ttf.h>
#include <SDL_mixer.h>
#include "../../Ivec2.h"

#include "../UI/Log.h"
#include "../Functions/Color.h"
#include "../Functions/Util.h"
#include "../GenerateDungeon/Const.h"
#include "../GenerateDungeon/Enum.h"
#include "../GenerateDungeon/DungeonGenerationStrategy.h"
#include "../GenerateDungeon/Player.h"
#include "../GenerateDungeon/Partner.h"
#include "../GenerateDungeon/Enemy.h"
#include "../GenerateDungeon/EnemyFactory.h"
#include "../GenerateDungeon/Tile.h"
#include "../GenerateDungeon/LTexture.h"
#include "../GenerateDungeon/Item.h"
#include "../GenerateDungeon/RescueTarget.h"
#include "../GenerateDungeon/Mission.h"
#include "Scene.h"

#include "../Core/EventBus.h"
#include "../UI/EffectSystem.h"
#include "../Gameplay/Party/PartnerAIController.h"
#include "../Gameplay/Party/RecruitmentSystem.h"
#include "../Gameplay/Skills/SkillHud.h"
#include "../Gameplay/Systems/TurnSystem.h"
#include "../Gameplay/Dungeon/TrapSystem.h"
#include "../Gameplay/Dungeon/LampOilSystem.h"
#include "../Gameplay/Dungeon/ShadowNest.h"
#include "../Gameplay/Dungeon/HiddenItemSystem.h"
#include "../Gameplay/Items/ItemInventory.h"
#include "../Gameplay/Items/ItemSystem.h"
#include "../UI/ItemMenu.h"
#include "../UI/SkillGuide.h"
#include "../UI/PartyHud.h"
#include "../UI/DungeonHud.h"
#include "../UI/TileMap.h"
#include "../Render3D/DungeonView3D.h"

class ResourceManager;

enum GOAL_TYPE
{
    RANDOM_POS,
    PLAYER_POS
};

class Dungeon : public Scene
{
public:
    Dungeon();
    ~Dungeon() override;

    void OnEnter() override;
    void OnExit() override;

    void Input(SDL_Event event) override;
    void Update() override;
    void Output() override;
    bool Frame3D(float _time, float _dt) override;
    void OnWheel(float _steps) override { mView.zoom(_steps); }
    bool HandlesEscape() const override { return mItemMenu.isOpen() || mSkillGuide.isOpen(); }

    void InitDungeon();
    void quit();
    void SetResourceManager(ResourceManager* _resources);

    /// @brief プレイヤーの油の残量を回復する（灯り油等の道具用）
    void restoreOil(int _amount);

    bool in_dungeon = true;

private:
    bool LoadData();
    bool setTiles();

    int isOtherPos(Ivec2 _data_pos);
    bool canGetOn(Ivec2 _data_pos);
    Ivec2 getRandomDataPos();
    /// @brief 影がわく場所を選ぶ（灯守のいる部屋と、すぐ近くは避ける）
    Ivec2 getEnemySpawnPos();
    Enemy* whichEnemy(Ivec2 _data_pos);

    // P0 rescue team methods
    void spawnRescueTargets();
    void spawnItems();
    /// @brief この階の地図を明かす（星図）
    void revealFloorMap();
    void spawnFloorEnemies();
    /// @brief 影が減っていれば、間をおいて1体だけわかせる
    void reinforceEnemies();
    ENEMY_TYPE getFloorEnemyType(int _floor);
    bool isAdjacentToRescueTarget();
    void rescueTarget();
    void pickUpItem();
    bool useItem(ITEM_TYPE _type);
    bool checkTurnLimit();
    bool checkVictory();
    bool checkDefeat();
    void onActionComplete();
    void useItemFromMenu(ITEM_TYPE _type);
    void dropItemFromMenu(ITEM_TYPE _type);
    std::vector<Room> collectFloorRooms() const;
    /// @brief 階の地形の設計図。2Dのタイルと3Dの世界は、どちらもここから作る
    DungeonPlan floorPlan() const;
    /// @brief いまの階の地形。2D表示と3D表示で同じものを使う
    const std::shared_ptr<VoxelWorld>& floorWorld(const DungeonPlan& _plan);

    // ダンジョンギミック処理
    void initFloorGimmicks(const Ivec2& _playerStartPos);
    void onPlayerActionResolved();
    void onTurnCompleted();
    void revealAdjacentGimmicks(int _chancePercent);
    void spawnEnemyAt(Ivec2 _pos);

    /// @brief ターン進行を1ステップ進める
    void stepTurn();

    // 3D表示
    DungeonView3D::Source viewSource();
    void loadView();
    /// @brief 押しっぱなしの移動と、演出中に受けた入力を処理する
    void continueInput();
    /// @brief ターンを使わずに、その場で向きだけを変える
    void turnInPlace(DIRECTION _dir);
    /// @brief 床に示すマス（灯技の確認中は届くところ、Shift を押しているあいだは正面）を返す
    std::vector<DungeonView3D::Mark> aimedMarks() const;
    Vec3 aimedColor() const;
    int countAimedFoes() const;
    /// @brief 土地の曲を流し、主に近づいたら戦いの曲へ切り替える
    void updateMusic();
    /// @brief 決着の場面を見せ終えるまで true を返す
    bool holdOutcome();

    // パーティー配置
    void placePartnersNearLeader(const Ivec2& _leaderPos);

    bool go_next_floor = true;
    CELL_TYPE floor[FLOOR_H][FLOOR_W];

    std::unique_ptr<IDungeonGenerationStrategy> dungeonGenerator;

    Player player = Player(0, 0, PLAYER_HP, PLAYER_STR, PLAYER_VIT);
    std::vector<Partner> mPartners;
    std::vector<Enemy> enemies;

    std::vector<Tile> tileSet;
    SDL_Rect camera{0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};

    std::vector<SDL_Rect> mPlayerSpriteClips;
    std::vector<std::vector<SDL_Rect>> enemy_sprite_clips;

    CHAR_CATEGORY nowTurn = PLAYER;

    Log log;
    EventBus mEventBus;
    TurnSystem mTurnSystem;
    EffectSystem mEffectSystem;
    SkillHud mSkillHud;
    PartyHud mPartyHud;

    // P0 rescue team members
    std::vector<RescueTarget> mRescueTargets;
    std::vector<PARTNER_SPECIES> mPendingRecruits;
    std::vector<Item> mItems;
    ItemInventory mItemInventory;
    ItemMenu mItemMenu;
    SkillGuide mSkillGuide;
    int mCollectedCoins = 0;
    bool mTurnWarningShown = false;

    // P1 Mission
    Mission mMission;

    // ダンジョンギミックシステム
    TrapSystem mTrapSystem;
    LampOilSystem mLampOilSystem;
    ShadowNest mShadowNest;
    HiddenItemSystem mHiddenItemSystem;
    Ivec2 mLastPlayerPos{0, 0};
    int mNextEnemyId = 0;
    int mReinforceTimer = 0;        // 影が減ってから過ぎたターン数

    int floor_num = 0;
    bool mBossFight = false;        // 主との戦いが始まっているか
    bool mFaceOnly = false;         // Shift を押しているあいだは、向きだけを変える

    uint32_t mFloorSeed = 1;        // 階の地形の種。2Dと3Dで同じ景色にする
    std::shared_ptr<VoxelWorld> mFloorWorld;
    TileMap mTileMap;               // 2D表示の床と壁

    // 3D表示
    DungeonView3D mView;
    DungeonHud mHud;
    bool mMapOpen = false;
    float mDescend = 0.0f;          // 階段を降りる演出の進み具合
    float mOutcomeTimer = -1.0f;    // 決着の場面を見せる残り時間（負なら決着前）
    SDL_Keycode mHeldKey = SDLK_UNKNOWN;
    Uint32 mHeldSince = 0;
    SDL_Keycode mMenuKey = SDLK_UNKNOWN; // 道具や灯技の画面で押したまま、まだ離していないキー
    Ivec2 mWalkFrom{-1, -1};     // 押しっぱなしで最後に踏み出した位置
    SDL_Event mBufferedInput{};
    bool mHasBufferedInput = false;
};
