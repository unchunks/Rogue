#include "Scene/4_Dungeon.h"
#include "Gameplay/Commands/PlayerCommands.h"
#include "Gameplay/Systems/CombatSystem.h"

extern SDL_Renderer *gRenderer;
extern TTF_Font *gFontN;
extern SCENE gNowScene;
extern std::string gDefeatReason;
extern std::string gLastResult;

extern std::mt19937 random_engine;
extern std::uniform_int_distribution<int> random_num;

// マップ画像のテクスチャ
LTexture gTileTexture = LTexture();
SDL_Rect gTileClips[TOTAL_TILE_SPRITES];

namespace
{
void renderHudText(SDL_Renderer *renderer, TTF_Font *font, const std::string &text, int x, int y, SDL_Color color)
{
    SDL_Surface *surface = TTF_RenderUTF8_Blended(font, text.c_str(), color);
    if (surface == nullptr)
        return;

    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_Rect dest = {x, y, surface->w, surface->h};
    SDL_RenderCopy(renderer, texture, nullptr, &dest);
    SDL_DestroyTexture(texture);
    SDL_FreeSurface(surface);
}

/// @brief 指定したデータ系座標のタイル中心にテキストを描画する
void renderTileText(SDL_Renderer *renderer, TTF_Font *font, const std::string &text, Ivec2 dataPos, SDL_Rect camera, SDL_Color color)
{
    SDL_Surface *surface = TTF_RenderUTF8_Blended(font, text.c_str(), color);
    if (surface == nullptr)
        return;

    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
    int x = dataPos.x * TILE_W - camera.x + (TILE_W - surface->w) / 2;
    int y = dataPos.y * TILE_H - camera.y + (TILE_H - surface->h) / 2;
    SDL_Rect dest = {x, y, surface->w, surface->h};
    SDL_RenderCopy(renderer, texture, nullptr, &dest);
    SDL_DestroyTexture(texture);
    SDL_FreeSurface(surface);
}
} // namespace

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

<<<<<<< HEAD
    // アイテム選択メニュー（P0-4）
    if (mItemMenuOpen)
    {
        if (event.type == SDL_KEYDOWN)
        {
            switch (event.key.keysym.sym)
            {
            case SDLK_1: useItemFromMenu(ITEM_HEAL_SMALL);  break;
            case SDLK_2: useItemFromMenu(ITEM_HEAL_MEDIUM); break;
            case SDLK_3: useItemFromMenu(ITEM_HEAL_LARGE);  break;
            case SDLK_i:
            case SDLK_ESCAPE:
                mItemMenuOpen = false;
                break;
            default:
                break;
            }
        }
        return;
    }

    // プレイヤーのアップデート
=======
>>>>>>> unchunks/Rogueをポケダンに
    if (!player.onTileCenter())
    {
        player.isMoved = true;
        return;
    }

    if (event.type != SDL_KEYDOWN || mTurnSystem.GetPhase() != TurnPhase::PLAYER_INPUT)
    {
<<<<<<< HEAD
        switch (event.key.keysym.sym)
        {
        case SDLK_w:
        case SDLK_UP:
            player.isMoved = true;
            player.setDir(UP);
            break;
        case SDLK_a:
        case SDLK_LEFT:
            player.isMoved = true;
            player.setDir(LEFT);
            break;
        case SDLK_s:
        case SDLK_DOWN:
            player.isMoved = true;
            player.setDir(DOWN);
            break;
        case SDLK_d:
        case SDLK_RIGHT:
            player.isMoved = true;
            player.setDir(RIGHT);
            break;
        case SDLK_SPACE:
            // 待機も1ターン消費（P0-2）
            mTurnCount++;
            nowTurn = ENEMY;
            player.isMoved = false;
            for(auto &e : enemies)
            {
                e.isMoved = true;
            }
            // SDL_Log("敵のターン===============================================================================");
		break;
        case SDLK_i:
            // アイテムメニューを開く（P0-4）
            mItemMenuOpen = true;
            break;
        // NOTE: 撤退キー(Q)は仕様にない（P0 決定事項）。ミッションの出入口は P1 で実装。
        default:
            break;
        }
=======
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
>>>>>>> unchunks/Rogueをポケダンに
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
<<<<<<< HEAD
        // if (player.onTileCenter())
        // {
        //     SDL_Log("プレイヤーのターン=========================================================================");
        // }
        if( (player.onTileCenter()) && ( isOtherPos( player.getFrontDataPos() ) >= 0 ) )
        {
            Enemy* target = whichEnemy(player.getFrontDataPos());
            if (target != nullptr)
            {
                log.addText(player.attack(*target));
            }
            onActionComplete();
        }
        else
        {
            std::vector<Character> otherCharacters;
            for (auto &enemy : enemies)
            {
                otherCharacters.push_back(static_cast<Character>(enemy));
            }
            player.move(tileSet, otherCharacters);
            if (player.onTileCenter())
            {
                onActionComplete();
            }
        }

        // if (player.onTileCenter())
        // {
        //     SDL_Log("(%d, %d)", player.getDataPos().x, player.getDataPos().y);
        // }

        // 階段を登ったときの処理
        go_next_floor = ((player.onTileCenter()) && (floor[(player.getDataPos().y)][(player.getDataPos().x)] == STEP));
        if (go_next_floor)
            return;

        // 敵のターンに移行
        if (player.onTileCenter())
        {
            nowTurn = ENEMY;
            player.isMoved = false;
            for(auto &e : enemies)
            {
                e.isMoved = true;
            }
            // SDL_Log("敵のターン===============================================================================");
        }

    }// 敵のアップデート
    else if (nowTurn == ENEMY)
    {
        all_e_on_ceneter = true;
        for (auto &e : enemies)
        {
            // SDL_Log("%sのターン-------------------------------------------------------------------------", e.getName().c_str());

            if(!e.isMoved)
                continue;

            switch (e.getState())
            {
                case SEARCH:

                    // SDL_Log("SEARCH");

                    // 発見確認
                    if(e.changeState(player))
                    {
                        updateEnemyRoute(e, PLAYER_POS);
                        goto GOTO_FOUND;
                    }

                    // ルートの情報が古くなったり、なくなったりした場合に更新
                    while (e.mustUpdateRoute())
                    {
                        // SDL_Log("SEARCH: %d %s ルート更新", e.ID, e.getName().c_str());
                        updateEnemyRoute(e, RANDOM_POS);
                    }
GOTO_SEARCH:
                    // SDL_Log("歩く");
                    e.walk(tileSet, player, enemies);
                    break;

                case FOUND:

                    // SDL_Log("FOUND");

                    // 移動前の発見確認
                    if(e.changeState(player))
                    {
                        updateEnemyRoute(e, RANDOM_POS);
                        goto GOTO_SEARCH;
                    }
GOTO_FOUND:
                    // 隣り合っている場合は攻撃
                    if (e.adjacent(player) != NO_DIRECTION)
                    {
                        std::string attackLog = e.attack(player);
                        log.addText(attackLog);
                        break;
                    }

                    if(e.onTileCenter())
                    {
                        updateEnemyRoute(e, PLAYER_POS);
                    }

                    e.walk(tileSet, player, enemies);
                    break;

                case ESCAPE:
                    break;

                case DEAD:
                    // SDL_Log("DEAD");
                    break;

                default:
                    break;
            }

            // プレイヤーのターンに移行
            if (e.onTileCenter())
            {
                // SDL_Log("中央に到着したので、isMovedをfalseに");
                e.isMoved = false;
            }
            else
            {
                all_e_on_ceneter = false;
            }

        }
        if(all_e_on_ceneter)
        {
            nowTurn = PLAYER;
            for(auto &e : enemies)
            {
                if(e.getState() != DEAD)
                {
                    continue;
                }
                // SDL_Log("死亡した敵を別の敵としてリスポーン");
                log.addText( player.getName() + "は" + std::to_string(e.EXP) + "EXPを得た");
                if(player.levelUp(e.EXP))
                {
                    log.addText(player.getName() + "はレベルアップした！");
                    log.addText(
                        "Lv." + std::to_string(player.level) +
                        "　HP:" + std::to_string(player.getMaxHP()) +
                        "　STR:" + std::to_string(player.getSTR()) +
                        "　VIT:" + std::to_string(player.getVIT())
                    );
                }
                ENEMY_TYPE new_e_type = static_cast<ENEMY_TYPE>(random_num(random_engine) % static_cast<int>(ENEMY_TYPE_NUMBER));
                e = Enemy(new_e_type, e.ID);
                e.sprile_clips = enemy_sprite_clips.at(static_cast<int>(new_e_type));
                Ivec2 data_pos;
                switch (gNowScene)
                {
                    case DUNGEON_AREA_DIVIDE:
                        data_pos = getRandomDataPos(area_divide.getRoomNum());
                        break;
                    case DUNGEON_RRA:
                        data_pos = getRandomDataPos(rra.getRoomNum());
                        break;
                    default:
                        break;
                }
                e.setDataPos(data_pos);
            }
            // std::cout << "\n\n";
            // SDL_Log("Input: 現在%dターン目", turn);
            // SDL_Log("プレイヤー HP: %d", player.getNowHP());
            // for(auto e: enemies)
            // {
            //     SDL_Log("%s HP: %d", e.getName().c_str(), e.getNowHP());
            // }
        }
    }

    // 勝利判定: 全救助目標を救助した（P0-2/P0-3）
    if (checkVictory())
=======
        go_next_floor = true;
        mTurnSystem.StartPlayerTurn();
    }
    else if (mTurnSystem.GetPhase() == TurnPhase::GAME_OVER || player.getState() == DEAD)
>>>>>>> unchunks/Rogueをポケダンに
    {
        log.addText("全対象を救助！任務達成！");
        gLastResult = "救助 " + std::to_string(mRescuedCount) + " / " + std::to_string(mTurnCount) + " ターン";
        quit();
        gNowScene = SCENE::CONGRATULATIONS;
        return;
    }

    // 敗北判定: 全滅またはターン制限超過（P0-2）
    if (checkDefeat())
    {
        gDefeatReason = (player.getState() == DEAD) ? "全員が戦闘不能になった" : "ターン制限に達した";
        log.addText("任務失敗: " + gDefeatReason);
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

    // アイテムの描画（P0-4）
    for (auto &item : mItems)
    {
        SDL_Color itemColor = {255, 255, 0, 255};
        renderTileText(gRenderer, gFontN, item.getIcon(), item.getPos(), camera, itemColor);
    }

    // 救助対象の描画（P0-3）
    for (auto &target : mRescueTargets)
    {
        if (target.isRescued())
            continue;
        SDL_Color markColor = {255, 215, 0, 255};
        SDL_Color nameColor = {255, 255, 255, 255};
        renderTileText(gRenderer, gFontN, "!", target.getPos(), camera, markColor);
        renderTileText(gRenderer, gFontN, target.getName(), target.getPos().down(), camera, nameColor);
    }

    const SDL_Color hudColor = {255, 255, 255, 255};
    const SDL_Color subColor = {200, 200, 200, 255};
    const std::string turnText = (nowTurn == PLAYER) ? "プレイヤーターン" : "敵ターン";
    const std::string statusText =
        "B" + std::to_string(floor_num) + "F/" + std::to_string(LAST_FLOOR)
        + "  HP:" + std::to_string(player.getNowHP()) + "/" + std::to_string(player.getMaxHP())
        + "  救助:" + std::to_string(mRescuedCount) + "/" + std::to_string(RESCUE_TARGET_NUM)
        + "  残りターン:" + std::to_string(mTurnLimit - mTurnCount) + "/" + std::to_string(mTurnLimit)
        + "  " + turnText;
    renderHudText(gRenderer, gFontN, statusText, 10, 10, hudColor);
    renderHudText(gRenderer, gFontN, "[WASD]移動  [Space]待機  [I]アイテム", 10, 42, subColor);

    // アイテム選択メニュー（P0-4）
    if (mItemMenuOpen)
    {
        const SDL_Color menuColor = {255, 255, 255, 255};
        const SDL_Color dimColor = {190, 190, 190, 255};
        renderHudText(gRenderer, gFontN, "—— アイテムメニュー ——", 10, 78, menuColor);
        renderHudText(gRenderer, gFontN,
            "1: 小ポーション x" + std::to_string(mItemInventory[ITEM_HEAL_SMALL]) +
            "    2: 中ポーション x" + std::to_string(mItemInventory[ITEM_HEAL_MEDIUM]) +
            "    3: 大ポーション x" + std::to_string(mItemInventory[ITEM_HEAL_LARGE]), 10, 108, menuColor);
        renderHudText(gRenderer, gFontN, "[1/2/3]使用(1ターン消費)    [IまたはEsc]閉じる", 10, 138, dimColor);
    }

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

<<<<<<< HEAD
    // 敵の初期化（P0-5: 階層ごとの構成）
    spawnFloorEnemies();

    // 救助対象・アイテムのスポーン（P0-3/P0-4）
    spawnRescueTargets();
    spawnItems();

    // ターン計数のリセット（P0-2）
    mTurnCount = 0;
    mItemMenuOpen = false;
=======
    enemies.clear();
    int id = 0;
    enemies = std::vector<Enemy>(NUM_ENEMY, Enemy(DEKA, id));
    for (auto &e : enemies)
    {
        e = EnemyFactory::createRandom(id, enemy_sprite_clips, getRandomDataPos());
        id++;
    }
>>>>>>> unchunks/Rogueをポケダンに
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
        // 死亡した敵は占有しない（P0-7: 死体の処理）
        if (e.getState() == DEAD)
            continue;
        if (e.getDataPos() == _data_pos)
            sameNum++;
    }
    return sameNum;
}

bool Dungeon::canGetOn(Ivec2 _data_pos)
{
    if (_data_pos.x < 0 || _data_pos.x >= FLOOR_W || _data_pos.y < 0 || _data_pos.y >= FLOOR_H)
        return false;
    if ((floor[_data_pos.y][_data_pos.x] != FLOOR)
     && (floor[_data_pos.y][_data_pos.x] != AISLE)
     && (floor[_data_pos.y][_data_pos.x] != STEP))
        return false;
    if (isOtherPos(_data_pos) >= 0)
        return false;
    return true;
}

Ivec2 Dungeon::getRandomDataPos()
{
<<<<<<< HEAD
    if (_roomCount <= 0)
    {
        SDL_Log("getRandomDataPos: invalid room count");
        return player.getDataPos();
    }

    constexpr int MAX_ATTEMPTS = 200;
    for (int attempt = 0; attempt < MAX_ATTEMPTS; ++attempt)
=======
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
>>>>>>> unchunks/Rogueをポケダンに
    {
        int roomNum = random_num(random_engine) % _roomCount;
        Room room = Room();
        switch (gNowScene)
        {
        case DUNGEON_AREA_DIVIDE:
            room = area_divide.getRoom(roomNum);
            break;
        case DUNGEON_RRA:
            room = rra.getRoom(roomNum);
            break;
        default:
            break;
        }

        if (room.w <= 0 || room.h <= 0)
            continue;

        Ivec2 data_pos;
        data_pos.x = room.x + random_num(random_engine) % room.w;
        data_pos.y = room.y + random_num(random_engine) % room.h;
        if (canGetOn(data_pos))
            return data_pos;
    }

    for (int roomIndex = 0; roomIndex < _roomCount; ++roomIndex)
    {
        Room room = Room();
        switch (gNowScene)
        {
        case DUNGEON_AREA_DIVIDE:
            room = area_divide.getRoom(roomIndex);
            break;
        case DUNGEON_RRA:
            room = rra.getRoom(roomIndex);
            break;
        default:
            continue;
        }

        for (int y = room.y; y < room.y + room.h; ++y)
        {
            for (int x = room.x; x < room.x + room.w; ++x)
            {
                Ivec2 data_pos(x, y);
                if (canGetOn(data_pos))
                    return data_pos;
            }
        }
    }

    SDL_Log("getRandomDataPos: failed to find valid spawn position");
    return player.getDataPos();
}

Enemy* Dungeon::whichEnemy(Ivec2 _data_pos)
{
    for (auto &e : enemies)
    {
        // 死亡した敵は攻撃できない（P0-7: 安全な参照取得）
        if (e.getState() == DEAD)
            continue;
        if ((e.getDataPos().x == _data_pos.x) && (e.getDataPos().y == _data_pos.y))
            return &e;
    }

    return nullptr;
}

bool Dungeon::setTiles()
{
    bool tilesLoaded = true;
    int x = 0, y = 0;

<<<<<<< HEAD
    // Open the map
    std::ifstream map(output_path("dungeon.map"));
    std::string strMap;

    // マップが読み込めなかった場合
    if (map.fail())
    {
        SDL_Log("Unable to load map file!\n");
        map.close();
        return false;
    }

    // Initialize the tiles
    for (int i = 0; i < TOTAL_TILES; ++i)
    {
        // Determines what kind of tile will be made
        int tileType = -1;

        // Read tile from map file
        map >> tileType;

        // If the was a problem in reading the map
        if (map.fail())
        {
            // Stop loading map
            SDL_Log("Error loading map: Unexpected end of file!\n");
=======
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
>>>>>>> unchunks/Rogueをポケダンに
            tilesLoaded = false;
            break;
        }

<<<<<<< HEAD
        // If the number is a valid tile number
        if ((tileType >= 0) && (tileType < TOTAL_TILE_SPRITES))
        {
            tileSet.at(i) = Tile(x, y, static_cast<CELL_TYPE>(tileType));
        }
        // If we don't recognize the tile type
        else
        {
            // Stop loading map
            SDL_Log("Error loading map: Invalid tile type at %d!\n", i);
            tilesLoaded = false;
            break;
        }

        // Move to next tile spot
        x += TILE_W;

        // If we've gone too far
        if (x >= LEVEL_WIDTH)
        {
            // Move back
            x = 0;

            // Move to the next row
            y += TILE_H;
        }
    }

    int mapTilesetW = 5;
    int mapTilesetH = 4;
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
=======
        x += TILE_W;
        if (x >= LEVEL_WIDTH)
        {
            x = 0;
            y += TILE_H;
        }
>>>>>>> unchunks/Rogueをポケダンに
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
<<<<<<< HEAD

void Dungeon::updateEnemyRoute(Enemy &_enemy, GOAL_TYPE _goalType)
{
    _enemy.routeClear();
    Ivec2 goal(0, 0);
    switch (_goalType)
    {
    case RANDOM_POS:
        while (!canGetOn(goal))
        {
            switch (gNowScene)
            {
            case DUNGEON_AREA_DIVIDE:
                goal = area_divide.getRandomFloorDataPos();
                break;
            case DUNGEON_RRA:
                goal = rra.getRandomFloorDataPos();
                break;
            default:
                break;
            }

            // SDL_Log("updateEnemyRoute: RANDOM_POS = GOAL(%d, %d)", goal.x, goal.y);

        }
        break;
    case PLAYER_POS:
        goal = player.getDataPos();

        // SDL_Log("updateEnemyRoute: PLAYER_POS = GOAL(%d, %d)", goal.x, goal.y);

        break;
    }
    _enemy.setGoal(floor, goal);
}

// ===== 時の救助隊仕様: 新メソッド実装 =====

void Dungeon::spawnRescueTargets()
{
    mRescueTargets.clear();
    mRescuedCount = 0;

    std::string names[] = {"フシギダネ", "ヒトカゲ", "ゼニガメ", "ピカチュウ", "イーブイ"};
    for(int i = 0; i < RESCUE_TARGET_NUM; i++)
    {
        Ivec2 pos;
        switch (gNowScene)
        {
        case DUNGEON_AREA_DIVIDE:
            pos = getRandomDataPos(area_divide.getRoomNum());
            break;
        case DUNGEON_RRA:
            pos = getRandomDataPos(rra.getRoomNum());
            break;
        default:
            pos = player.getDataPos();
            break;
        }
        mRescueTargets.push_back(RescueTarget(pos, names[i % 5]));
    }
    log.addText("救助対象が" + std::to_string(RESCUE_TARGET_NUM) + "体現れた！");
}

void Dungeon::spawnItems()
{
    mItems.clear();
    int numItems = 2 + (floor_num % 3);
    for(int i = 0; i < numItems; i++)
    {
        ITEM_TYPE type;
        int r = random_num(random_engine) % 100;
        if(r < 50) type = ITEM_HEAL_SMALL;
        else if(r < 80) type = ITEM_HEAL_MEDIUM;
        else type = ITEM_HEAL_LARGE;

        Ivec2 pos;
        switch (gNowScene)
        {
        case DUNGEON_AREA_DIVIDE:
            pos = getRandomDataPos(area_divide.getRoomNum());
            break;
        case DUNGEON_RRA:
            pos = getRandomDataPos(rra.getRoomNum());
            break;
        default:
            pos = player.getDataPos();
            break;
        }
        mItems.push_back(Item(type, pos));
    }
}

void Dungeon::spawnFloorEnemies()
{
    enemies.clear();
    int id = 0;
    int numEnemies = std::min(MAX_ENEMY_PER_FLOOR, NUM_ENEMY);

    for(int i = 0; i < numEnemies; i++)
    {
        ENEMY_TYPE type = getFloorEnemyType(floor_num);
        Enemy e(type, id);
        e.sprile_clips = enemy_sprite_clips.at(static_cast<int>(type));

        Ivec2 data_pos;
        switch (gNowScene)
        {
        case DUNGEON_AREA_DIVIDE:
            data_pos = getRandomDataPos(area_divide.getRoomNum());
            break;
        case DUNGEON_RRA:
            data_pos = getRandomDataPos(rra.getRoomNum());
            break;
        default:
            break;
        }
        e.setDataPos(data_pos);
        enemies.push_back(e);
        id++;
    }

    // NOTE: ボス戦は P1-2 で実装（P0 ではボスなし）
}

ENEMY_TYPE Dungeon::getFloorEnemyType(int _floor)
{
    // 階層に応じた敵の種別
    // 1-3F: 弱い敵, 4-6F: 中程度の敵, 7-9F: 強い敵
    if(_floor <= 3)
    {
        ENEMY_TYPE weak[] = {DEKA, JELYF, BALL, GROSSPIDER};
        return weak[random_num(random_engine) % 4];
    }
    else if(_floor <= 6)
    {
        ENEMY_TYPE mid[] = {GURI, YUMMY, IRON, TATSU};
        return mid[random_num(random_engine) % 4];
    }
    else
    {
        ENEMY_TYPE strong[] = {CRYSTAL, IRON, TATSU, GURI};
        return strong[random_num(random_engine) % 4];
    }
}

// NOTE: ボス戦は P1-2 で実装（P0 ではボスなし）

bool Dungeon::isAdjacentToRescueTarget()
{
    Ivec2 playerPos = player.getDataPos();
    for(auto &target : mRescueTargets)
    {
        if(target.isRescued()) continue;
        int dist = abs(target.getPos().x - playerPos.x) + abs(target.getPos().y - playerPos.y);
        if(dist == 1)
            return true;
    }
    return false;
}

void Dungeon::rescueTarget()
{
    Ivec2 playerPos = player.getDataPos();
    for(auto &target : mRescueTargets)
    {
        if(target.isRescued()) continue;
        int dist = abs(target.getPos().x - playerPos.x) + abs(target.getPos().y - playerPos.y);
        // 仕様: 対象のいるマスを移動して踏むことで救助（P0-3: 同一マス dist==0）
        if(dist == 0)
        {
            target.setRescued();
            mRescuedCount++;
            log.addText(target.getName() + "を救助した！(" + std::to_string(mRescuedCount) + "/" + std::to_string(RESCUE_TARGET_NUM) + ")");
            return;
        }
    }
}

void Dungeon::pickUpItem()
{
    Ivec2 playerPos = player.getDataPos();
    for(auto it = mItems.begin(); it != mItems.end(); ++it)
    {
        if(it->getPos() == playerPos)
        {
            mItemInventory[it->getType()]++;
            log.addText(it->getName() + "を拾った！");
            mItems.erase(it);
            return;
        }
    }
}

bool Dungeon::useItem(ITEM_TYPE _type)
{
    if(mItemInventory[_type] <= 0)
    {
        log.addText("アイテムを持っていない！");
        return false;
    }
    mItemInventory[_type]--;
    int heal = 0;
    switch(_type)
    {
    case ITEM_HEAL_SMALL:  heal = HEAL_SMALL; break;
    case ITEM_HEAL_MEDIUM: heal = HEAL_MEDIUM; break;
    case ITEM_HEAL_LARGE:  heal = HEAL_LARGE; break;
    default: break;
    }
    player.healed(heal);
    log.addText(std::to_string(heal) + "回復した！");
    return true;
}

void Dungeon::onActionComplete()
{
    // プレイヤーの1アクションが完了したときの処理（P0-2/P0-3/P0-4）
    mTurnCount++;
    rescueTarget();
    pickUpItem();
}

void Dungeon::useItemFromMenu(ITEM_TYPE _type)
{
    mItemMenuOpen = false;
    // アイテム使用に成功した場合のみ1ターン消費して敵のターンへ（P0-4）
    if (useItem(_type))
    {
        mTurnCount++;
        nowTurn = ENEMY;
        for(auto &e : enemies)
        {
            e.isMoved = true;
        }
    }
}

bool Dungeon::checkTurnLimit()
{
    if(mTurnCount >= mTurnLimit)
    {
        log.addText("ターン制限に達した！");
        return true;
    }
    return false;
}

bool Dungeon::checkVictory()
{
    return (mRescuedCount >= RESCUE_TARGET_NUM);
}

bool Dungeon::checkDefeat()
{
    return (player.getState() == DEAD) || checkTurnLimit();
}



=======
>>>>>>> unchunks/Rogueをポケダンに
