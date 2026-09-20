#include "Scene/4_Dungeon.h"
#include "Gameplay/Commands/PlayerCommands.h"
#include "Gameplay/Systems/CombatSystem.h"

extern SDL_Renderer *gRenderer;
extern SCENE gNowScene;

extern std::mt19937 random_engine;
extern std::uniform_int_distribution<int> random_num;

// マップ画像のテクスチャ
LTexture gTileTexture = LTexture();
SDL_Rect gTileClips[TOTAL_TILE_SPRITES];

int turn = 0;

Dungeon::Dungeon()
    : in_dungeon(true), go_next_floor(true), nowTurn(PLAYER), floor_num(0)
{
    tileSet.resize(TOTAL_TILES, Tile(0, 0, NONE));
    mPlayerSpriteClips.resize(ANIMATION_FRAMES * static_cast<int>(NO_DIRECTION), {0, 0, 0, 0});
    enemy_sprite_clips.resize(static_cast<int>(ENEMY_TYPE_NUMBER),
        std::vector<SDL_Rect>(ANIMATION_FRAMES * static_cast<int>(NO_DIRECTION), {0, 0, 0, 0}));

    if (!LoadData())
    {
        SDL_Log("Failed to load media!\n");
    }
    camera = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};

    // Observer: ログシステムがイベントバスを購読
    log.SubscribeTo(mEventBus);
}

Dungeon::~Dungeon()
{
    tileSet.clear();
    tileSet.shrink_to_fit();

    player.sprile_clips.clear();
    player.sprile_clips.shrink_to_fit();
    enemy_sprite_clips.clear();
    enemy_sprite_clips.shrink_to_fit();

    enemies.clear();
    enemies.shrink_to_fit();
}

void Dungeon::OnEnter()
{
    in_dungeon = true;
}

void Dungeon::OnExit()
{
}

void Dungeon::Input(SDL_Event event)
{
    if (!in_dungeon || go_next_floor)
    {
        return;
    }

    if (!player.onTileCenter())
    {
        player.isMoved = true;
        return;
    }

    if (event.type != SDL_KEYDOWN || mTurnSystem.GetPhase() != TurnPhase::PLAYER_INPUT)
    {
        return;
    }

    std::unique_ptr<ICommand> command;

    switch (event.key.keysym.sym)
    {
    case SDLK_w:
    case SDLK_UP:
        command = std::make_unique<MoveOrAttackCommand>(UP);
        break;
    case SDLK_a:
    case SDLK_LEFT:
        command = std::make_unique<MoveOrAttackCommand>(LEFT);
        break;
    case SDLK_s:
    case SDLK_DOWN:
        command = std::make_unique<MoveOrAttackCommand>(DOWN);
        break;
    case SDLK_d:
    case SDLK_RIGHT:
        command = std::make_unique<MoveOrAttackCommand>(RIGHT);
        break;
    case SDLK_SPACE:
        command = std::make_unique<WaitCommand>();
        break;
    case SDLK_q:
        player.isMoved = false;
        in_dungeon = false;
        go_next_floor = true;
        return;
    default:
        // 未定義キーでもターン消費（足踏み）
        command = std::make_unique<WaitCommand>();
        break;
    }

    if (command)
    {
        DungeonContext ctx{
            player,
            enemies,
            tileSet,
            floor,
            &mEventBus,
            turn
        };
        command->Execute(ctx);
        mTurnSystem.OnPlayerActionStarted();
    }
}

void Dungeon::Update()
{
    if (!in_dungeon)
    {
        quit();
        gNowScene = SCENE::HOME;
        return;
    }

    if (go_next_floor)
    {
        InitDungeon();
        return;
    }

    player.setCamera(camera);

    auto getRandomGoal = [this]() -> Ivec2 {
        Ivec2 goal(0, 0);
        while (!canGetOn(goal))
        {
            if (!dungeonGenerator)
                throw std::runtime_error("Dungeon generator strategy is not selected");
            goal = dungeonGenerator->randomFloorDataPos();
        }
        return goal;
    };

    auto respawnEnemy = [this](int id) -> Enemy {
        return EnemyFactory::createRandom(id, enemy_sprite_clips, getRandomDataPos());
    };

    mTurnSystem.Update(
        player,
        enemies,
        tileSet,
        floor,
        getRandomGoal,
        respawnEnemy,
        &mEventBus
    );

    if (mTurnSystem.GetPhase() == TurnPhase::FLOOR_CLEARED)
    {
        go_next_floor = true;
        mTurnSystem.StartPlayerTurn();
    }
    else if (mTurnSystem.GetPhase() == TurnPhase::GAME_OVER || player.getState() == DEAD)
    {
        quit();
        gNowScene = SCENE::GAME_OVER;
    }
}

void Dungeon::Output()
{
    if (!in_dungeon || go_next_floor)
        return;

    for (const auto& tile : tileSet)
        tile.render(camera);

    player.render(camera);

    for (auto &e : enemies)
        e.render(camera);

    log.render(gRenderer);
}

bool Dungeon::LoadData()
{
    bool success = true;

    if (!player.mCharTexture.loadFromFile(resource_path("character.png")))
    {
        SDL_Log("Failed to load walking animation texture!\n");
        success = false;
    }
    else
    {
        for (int sprite_dir = 0; sprite_dir < static_cast<int>(NO_DIRECTION); sprite_dir++)
        {
            for (int sprite_num = 0; sprite_num < ANIMATION_FRAMES; sprite_num++)
            {
                mPlayerSpriteClips.at((sprite_dir * ANIMATION_FRAMES) + sprite_num).x = SPRITE_CHAR_WIDTH * (sprite_dir * ANIMATION_FRAMES + sprite_num);
                mPlayerSpriteClips.at((sprite_dir * ANIMATION_FRAMES) + sprite_num).y = SPRITE_CHAR_HEIGHT * 0;
                mPlayerSpriteClips.at((sprite_dir * ANIMATION_FRAMES) + sprite_num).w = SPRITE_CHAR_WIDTH;
                mPlayerSpriteClips.at((sprite_dir * ANIMATION_FRAMES) + sprite_num).h = SPRITE_CHAR_HEIGHT;
            }
        }

        for (int enemy_num = 0; enemy_num < static_cast<int>(ENEMY_TYPE_NUMBER); enemy_num++)
        {
            for (int sprite_dir = 0; sprite_dir < static_cast<int>(NO_DIRECTION); sprite_dir++)
            {
                for (int sprite_num = 0; sprite_num < ANIMATION_FRAMES; sprite_num++)
                {
                    enemy_sprite_clips.at(enemy_num).at((sprite_dir * ANIMATION_FRAMES) + sprite_num).x = SPRITE_CHAR_WIDTH * (sprite_dir * ANIMATION_FRAMES + sprite_num);
                    enemy_sprite_clips.at(enemy_num).at((sprite_dir * ANIMATION_FRAMES) + sprite_num).y = SPRITE_CHAR_HEIGHT * (enemy_num + 1);
                    enemy_sprite_clips.at(enemy_num).at((sprite_dir * ANIMATION_FRAMES) + sprite_num).w = SPRITE_CHAR_WIDTH;
                    enemy_sprite_clips.at(enemy_num).at((sprite_dir * ANIMATION_FRAMES) + sprite_num).h = SPRITE_CHAR_HEIGHT;
                }
            }
        }
    }

    player.sprile_clips = mPlayerSpriteClips;

    if (!gTileTexture.loadFromFile(resource_path("dungeon_tiles.png")))
    {
        SDL_Log("Failed to load tile set texture!\n");
        success = false;
    }

    return success;
}

void Dungeon::InitDungeon()
{
    floor_num++;
    in_dungeon = true;
    go_next_floor = false;
    mTurnSystem.Reset();

    if (floor_num > LAST_FLOOR)
    {
        quit();
        gNowScene = SCENE::CONGRATULATIONS;
        return;
    }

    log.reset();

    if (floor_num == LAST_FLOOR)
    {
        log.addText("ついに最下層に到達した！");
    }

    // GoF Strategy: 生成方式ファクトリ
    dungeonGenerator = DungeonGenerationStrategyFactory::create(gNowScene);
    dungeonGenerator->generate();
    dungeonGenerator->copyTo(floor);

    if (!setTiles())
        SDL_Log("InitDungeon: Failed to load tile set!");

    Ivec2 data_pos = getRandomDataPos();
    player.setDataPos(data_pos);
    player.isMoved = false;

    enemies.clear();
    int id = 0;
    enemies = std::vector<Enemy>(NUM_ENEMY, Enemy(DEKA, id));
    for (auto &e : enemies)
    {
        e = EnemyFactory::createRandom(id, enemy_sprite_clips, getRandomDataPos());
        id++;
    }
}

void Dungeon::quit()
{
    in_dungeon = true;
    go_next_floor = true;
    floor_num = 0;
    player.reset();
    enemies.clear();
    mTurnSystem.Reset();
}

int Dungeon::isOtherPos(Ivec2 _data_pos)
{
    int sameNum = -1;
    if (player.getDataPos() == _data_pos)
        sameNum++;
    for (auto& e : enemies)
    {
        if (e.getDataPos() == _data_pos)
            sameNum++;
    }
    return sameNum;
}

bool Dungeon::canGetOn(Ivec2 _data_pos)
{
    if ((floor[_data_pos.y][_data_pos.x] != FLOOR)
     && (floor[_data_pos.y][_data_pos.x] != AISLE)
     && (floor[_data_pos.y][_data_pos.x] != STEP))
        return false;
    if (isOtherPos(_data_pos) > 0)
        return false;
    return true;
}

Ivec2 Dungeon::getRandomDataPos()
{
    if (!dungeonGenerator)
        throw std::runtime_error("Dungeon generator strategy is not selected");

    const int roomCount = dungeonGenerator->roomCount();
    if (roomCount <= 0)
        throw std::runtime_error("Dungeon generator has no rooms");

    int roomNum = rand() % roomCount;
    Room room = dungeonGenerator->roomAt(roomNum);
    Ivec2 data_pos;
    data_pos.x = room.x + rand() % room.w;
    data_pos.y = room.y + rand() % room.h;
    while (!canGetOn(data_pos))
    {
        data_pos.x = room.x + rand() % room.w;
        data_pos.y = room.y + rand() % room.h;
    }
    return data_pos;
}

Enemy &Dungeon::whichEnemy(Ivec2 _data_pos)
{
    for (auto &e : enemies)
        if ((e.getDataPos().x == _data_pos.x) && (e.getDataPos().y == _data_pos.y))
            return e;

    throw std::runtime_error("Enemy not found");
}

bool Dungeon::setTiles()
{
    bool tilesLoaded = true;
    int x = 0, y = 0;

    for (int i = 0; i < TOTAL_TILES; ++i)
    {
        const int row = i / FLOOR_W;
        const int col = i % FLOOR_W;
        int tileType = static_cast<int>(floor[row][col]);

        if ((tileType >= 0) && (tileType < TOTAL_TILE_SPRITES))
        {
            tileSet.at(i) = Tile(x, y, static_cast<CELL_TYPE>(tileType));
        }
        else
        {
            SDL_Log("Error loading map: Invalid tile type at %d!\n", i);
            tilesLoaded = false;
            break;
        }

        x += TILE_W;
        if (x >= LEVEL_WIDTH)
        {
            x = 0;
            y += TILE_H;
        }
    }

    const int mapTilesetW = 5;
    const int mapTilesetH = 4;
    if (tilesLoaded)
    {
        for (y = 0; y < mapTilesetH; y++)
        {
            for (x = 0; x < mapTilesetW; x++)
            {
                gTileClips[y * mapTilesetW + x].x = x * TILE_W;
                gTileClips[y * mapTilesetW + x].y = y * TILE_H;
                gTileClips[y * mapTilesetW + x].w = TILE_W;
                gTileClips[y * mapTilesetW + x].h = TILE_H;
            }
        }
    }

    return tilesLoaded;
}
