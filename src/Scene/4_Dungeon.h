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
#include "../GenerateDungeon/Enemy.h"
#include "../GenerateDungeon/EnemyFactory.h"
#include "../GenerateDungeon/Tile.h"
#include "../GenerateDungeon/LTexture.h"
#include "../GenerateDungeon/Item.h"
#include "../GenerateDungeon/RescueTarget.h"
#include "../GenerateDungeon/Mission.h"
#include "Scene.h"

#include "../Core/EventBus.h"
#include "../Core/AudioSystem.h"
#include "../UI/EffectSystem.h"
#include "../Gameplay/Skills/SkillHud.h"
#include "../Gameplay/Systems/TurnSystem.h"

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

    void InitDungeon();
    void quit();
    void SetResourceManager(ResourceManager* _resources);

    bool in_dungeon = true;

private:
    bool LoadData();
    bool setTiles();

    int isOtherPos(Ivec2 _data_pos);
    bool canGetOn(Ivec2 _data_pos);
    Ivec2 getRandomDataPos();
    Enemy* whichEnemy(Ivec2 _data_pos);

    // P0 rescue team methods
    void spawnRescueTargets();
    void spawnItems();
    void spawnFloorEnemies();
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

    bool go_next_floor = true;
    CELL_TYPE floor[FLOOR_H][FLOOR_W];

    std::unique_ptr<IDungeonGenerationStrategy> dungeonGenerator;

    Player player = Player(0, 0, PLAYER_HP, PLAYER_STR, PLAYER_VIT);
    std::vector<Enemy> enemies = std::vector<Enemy>(NUM_ENEMY, Enemy(DEKA, 0));

    std::vector<Tile> tileSet;
    SDL_Rect camera{0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};

    std::vector<SDL_Rect> mPlayerSpriteClips;
    std::vector<std::vector<SDL_Rect>> enemy_sprite_clips;

    CHAR_CATEGORY nowTurn = PLAYER;

    Log log;
    EventBus mEventBus;
    TurnSystem mTurnSystem;
    EffectSystem mEffectSystem;
    AudioSystem mAudioSystem;
    SkillHud mSkillHud;

    // P0 rescue team members
    std::vector<RescueTarget> mRescueTargets;
    std::vector<Item> mItems;
    int mItemInventory[ITEM_TYPE_NUMBER] = {0};
    bool mItemMenuOpen = false;
    bool mTurnWarningShown = false;

    // P1 Mission
    Mission mMission;

    int floor_num = 0;
};
