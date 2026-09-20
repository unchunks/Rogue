#include "Scene/4_Dungeon.h"

extern SDL_Renderer *gRenderer;
extern TTF_Font *gFontN;
extern SCENE gNowScene;

extern std::mt19937 random_engine;
extern std::uniform_int_distribution<int> random_num;

// マップ画像のテクスチャ
LTexture gTileTexture = LTexture();
SDL_Rect gTileClips[TOTAL_TILE_SPRITES];

int turn = 0;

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
} // namespace

Dungeon::Dungeon()
    : in_dungeon(true), go_next_floor(true), nowTurn(PLAYER), floor_num(0)
{
    tileSet.resize(TOTAL_TILES, Tile(0, 0, NONE));
    mPlayerSpriteClips.resize(ANIMATION_FRAMES * static_cast<int>(NO_DIRECTION), {0, 0, 0, 0});
    enemy_sprite_clips.resize(static_cast<int>(ENEMY_TYPE_NUMBER), std::vector<SDL_Rect>(ANIMATION_FRAMES * static_cast<int>(NO_DIRECTION), {0, 0, 0, 0}));
    if (!LoadData())
    {
        SDL_Log("Failed to load media!\n");
    }
    camera = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
}

Dungeon::~Dungeon()
{
    // Deallocate tiles
    tileSet.clear();
    tileSet.shrink_to_fit();

    // Free loaded images
    player.sprile_clips.clear();
    player.sprile_clips.shrink_to_fit();
    enemy_sprite_clips.clear();
    enemy_sprite_clips.shrink_to_fit();

    // player.mCharTexture.free(); //別の場所で解放済み?
    // gTileTexture.free();

    enemies.clear();
    enemies.shrink_to_fit();
}

void Dungeon::Input(SDL_Event event)
{
    if (!in_dungeon || go_next_floor)
    {
        return;
    }

    // プレイヤーのアップデート
    if (!player.onTileCenter())
    {
        player.isMoved = true;
    }
    else if (event.type == SDL_KEYDOWN && nowTurn == PLAYER)
    {
        switch (event.key.keysym.sym)
        {
        case SDLK_w:
        case SDLK_UP:
            turn++;
            player.isMoved = true;
            player.setDir(UP);
            break;
        case SDLK_a:
        case SDLK_LEFT:
            turn++;
            player.isMoved = true;
            player.setDir(LEFT);
            break;
        case SDLK_s:
        case SDLK_DOWN:
            turn++;
            player.isMoved = true;
            player.setDir(DOWN);
            break;
        case SDLK_d:
        case SDLK_RIGHT:
            turn++;
            player.isMoved = true;
            player.setDir(RIGHT);
            break;
        case SDLK_SPACE:
            turn++;
            nowTurn = ENEMY;
            player.isMoved = false;
            for(auto &e : enemies)
            {
                e.isMoved = true;
            }
            // SDL_Log("敵のターン===============================================================================");
		break;
        case SDLK_q:
            player.isMoved = false;
            in_dungeon = false;
            go_next_floor = true;
            break;
        // NOTE: 以下デバッグ用
        // case SDLK_1:    // 見た目をプレイヤーに変更
        //     player.isMoved = false;
        //     player.sprile_clips = mPlayerSpriteClips;
        //     break;
        // case SDLK_2:    // 見た目をデカに変更
        //     player.isMoved = false;
        //     player.sprile_clips = enemy_sprite_clips[0];
        //     break;
        // case SDLK_3:    // 見た目をグリに変更
        //     player.isMoved = false;
        //     player.sprile_clips = enemy_sprite_clips[1];
        //     break;
        // case SDLK_4:    // 見た目をジェリフに変更
        //     player.isMoved = false;
        //     player.sprile_clips = enemy_sprite_clips[2];
        //     break;
        // case SDLK_5:    // 見た目をヤミーに変更
        //     player.isMoved = false;
        //     player.sprile_clips = enemy_sprite_clips[3];
        //     break;
        // case SDLK_6:    // 見た目をクリスタルに変更
        //     player.isMoved = false;
        //     player.sprile_clips = enemy_sprite_clips[4];
        //     break;
        // case SDLK_7:    // 見た目をグロスパイダーに変更
        //     player.isMoved = false;
        //     player.sprile_clips = enemy_sprite_clips[5];
        //     break;
        // case SDLK_8:    // 見た目をアイアンに変更
        //     player.isMoved = false;
        //     player.sprile_clips = enemy_sprite_clips[6];
        //     break;
        // case SDLK_t:    // ランダムな位置にワープ
        //     player.isMoved = false;
        //     switch (gNowScene)
        //     {
        //         case DUNGEON_AREA_DIVIDE:
        //             player.setDataPos(getRandomDataPos(area_divide.getRoomNum()));
        //             break;
        //         case DUNGEON_RRA:
        //             player.setDataPos(getRandomDataPos(rra.getRoomNum()));
        //             break;
        //         default:
        //             break;
        //     }
        //     break;
        // case SDLK_e:    // 敵の近くにワープ
        //     player.isMoved = false;
        //     player.setDataPos(Ivec2(
        //         enemies.at(0).getDataPos().x,
        //         enemies.at(0).getDataPos().y + 2));
        //     break;
        default:
            break;
        }
        if(!player.isMoved || turn % 3 == 0)
        {
            player.healed(1);
            // log.addText("HPが1回復した！");
        }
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

    bool all_e_on_ceneter = true;

    // プレイヤーのアップデート
    if (nowTurn == PLAYER && player.isMoved)
    {
        // if (player.onTileCenter())
        // {
        //     SDL_Log("プレイヤーのターン=========================================================================");
        // }
        if( (player.onTileCenter()) && ( isOtherPos( player.getFrontDataPos() ) >= 0 ) )
        {
            std::string attackLog = player.attack(whichEnemy(player.getFrontDataPos()));
            log.addText(attackLog);
        }
        else
        {
            std::vector<Character> otherCharacters;
            for (auto &enemy : enemies)
            {
                otherCharacters.push_back(static_cast<Character>(enemy));
            }
            player.move(tileSet, otherCharacters);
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

    if (player.getState() == DEAD)
    {
        quit();
        gNowScene = SCENE::GAME_OVER;
        return;
    }
}

void Dungeon::Output()
{
    if (!in_dungeon || go_next_floor)
        return;

    for (auto tile : tileSet)
        tile.render(camera);

    player.render(camera);

    for (auto &e : enemies)
        e.render(camera);

    const SDL_Color hudColor = {255, 255, 255, 255};
    const SDL_Color subColor = {200, 200, 200, 255};
    const std::string turnText = (nowTurn == PLAYER) ? "プレイヤーターン" : "敵ターン";
    const std::string statusText =
        "B" + std::to_string(floor_num) + "F"
        + "  HP:" + std::to_string(player.getNowHP()) + "/" + std::to_string(player.getMaxHP())
        + "  Lv." + std::to_string(player.level)
        + "  EXP:" + std::to_string(player.exp) + "/" + std::to_string(player.level * PLAYER_EXP)
        + "  " + turnText;
    renderHudText(gRenderer, gFontN, statusText, 10, 10, hudColor);
    renderHudText(gRenderer, gFontN, "[WASD]移動  [Space]ターン終了  [Q]撤退", 10, 42, subColor);

    log.render(gRenderer);
}

bool Dungeon::LoadData()
{
    // Loading success flag
    bool success = true;

    // プレイヤーのスプライトシートのテクスチャを読み込む
    if (!player.mCharTexture.loadFromFile(resource_path("character.png")))
    {
        SDL_Log("Failed to load walking animation texture!\n");
        success = false;
    }
    else
    {
        // プレイヤースプライトクリップを設定する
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

        // 敵スプライトクリップを設定する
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

    // Load tile texture
    if (!gTileTexture.loadFromFile(resource_path("dungeon_tiles.png")))
    {
        SDL_Log("Failed to load tile set texture!\n");
        success = false;
    }

    return success;
}

void Dungeon::PlayMusic()
{
}

void Dungeon::InitDungeon()
{
    // SDL_Log("InitDungeon: ダンジョンを初期化\n");
    floor_num++;
    in_dungeon = true;
    go_next_floor = false;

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

    // 選択した方法でダンジョンを生成
    switch (gNowScene)
    {
    case DUNGEON_AREA_DIVIDE:
        area_divide.generate();
        for (int y = 0; y < FLOOR_H; y++)
            for (int x = 0; x < FLOOR_W; x++)
                floor[y][x] = area_divide.buff[y + 1][x + 1];
        break;
    case DUNGEON_RRA:
        rra.generate();
        for (int y = 0; y < FLOOR_H; y++)
            for (int x = 0; x < FLOOR_W; x++)
                floor[y][x] = rra.buff[y + 1][x + 1];
        break;
    default:
        break;
    }

    // タイルマップを読み込み
    if (!setTiles())
        SDL_Log("InitDungeon: Failed to load tile set!");

    Ivec2 data_pos;
    // SDL_Log("InitDungeon: プレイヤーを初期化");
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
    // SDL_Log("InitDungeon: 初期スポーン地点(%d, %d)", data_pos.x, data_pos.y);
    player.setDataPos(data_pos);
    player.isMoved = false;

    // SDL_Log("InitDungeon: 敵を初期化");
    enemies.clear();
    int id = 0;
    enemies = std::vector<Enemy>(NUM_ENEMY, Enemy(DEKA, id));
    for (auto &e : enemies)
    {
        e = Enemy(static_cast<ENEMY_TYPE>(random_num(random_engine) % static_cast<int>(ENEMY_TYPE_NUMBER)), id);
        e.sprile_clips = enemy_sprite_clips.at(static_cast<int>(e.getEnemyType()));

        // SDL_Log("InitDungeon: 敵の位置を初期化");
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
        // SDL_Log("InitDungeon: 敵の位置(%d, %d)", e.getDataPos().x, e.getDataPos().y);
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
}

int Dungeon::isOtherPos(Ivec2 _data_pos)
{
    int sameNum = -1;
    if (player.getDataPos() == _data_pos)
        sameNum++;
    for (auto e : enemies)
    {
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

Ivec2 Dungeon::getRandomDataPos(int _roomCount)
{
    if (_roomCount <= 0)
    {
        SDL_Log("getRandomDataPos: invalid room count");
        return player.getDataPos();
    }

    constexpr int MAX_ATTEMPTS = 200;
    for (int attempt = 0; attempt < MAX_ATTEMPTS; ++attempt)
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

Enemy &Dungeon::whichEnemy(Ivec2 _data_pos)
{
    for (auto &e : enemies)
        if ((e.getDataPos().x == _data_pos.x) && (e.getDataPos().y == _data_pos.y))
            return e;

    throw std::runtime_error("Enemy not found");
}

bool Dungeon::setTiles()
{
    // Success flag
    bool tilesLoaded = true;

    // The tile offsets
    int x = 0, y = 0;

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
            tilesLoaded = false;
            break;
        }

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
    }

    // Close the file
    map.close();

    // If the map was loaded fine
    return tilesLoaded;
}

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

void Dungeon::updateFogOfWar()
{
    Ivec2 playerPos = player.getDataPos();
    for(auto &tile : tileSet)
    {
        Ivec2 tilePos(tile.getBox().x / TILE_W, tile.getBox().y / TILE_H);
        int dist = abs(tilePos.x - playerPos.x) + abs(tilePos.y - playerPos.y);
        if(dist <= FOG_OF_WAR_RADIUS)
        {
            tile.setExplored();
            tile.setVisible(true);
        }
        else
        {
            tile.setVisible(false);
        }
    }
}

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

    // 最終階層にボスを追加
    if(floor_num == LAST_FLOOR)
    {
        spawnBoss();
    }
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

void Dungeon::spawnBoss()
{
    ENEMY_TYPE bossType = getFloorEnemyType(LAST_FLOOR);
    Enemy boss(bossType, 999, LAST_FLOOR);
    boss.sprile_clips = enemy_sprite_clips.at(static_cast<int>(bossType));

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
    boss.setDataPos(data_pos);
    enemies.push_back(boss);
    log.addText("【ボス】" + boss.getName() + "が現れた！");
}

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
        if(dist == 1)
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

void Dungeon::useItem(ITEM_TYPE _type)
{
    if(mItemInventory[_type] <= 0)
    {
        log.addText("アイテムを持っていない！");
        return;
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



