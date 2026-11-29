#include "Scene/4_Dungeon.h"
#include "Gameplay/Commands/PlayerCommands.h"
#include "Gameplay/Systems/CombatSystem.h"

extern SDL_Renderer *gRenderer;
extern TTF_Font *gFontN;
extern TTF_Font *gFontB;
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
int renderHudText(SDL_Renderer *_renderer, TTF_Font *_font, const std::string &_text, int _x, int _y, SDL_Color _color)
{
    if (_renderer == nullptr || _font == nullptr)
        return 0;

    SDL_Surface *shadowSurface = TTF_RenderUTF8_Blended(_font, _text.c_str(), {0, 0, 0, 255});
    if (shadowSurface != nullptr)
    {
        SDL_Texture *shadowTexture = SDL_CreateTextureFromSurface(_renderer, shadowSurface);
        if (shadowTexture != nullptr)
        {
            SDL_Rect shadowDest = {_x + 1, _y + 1, shadowSurface->w, shadowSurface->h};
            SDL_RenderCopy(_renderer, shadowTexture, nullptr, &shadowDest);
            SDL_DestroyTexture(shadowTexture);
        }
        SDL_FreeSurface(shadowSurface);
    }

    SDL_Surface *surface = TTF_RenderUTF8_Blended(_font, _text.c_str(), _color);
    if (surface == nullptr)
        return 0;

    int width = surface->w;
    SDL_Texture *texture = SDL_CreateTextureFromSurface(_renderer, surface);
    if (texture != nullptr)
    {
        SDL_Rect dest = {_x, _y, surface->w, surface->h};
        SDL_RenderCopy(_renderer, texture, nullptr, &dest);
        SDL_DestroyTexture(texture);
    }
    SDL_FreeSurface(surface);
    return width;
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
    mMission.reset();
    mTurnWarningShown = false;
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
    case SDLK_i:
        mItemMenuOpen = true;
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
            mMission.mTurnCount
        };
        command->Execute(ctx);
        mTurnSystem.OnPlayerActionStarted();
        onActionComplete();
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

    if (mTurnSystem.GetPhase() == TurnPhase::ENEMY_ACTING)
    {
        nowTurn = ENEMY;
    }
    else
    {
        nowTurn = PLAYER;
    }

    // ターン制限警告（残り20ターン）
    if (!mTurnWarningShown && (mMission.getRemainingTurns() <= 20) && (mMission.getRemainingTurns() > 0))
    {
        mTurnWarningShown = true;
        log.addText("残りターンが少ない！急ごう！");
    }

    // 勝利判定: 全救助目標を救助した
    if (checkVictory())
    {
        log.addText("全ての仲間を救助した！ミッション完了！");
        gLastResult = "救助 " + std::to_string(mMission.getRescuedCount()) + " / " + std::to_string(mMission.getTurnCount()) + " ターン";
        quit();
        gNowScene = SCENE::CONGRATULATIONS;
        return;
    }

    // 敗北判定: 全滅またはターン制限超過
    if (checkDefeat() || mTurnSystem.GetPhase() == TurnPhase::GAME_OVER)
    {
        gDefeatReason = (player.getState() == DEAD) ? "目の前が暗くなった..." : "時間切れだ...救助を断念した...";
        log.addText(gDefeatReason);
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

    // HUD背景バー（半透明の黒で視認性を向上）
    SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(gRenderer, 0, 0, 0, 160);
    SDL_Rect hudBg = {0, 0, SCREEN_WIDTH, 70};
    SDL_RenderFillRect(gRenderer, &hudBg);
    SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_NONE);

    const SDL_Color floorColor = {255, 255, 255, 255};
    const bool hpLow = (player.getMaxHP() > 0) && (player.getNowHP() * 10 < player.getMaxHP() * 3);
    const SDL_Color hpColor = hpLow ? SDL_Color{255, 60, 60, 255} : SDL_Color{255, 255, 255, 255};
    const SDL_Color turnCountColor = {255, 255, 0, 255};
    const SDL_Color rescueColor = {0, 255, 0, 255};
    const SDL_Color itemColor = {255, 255, 255, 255};
    const SDL_Color turnIndicatorColor = (nowTurn == PLAYER)
        ? SDL_Color{255, 255, 255, 255}
        : SDL_Color{255, 160, 160, 255};
    const SDL_Color subColor = {200, 200, 200, 255};

    int totalItems = 0;
    for (int i = 0; i < ITEM_TYPE_NUMBER; ++i)
    {
        totalItems += mItemInventory[i];
    }
    const int remainingTurns = std::max(0, mMission.getRemainingTurns());
    const std::string turnText = (nowTurn == PLAYER) ? "自ターン" : "敵ターン";

    int x = 12;
    const int y = 8;
    const int spacing = 20;

    // 1. フロア (n/total format, e.g. "フロア: 2/5", 白色)
    x += renderHudText(gRenderer, gFontN, "フロア: " + std::to_string(floor_num) + "/" + std::to_string(mMission.getFloorCount()), x, y, floorColor) + spacing;

    // 2. HP (HP: Current/Max HP, e.g. "HP: 80/100", 通常白色・30%未満赤色)
    x += renderHudText(gRenderer, gFontN, "HP: " + std::to_string(player.getNowHP()) + "/" + std::to_string(player.getMaxHP()), x, y, hpColor) + spacing;

    // 3. 残りターン (Large, prominent display, e.g. "残りターン: 185", 黄色)
    TTF_Font *turnFont = gFontB ? gFontB : gFontN;
    x += renderHudText(gRenderer, turnFont, "残りターン: " + std::to_string(remainingTurns), x, y, turnCountColor) + spacing;

    // 4. 救助 (x/N format, e.g. "救助: 1/3", 緑色)
    x += renderHudText(gRenderer, gFontN, "救助: " + std::to_string(mMission.getRescuedCount()) + "/" + std::to_string(mMission.getRescueTarget()), x, y, rescueColor) + spacing;

    // 5. 所持品 (e.g. "所持品: 3", 白色)
    x += renderHudText(gRenderer, gFontN, "所持品: " + std::to_string(totalItems), x, y, itemColor) + spacing;

    // 6. ターン表示 (e.g. "自ターン" / "敵ターン")
    x += renderHudText(gRenderer, gFontN, turnText, x, y, turnIndicatorColor) + spacing;

    // 操作ガイド（2行目）
    renderHudText(gRenderer, gFontN, "[WASD]移動  [Space]待機  [I]アイテム", 12, 40, subColor);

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

    if (floor_num > mMission.getFloorCount())
    {
        quit();
        gNowScene = SCENE::CONGRATULATIONS;
        return;
    }

    log.reset();

    if (floor_num > 1)
    {
        log.addText("次のフロアへ進んだ！ (" + std::to_string(floor_num) + "/" + std::to_string(mMission.getFloorCount()) + "F)");
    }

    if (floor_num == mMission.getFloorCount())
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

    // 敵の初期化（P0-5: 階層ごとの構成）
    spawnFloorEnemies();

    // 救助対象・アイテムのスポーン（P0-3/P0-4）
    spawnRescueTargets();
    spawnItems();

    mItemMenuOpen = false;
}

void Dungeon::quit()
{
    in_dungeon = true;
    go_next_floor = true;
    floor_num = 0;
    player.reset();
    enemies.clear();
    mTurnSystem.Reset();
    mMission.reset();
    mTurnWarningShown = false;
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
    if (!dungeonGenerator)
        throw std::runtime_error("Dungeon generator strategy is not selected");

    const int roomCount = dungeonGenerator->roomCount();
    if (roomCount <= 0)
    {
        SDL_Log("getRandomDataPos: invalid room count");
        return player.getDataPos();
    }

    constexpr int MAX_ATTEMPTS = 200;
    for (int attempt = 0; attempt < MAX_ATTEMPTS; ++attempt)
    {
        int roomNum = random_num(random_engine) % roomCount;
        Room room = dungeonGenerator->roomAt(roomNum);

        if (room.w <= 0 || room.h <= 0)
            continue;

        Ivec2 data_pos;
        data_pos.x = room.x + random_num(random_engine) % room.w;
        data_pos.y = room.y + random_num(random_engine) % room.h;
        if (canGetOn(data_pos))
            return data_pos;
    }

    for (int roomIndex = 0; roomIndex < roomCount; ++roomIndex)
    {
        Room room = dungeonGenerator->roomAt(roomIndex);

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

// ===== 時の救助隊仕様: 新メソッド実装 =====

void Dungeon::spawnRescueTargets()
{
    mRescueTargets.clear();

    std::string names[] = {"フシギダネ", "ヒトカゲ", "ゼニガメ", "ピカチュウ", "イーブイ"};
    int needed = mMission.getRescueTarget() - mMission.getRescuedCount();
    int countToSpawn = (needed > 0) ? (needed < RESCUE_TARGET_NUM ? needed : RESCUE_TARGET_NUM) : 0;
    for (int i = 0; i < countToSpawn; i++)
    {
        Ivec2 pos = getRandomDataPos();
        mRescueTargets.push_back(RescueTarget(pos, names[i % 5]));
    }
    if (countToSpawn > 0)
    {
        log.addText("救助対象が" + std::to_string(countToSpawn) + "体現れた！");
    }
}

void Dungeon::spawnItems()
{
    mItems.clear();
    int numItems = 2 + (floor_num % 3);
    for (int i = 0; i < numItems; i++)
    {
        ITEM_TYPE type;
        int r = random_num(random_engine) % 100;
        if (r < 50) type = ITEM_HEAL_SMALL;
        else if (r < 80) type = ITEM_HEAL_MEDIUM;
        else type = ITEM_HEAL_LARGE;

        Ivec2 pos = getRandomDataPos();
        mItems.push_back(Item(type, pos));
    }
}

void Dungeon::spawnFloorEnemies()
{
    enemies.clear();
    int id = 0;
    int numEnemies = std::min(MAX_ENEMY_PER_FLOOR, NUM_ENEMY);

    for (int i = 0; i < numEnemies; i++)
    {
        ENEMY_TYPE type = getFloorEnemyType(floor_num);
        Enemy e(type, id);
        e.sprile_clips = enemy_sprite_clips.at(static_cast<int>(type));

        Ivec2 data_pos = getRandomDataPos();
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
    if (_floor <= 3)
    {
        ENEMY_TYPE weak[] = {DEKA, JELYF, BALL, GROSSPIDER};
        return weak[random_num(random_engine) % 4];
    }
    else if (_floor <= 6)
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
    for (auto &target : mRescueTargets)
    {
        if (target.isRescued()) continue;
        int dist = abs(target.getPos().x - playerPos.x) + abs(target.getPos().y - playerPos.y);
        if (dist == 1)
            return true;
    }
    return false;
}

void Dungeon::rescueTarget()
{
    Ivec2 playerPos = player.getDataPos();
    for (auto &target : mRescueTargets)
    {
        if (target.isRescued()) continue;
        int dist = abs(target.getPos().x - playerPos.x) + abs(target.getPos().y - playerPos.y);
        // 仕様: 対象のいるマスを移動して踏むことで救助（P0-3: 同一マス dist==0）
        if (dist == 0)
        {
            target.setRescued();
            mMission.addRescue();
            log.addText(target.getName() + "を救助した！ (" + std::to_string(mMission.getRescuedCount()) + "/" + std::to_string(mMission.getRescueTarget()) + ")");
            return;
        }
    }
}

void Dungeon::pickUpItem()
{
    Ivec2 playerPos = player.getDataPos();
    for (auto it = mItems.begin(); it != mItems.end(); ++it)
    {
        if (it->getPos() == playerPos)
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
    if (mItemInventory[_type] <= 0)
    {
        log.addText("アイテムを持っていない！");
        return false;
    }
    mItemInventory[_type]--;
    int heal = 0;
    std::string itemName;
    switch (_type)
    {
    case ITEM_HEAL_SMALL:
        itemName = "小ポーション";
        heal = HEAL_SMALL;
        break;
    case ITEM_HEAL_MEDIUM:
        itemName = "中ポーション";
        heal = HEAL_MEDIUM;
        break;
    case ITEM_HEAL_LARGE:
        itemName = "大ポーション";
        heal = HEAL_LARGE;
        break;
    default:
        itemName = "アイテム";
        break;
    }
    player.healed(heal);
    log.addText(itemName + "を使った！HPが" + std::to_string(heal) + "回復した！");
    return true;
}

void Dungeon::onActionComplete()
{
    // プレイヤーの1アクションが完了したときの処理（P0-2/P0-3/P0-4）
    mMission.advanceTurn();
    rescueTarget();
    pickUpItem();
}

void Dungeon::useItemFromMenu(ITEM_TYPE _type)
{
    mItemMenuOpen = false;
    // アイテム使用に成功した場合のみ1ターン消費して敵のターンへ（P0-4）
    if (useItem(_type))
    {
        mMission.advanceTurn();
        nowTurn = ENEMY;
        for (auto &e : enemies)
        {
            e.isMoved = true;
        }
        mTurnSystem.OnPlayerActionStarted();
    }
}

bool Dungeon::checkTurnLimit()
{
    return mMission.isTurnLimitReached();
}

bool Dungeon::checkVictory()
{
    return mMission.isComplete();
}

bool Dungeon::checkDefeat()
{
    return (player.getState() == DEAD) || checkTurnLimit();
}
