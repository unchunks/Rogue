#include "Scene/4_Dungeon.h"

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
        //     player.setDataPos(getRandomDataPos());
        //     break;
        // case SDLK_e:    // 敵の近くにワープ
        //     player.isMoved = false;
        //     player.setDataPos(Ivec2(
        //         enemies.at(0).getDataPos().x,
        //         enemies.at(0).getDataPos().y + 2));
        //     break;
        default:
            turn++;
            nowTurn = ENEMY;
            player.isMoved = false;
            for(auto &e : enemies)
            {
                e.isMoved = true;
            }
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
            // attack() はダメージを適用する副作用を持つため、一度だけ呼ぶ。
            // 以前は2回呼ばれており、ダメージが二重に入っていた。
            log.addText(player.attack(whichEnemy(player.getFrontDataPos())));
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
                        // attack() は副作用を持つため一度だけ呼ぶ（二重ダメージ防止）。
                        log.addText(e.attack(player));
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
                e = EnemyFactory::createRandom(e.ID, enemy_sprite_clips, getRandomDataPos());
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

    for (const auto& tile : tileSet)
        tile.render(camera);

    player.render(camera);

    for (auto &e : enemies)
        e.render(camera);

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

    // GoF Strategy:
    // 選択されたシーンに応じて生成アルゴリズムを差し替える。
    // Dungeon 本体は AreaDivide / RRA の具体型を直接扱わない。
    dungeonGenerator = DungeonGenerationStrategyFactory::create(gNowScene);
    dungeonGenerator->generate();
    dungeonGenerator->copyTo(floor);

    // タイルマップを読み込み
    if (!setTiles())
        SDL_Log("InitDungeon: Failed to load tile set!");

    Ivec2 data_pos;
    // SDL_Log("InitDungeon: プレイヤーを初期化");
    data_pos = getRandomDataPos();
    // SDL_Log("InitDungeon: 初期スポーン地点(%d, %d)", data_pos.x, data_pos.y);
    player.setDataPos(data_pos);
    player.isMoved = false;

    // SDL_Log("InitDungeon: 敵を初期化");
    enemies.clear();
    int id = 0;
    enemies = std::vector<Enemy>(NUM_ENEMY, Enemy(DEKA, id));
    for (auto &e : enemies)
    {
        // SDL_Log("InitDungeon: 敵の位置を初期化");
        e = EnemyFactory::createRandom(id, enemy_sprite_clips, getRandomDataPos());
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
    // Success flag
    bool tilesLoaded = true;

    // The tile offsets
    int x = 0, y = 0;

    // メモリ上の floor[][] から直接タイルを構築する。
    // 以前は dungeon.map をディスクから読み直していたが、書き出し先
    // (output_path: TMPDIR or /tmp) と読み込み元（カレントディレクトリ）が
    // 一致せず、Windows では /tmp が存在しないという問題があった。
    // 生成結果はすでに floor[][] にあるため、ファイル I/O は不要。
    for (int i = 0; i < TOTAL_TILES; ++i)
    {
        const int row = i / FLOOR_W;
        const int col = i % FLOOR_W;
        int tileType = static_cast<int>(floor[row][col]);

        // 有効なタイル番号か確認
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

        // 次のタイル位置へ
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
        for (y = 0; y < mapTilesetH; y++)
            for (x = 0; x < mapTilesetW; x++)
            {
                gTileClips[y * mapTilesetW + x].x = x * TILE_W;
                gTileClips[y * mapTilesetW + x].y = y * TILE_H;
                gTileClips[y * mapTilesetW + x].w = TILE_W;
                gTileClips[y * mapTilesetW + x].h = TILE_H;
            }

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
            if (!dungeonGenerator)
                throw std::runtime_error("Dungeon generator strategy is not selected");

            goal = dungeonGenerator->randomFloorDataPos();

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
