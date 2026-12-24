#include "Scene/4_Dungeon.h"
#include <cmath>
#include "Gameplay/Commands/PlayerCommands.h"
#include "Gameplay/Commands/UseSkillCommand.h"
#include "Gameplay/Systems/CombatSystem.h"
#include "Meta/MetaSession.h"
#include "Render3D/Renderer3D.h"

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

constexpr float DESCEND_SECONDS = 0.65f;    // 階段を降りる演出（3D表示）
constexpr float OUTCOME_SECONDS = 1.3f;     // 決着の場面を見せる時間（3D表示）
constexpr Uint32 HOLD_REPEAT_MS = 190;      // これより長く押した方向キーは歩き続ける

DIRECTION keyDirection(SDL_Keycode _key)
{
    switch (_key)
    {
    case SDLK_w: case SDLK_UP: return UP;
    case SDLK_a: case SDLK_LEFT: return LEFT;
    case SDLK_s: case SDLK_DOWN: return DOWN;
    case SDLK_d: case SDLK_RIGHT: return RIGHT;
    default: return NO_DIRECTION;
    }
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

    // P6-2 / P6-4: 演出・音響システムがイベントバスを購読
    mEffectSystem.SubscribeTo(mEventBus);
    mAudioSystem.SubscribeTo(mEventBus);
    mView.SubscribeTo(mEventBus);
    // P8: 満腹度回復イベントを購読
    mHungerSystem.SubscribeTo(mEventBus, player);
    // P4: 敵撃破時のアイテムドロップを購読
    mEventBus.Subscribe<EnemyDefeatedEvent>([this](const EnemyDefeatedEvent& evt)
    {
        ItemSystem::TryDropEnemyItem(floor_num, Ivec2(evt.tileX, evt.tileY), mItems, evt.enemyName, &mEventBus);
    });
    mEffectSystem.SetPlayerPosGetter([this]()
    {
        return player.getDataPos();
    });
    mEffectSystem.SetTargetResolver([this](const std::string& _name, Ivec2& _outPos, bool& _outIsPlayer) -> bool
    {
        if (player.getName() == _name)
        {
            _outPos = player.getDataPos();
            _outIsPlayer = true;
            return true;
        }
        for (const auto& partner : mPartners)
        {
            if (partner.getName() == _name && partner.getState() != DEAD)
            {
                _outPos = partner.getDataPos();
                _outIsPlayer = true;
                return true;
            }
        }
        for (const auto& e : enemies)
        {
            if (e.getName() == _name && e.getState() != DEAD)
            {
                _outPos = e.getDataPos();
                _outIsPlayer = false;
                return true;
            }
        }
        for (const auto& e : enemies)
        {
            if (e.getName() == _name)
            {
                _outPos = e.getDataPos();
                _outIsPlayer = false;
                return true;
            }
        }
        return false;
    });
}

void Dungeon::SetResourceManager(ResourceManager* _resources)
{
    mEffectSystem.SetResources(_resources);
    mAudioSystem.SetResources(_resources);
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

    // 全キャラ共有のテクスチャは、レンダラーが生きているうちに解放する
    player.mCharTexture.free();
    gTileTexture.free();
}

void Dungeon::OnEnter()
{
    in_dungeon = true;
    mMission = MetaSession::Instance().getSelectedMission();
    mMission.reset();
    MetaSession::Instance().applyProfileToPlayer(player);
    mPartners = MetaSession::Instance().createActivePartners(mPlayerSpriteClips);
    mPendingRecruits.clear();
    MetaSession::Instance().loadStorageToInventory(mItemInventory);
    mCollectedCoins = 0;
    mItemMenu.close();
    mTurnWarningShown = false;
    mEffectSystem.Reset();
    mHungerSystem.Reset();
    mView.reset();
    mMapOpen = false;
    mDescend = 0.0f;
    mOutcomeTimer = -1.0f;
    mHeldKey = SDLK_UNKNOWN;
    mHasBufferedInput = false;
}

void Dungeon::OnExit()
{
    mEffectSystem.Reset();
    mView.reset();
}

void Dungeon::Input(SDL_Event event)
{
    const bool use3D = Renderer3D::Active();
    const SDL_Keycode pressedKey = event.key.keysym.sym;
    if (event.type == SDL_KEYDOWN && event.key.repeat == 0 && keyDirection(pressedKey) != NO_DIRECTION)
    {
        mHeldKey = pressedKey;
        mHeldSince = SDL_GetTicks();
        mWalkFrom = Ivec2(-1, -1);
    }
    else if (event.type == SDL_KEYUP && pressedKey == mHeldKey)
    {
        mHeldKey = SDLK_UNKNOWN;
    }

    if (!in_dungeon || go_next_floor)
    {
        return;
    }

    // アイテム選択メニュー（P4-3）
    if (mItemMenu.isOpen())
    {
        const ItemMenu::MenuResult menuRes = mItemMenu.handleInput(event, mItemInventory);
        if (menuRes.action == ItemMenu::Action::USE_ITEM)
        {
            useItemFromMenu(menuRes.itemType);
        }
        else if (menuRes.action == ItemMenu::Action::DROP_ITEM)
        {
            dropItemFromMenu(menuRes.itemType);
        }
        return;
    }

    if (use3D && event.type == SDL_KEYDOWN)
    {
        if (pressedKey == SDLK_m)
        {
            mMapOpen = !mMapOpen;
            return;
        }
        // 押しっぱなしの移動は continueInput が続けるので、キーリピートは使わない
        if (mOutcomeTimer >= 0.0f || (event.key.repeat != 0 && keyDirection(pressedKey) != NO_DIRECTION))
        {
            return;
        }
        if (mView.isBusy())
        {
            if (event.key.repeat == 0)
            {
                mBufferedInput = event;
                mHasBufferedInput = true;
            }
            return;
        }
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

    if (player.consumeSleep())
    {
        mEventBus.Publish(LogMessageEvent{"プレイヤーは ねむっていて 動けない！"});
        if (!player.isSleeping())
        {
            mEventBus.Publish(LogMessageEvent{"プレイヤーは 目をさました！"});
        }
        mMission.advanceTurn();
        mTurnSystem.OnPlayerActionStarted();
        onActionComplete();
        return;
    }

    if (player.consumeStun())
    {
        mEventBus.Publish(LogMessageEvent{"プレイヤーは しびれて 動けない！"});
        mMission.advanceTurn();
        mTurnSystem.OnPlayerActionStarted();
        onActionComplete();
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
    case SDLK_1:
        command = std::make_unique<UseSkillCommand>(0);
        break;
    case SDLK_2:
        command = std::make_unique<UseSkillCommand>(1);
        break;
    case SDLK_3:
        command = std::make_unique<UseSkillCommand>(2);
        break;
    case SDLK_4:
        command = std::make_unique<UseSkillCommand>(3);
        break;
    case SDLK_f:
        command = std::make_unique<SearchCommand>();
        break;
    case SDLK_SPACE:
        command = std::make_unique<WaitCommand>();
        break;
    case SDLK_i:
        mItemMenu.open();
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
            mMission.mTurnCount,
            &mPartners
        };
        if (command->Execute(ctx))
        {
            if (event.key.keysym.sym == SDLK_f)
            {
                mEventBus.Publish(LogMessageEvent{"あたりを さぐった…"});
                revealAdjacentGimmicks(SEARCH_REVEAL_CHANCE_PERCENT);
            }
            else if (event.key.keysym.sym == SDLK_SPACE)
            {
                revealAdjacentGimmicks(WAIT_REVEAL_CHANCE_PERCENT);
            }
            mTurnSystem.OnPlayerActionStarted();
            onActionComplete();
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

    mEffectSystem.Update();

    const bool use3D = Renderer3D::Active();
    if (go_next_floor)
    {
        // 階段まで歩き、降りきってから次のフロアを作る
        if (use3D && mView.hasFloor() && mDescend < 1.0f)
        {
            return;
        }
        mDescend = 0.0f;
        InitDungeon();
        if (use3D && in_dungeon && !go_next_floor)
        {
            loadView();
        }
        return;
    }

    player.setCamera(camera);

    if (use3D)
    {
        continueInput();
        // 1手ぶんのロジックを一気に進め、見せ方は DungeonView3D に任せる
        constexpr int MAX_STEPS = 64;
        for (int i = 0; i < MAX_STEPS; ++i)
        {
            stepTurn();
            if (go_next_floor || checkVictory() || mTurnSystem.GetPhase() == TurnPhase::PLAYER_INPUT || mTurnSystem.GetPhase() == TurnPhase::GAME_OVER)
            {
                break;
            }
        }
    }
    else
    {
        stepTurn();
    }
    if (mView.hasFloor() && in_dungeon)
    {
        mView.sync(viewSource());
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
        if (holdOutcome())
        {
            return;
        }
        log.addText("全ての仲間を救助した！ミッション完了！");
        MetaSession::Instance().recordVictory(mMission, floor_num, mItemInventory, mCollectedCoins, mPendingRecruits);
        gLastResult = "救助 " + std::to_string(mMission.getRescuedCount()) + " / " + std::to_string(mMission.getTurnCount()) + " ターン";
        quit();
        gNowScene = SCENE::CONGRATULATIONS;
        return;
    }

    // P4: ふっかつのタネによる自動復活判定
    if ((player.getState() == DEAD || player.getNowHP() <= 0) &&
        ItemSystem::TryConsumeReviverSeed(player, mItemInventory, &mEventBus))
    {
        if (mTurnSystem.GetPhase() == TurnPhase::GAME_OVER)
        {
            mTurnSystem.StartPlayerTurn();
        }
    }

    // 敗北判定: 全滅またはターン制限超過
    if (checkDefeat() || mTurnSystem.GetPhase() == TurnPhase::GAME_OVER)
    {
        if (holdOutcome())
        {
            return;
        }
        gDefeatReason = (player.getState() == DEAD) ? "目の前が暗くなった..." : "時間切れだ...救助を断念した...";
        log.addText(gDefeatReason);
        MetaSession::Instance().recordDefeat(mMission, floor_num, gDefeatReason);
        quit();
        gNowScene = SCENE::GAME_OVER;
        return;
    }
}

void Dungeon::stepTurn()
{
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

    const TurnPhase prevPhase = mTurnSystem.GetPhase();

    mTurnSystem.Update(
        player,
        enemies,
        tileSet,
        floor,
        getRandomGoal,
        respawnEnemy,
        &mEventBus,
        &mPartners
    );

    const TurnPhase newPhase = mTurnSystem.GetPhase();
    if (prevPhase == TurnPhase::PLAYER_ACTING && newPhase != TurnPhase::PLAYER_ACTING && newPhase != TurnPhase::FLOOR_CLEARED)
    {
        onPlayerActionResolved();
    }
    if (prevPhase == TurnPhase::ENEMY_ACTING && newPhase == TurnPhase::PLAYER_INPUT)
    {
        onTurnCompleted();
    }

    if (mTurnSystem.GetPhase() == TurnPhase::FLOOR_CLEARED)
    {
        go_next_floor = true;
        mTurnSystem.StartPlayerTurn();
    }
}

// ===== 3D表示 =====

DungeonView3D::Source Dungeon::viewSource()
{
    return {floor, player, mPartners, enemies, mItems, mRescueTargets, mTrapSystem.GetTraps()};
}

void Dungeon::loadView()
{
    mView.loadFloor(viewSource(), collectFloorRooms(), mMission.getName(), floor_num, mMission.getFloorCount());
    mHud.startBanner();
    mHasBufferedInput = false;
}

void Dungeon::continueInput()
{
    if (mOutcomeTimer >= 0.0f || mView.isBusy() || mItemMenu.isOpen() || mTurnSystem.GetPhase() != TurnPhase::PLAYER_INPUT)
    {
        return;
    }
    // ここで渡す入力は実際のキー操作ではないので、押しっぱなしの記録を元に戻す
    const SDL_Keycode heldKey = mHeldKey;
    const Uint32 heldSince = mHeldSince;
    if (mHasBufferedInput)
    {
        mHasBufferedInput = false;
        Input(mBufferedInput);
        mHeldKey = heldKey;
        mHeldSince = heldSince;
        return;
    }

    const DIRECTION dir = keyDirection(mHeldKey);
    if (dir == NO_DIRECTION || SDL_GetTicks() - mHeldSince < HOLD_REPEAT_MS || player.isSleeping() || player.isStunned())
    {
        return;
    }
    // 歩き続けた勢いで攻撃したり、進めないのにターンだけ減ったりしないよう、敵と壁の手前で止まる
    player.setDir(dir);
    const Ivec2 front = player.getFrontDataPos();
    const Ivec2 here = player.getDataPos();
    const bool outside = front.x < 0 || front.y < 0 || front.x >= FLOOR_W || front.y >= FLOOR_H;
    const CELL_TYPE next = outside ? NONE : floor[front.y][front.x];
    if ((next != FLOOR && next != AISLE && next != STEP) || whichEnemy(front) != nullptr)
    {
        return;
    }
    if (here == mWalkFrom)
    {
        mHeldKey = SDLK_UNKNOWN; // 踏み出したのに進めなかった。押し直すまで歩かない
        return;
    }
    SDL_Event walk{};
    walk.type = SDL_KEYDOWN;
    walk.key.keysym.sym = mHeldKey;
    Input(walk);
    mHeldKey = heldKey;
    mHeldSince = heldSince;
    mWalkFrom = here;
}

bool Dungeon::holdOutcome()
{
    if (!Renderer3D::Active() || !mView.hasFloor())
    {
        return false;
    }
    if (mOutcomeTimer < 0.0f)
    {
        mOutcomeTimer = OUTCOME_SECONDS;
    }
    if (!mView.isBusy())
    {
        mOutcomeTimer = std::max(0.0f, mOutcomeTimer - 1.0f / FPS);
    }
    return mOutcomeTimer > 0.0f;
}

bool Dungeon::Frame3D(float _time, float _dt)
{
    const bool playing = gNowScene == DUNGEON_AREA_DIVIDE || gNowScene == DUNGEON_RRA;
    if (!mView.hasFloor() && playing && in_dungeon && !go_next_floor)
    {
        loadView(); // 2D表示から切り替えたとき
    }
    if (playing && go_next_floor && mView.hasFloor() && !mView.isBusy())
    {
        mDescend = std::min(1.0f, mDescend + _dt / DESCEND_SECONDS);
    }
    mView.setDescend(playing ? mDescend : 0.0f);
    mView.frame(_time, _dt);
    return true;
}

void Dungeon::Output()
{
    if (!in_dungeon || go_next_floor)
        return;

    if (Renderer3D::Active())
    {
        const DungeonHud::State state{
            player,
            mPartners,
            mMission,
            log.getTexts(),
            floor_num,
            mCollectedCoins,
            mItemInventory.getUsedCapacity(),
            mItemInventory.getCapacity(),
            mMapOpen
        };
        mHud.render(gRenderer, state, mView);
        mItemMenu.render(gRenderer, mItemInventory);
        mEffectSystem.RenderOverlay(gRenderer, true);
        return;
    }

    SDL_Rect renderCamera = camera;
    const Ivec2 shakeOffset = mEffectSystem.GetShakeOffset();
    renderCamera.x += shakeOffset.x;
    renderCamera.y += shakeOffset.y;

    for (const auto& tile : tileSet)
        tile.render(renderCamera);

    // 発見済みワナの描画（P8）
    mTrapSystem.Render(gRenderer, renderCamera);

    player.render(renderCamera);

    for (auto& partner : mPartners)
    {
        partner.render(renderCamera);
    }

    for (auto &e : enemies)
        e.render(renderCamera);

    const Uint32 animTicks = SDL_GetTicks();

    // アイテムの描画（P0-4 / P4: 柔らかい光輪と控えめな上下浮遊）
    for (auto &item : mItems)
    {
        const int ix = item.getPos().x * TILE_W - renderCamera.x + TILE_W / 2;
        const int iy = item.getPos().y * TILE_H - renderCamera.y + TILE_H / 2;
        if (ix >= -TILE_W && ix <= SCREEN_WIDTH + TILE_W && iy >= -TILE_H && iy <= SCREEN_HEIGHT + TILE_H)
        {
            const SDL_Color col = item.getColor();
            const double pulse = 0.55 + 0.45 * std::sin(animTicks * 0.005 + item.getPos().x * 1.3 + item.getPos().y * 0.7);
            const Uint8 glowAlpha = static_cast<Uint8>(70.0 * pulse);
            const int glowR = 24 + static_cast<int>(pulse * 6.0);

            SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_ADD);
            SDL_SetRenderDrawColor(gRenderer, col.r, col.g, col.b, glowAlpha);
            SDL_Rect glowRect = {ix - glowR, iy - glowR / 2 + 12, glowR * 2, glowR};
            SDL_RenderFillRect(gRenderer, &glowRect);
            SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_NONE);

            renderTileText(gRenderer, gFontN, item.getIcon(), item.getPos(), renderCamera, col);
        }
    }

    // 救助対象の描画（P0-3: 脈打つ黄金の救助ビーコン演出）
    for (auto &target : mRescueTargets)
    {
        if (target.isRescued())
            continue;
        const int tx = target.getPos().x * TILE_W - renderCamera.x + TILE_W / 2;
        const int ty = target.getPos().y * TILE_H - renderCamera.y + TILE_H / 2;
        const double wave = 0.5 + 0.5 * std::sin(animTicks * 0.006);
        const int beaconSize = 36 + static_cast<int>(wave * 18.0);
        const Uint8 beaconAlpha = static_cast<Uint8>(65.0 + wave * 65.0);

        SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_ADD);
        SDL_SetRenderDrawColor(gRenderer, 255, 220, 70, beaconAlpha);
        SDL_Rect beaconRect = {tx - beaconSize / 2, ty - beaconSize / 2, beaconSize, beaconSize};
        SDL_RenderDrawRect(gRenderer, &beaconRect);
        SDL_Rect beaconInner = {tx - beaconSize / 2 + 4, ty - beaconSize / 2 + 4, beaconSize - 8, beaconSize - 8};
        SDL_SetRenderDrawColor(gRenderer, 255, 240, 140, static_cast<Uint8>(beaconAlpha * 0.45));
        SDL_RenderFillRect(gRenderer, &beaconInner);
        SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_NONE);

        SDL_Color markColor = {255, 225, 60, 255};
        SDL_Color nameColor = {255, 255, 255, 255};
        renderTileText(gRenderer, gFontB ? gFontB : gFontN, "!", target.getPos(), renderCamera, markColor);
        renderTileText(gRenderer, gFontN, target.getName(), target.getPos().down(), renderCamera, nameColor);
    }

    // ワールド空間の視覚エフェクト（ヒットフラッシュ・気絶・浮遊ダメージ）
    mEffectSystem.RenderWorld(gRenderer, renderCamera);

    // HUD背景バー（半透明の黒で視認性を向上）
    SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(gRenderer, 0, 0, 0, 160);
    SDL_Rect hudBg = {0, 0, SCREEN_WIDTH, 78};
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

    const int remainingTurns = std::max(0, mMission.getRemainingTurns());
    const std::string turnText = (nowTurn == PLAYER) ? "自ターン" : "敵ターン";

    int x = 12;
    const int y = 6;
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

    // 5. 所持品 (e.g. "もちもの: 3/20", 白色)
    x += renderHudText(gRenderer, gFontN, "もちもの: " + std::to_string(mItemInventory.getUsedCapacity()) + "/" + std::to_string(mItemInventory.getCapacity()), x, y, itemColor) + spacing;

    // 6. ターン表示 (e.g. "自ターン" / "敵ターン")
    x += renderHudText(gRenderer, gFontN, turnText, x, y, turnIndicatorColor) + spacing;

    // おなか・状態異常（2行目コンパクト表示: P8）
    const int statusY = 32;
    int statusX = 12;
    const int belly = player.getBelly();
    SDL_Color bellyColor = {255, 255, 255, 255};
    if (belly <= HUNGER_WARNING_CRITICAL)
    {
        bellyColor = {255, 70, 70, 255};
    }
    else if (belly <= HUNGER_WARNING_LOW)
    {
        bellyColor = {255, 200, 70, 255};
    }
    statusX += renderHudText(gRenderer, gFontN, "おなか: " + std::to_string(belly) + "/" + std::to_string(player.getMaxBelly()), statusX, statusY, bellyColor) + 18;
    if (player.isPoisoned())
    {
        statusX += renderHudText(gRenderer, gFontN, "[どく(" + std::to_string(player.getPoisonTurns()) + ")]", statusX, statusY, {215, 110, 255, 255}) + 10;
    }
    if (player.isSleeping())
    {
        statusX += renderHudText(gRenderer, gFontN, "[ねむり(" + std::to_string(player.getSleepTurns()) + ")]", statusX, statusY, {110, 200, 255, 255}) + 10;
    }
    if (player.isStunned())
    {
        statusX += renderHudText(gRenderer, gFontN, "[しびれ(" + std::to_string(player.getStunnedTurns()) + ")]", statusX, statusY, {255, 230, 80, 255}) + 10;
    }
    if (player.isSpeedBoosted())
    {
        statusX += renderHudText(gRenderer, gFontN, "[ばいそく(" + std::to_string(player.getSpeedBoostTurns()) + ")]", statusX, statusY, {130, 255, 180, 255}) + 10;
    }
    if (mCollectedCoins > 0)
    {
        statusX += renderHudText(gRenderer, gFontN, "ポケ: " + std::to_string(mCollectedCoins), statusX, statusY, {255, 215, 0, 255}) + 10;
    }

    // 操作ガイド（3行目）
    renderHudText(gRenderer, gFontN, "[WASD]移動  [1-4]わざ  [F]さがす  [Space]待機  [I]アイテム", 12, 56, subColor);

    mPartyHud.render(gRenderer, player, mPartners);
    mSkillHud.render(gRenderer, player);
    log.render(gRenderer);

    // アイテム選択メニュー（P4-3: モーダルなのでHUD群より前面に描画）
    mItemMenu.render(gRenderer, mItemInventory);

    // 階層遷移フェードなどのスクリーンオーバーレイ
    mEffectSystem.RenderOverlay(gRenderer);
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
        MetaSession::Instance().recordVictory(mMission, mMission.getFloorCount(), mItemInventory, mCollectedCoins, mPendingRecruits);
        gLastResult = "救助 " + std::to_string(mMission.getRescuedCount()) + " / " + std::to_string(mMission.getTurnCount()) + " ターン";
        quit();
        gNowScene = SCENE::CONGRATULATIONS;
        return;
    }

    log.reset();

    mEventBus.Publish(FloorTransitionEvent{floor_num, floor_num == mMission.getFloorCount()});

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
    player.resetFloorAbilityState();
    player.clearStatusConditions();

    // P2: 生存パートナーをリーダーの近くに配置
    placePartnersNearLeader(data_pos);

    // P3-4: 階層移動時の「さいせいりょく」発動
    if (floor_num > 1)
    {
        AbilitySystem::TriggerRegenerator(player, &mEventBus);
        for (auto& partner : mPartners)
        {
            AbilitySystem::TriggerRegenerator(partner, &mEventBus);
        }
    }

    // 敵の初期化（P0-5: 階層ごとの構成）
    spawnFloorEnemies();

    // 救助対象・アイテムのスポーン（P0-3/P0-4）
    spawnRescueTargets();
    spawnItems();

    // P8: ワナ・モンスターハウス・隠しアイテムの初期化
    initFloorGimmicks(data_pos);

    mItemMenu.close();
}

void Dungeon::quit()
{
    in_dungeon = true;
    go_next_floor = true;
    floor_num = 0;
    player.reset();
    mPartners.clear();
    mPendingRecruits.clear();
    enemies.clear();
    mTurnSystem.Reset();
    mMission.reset();
    mTrapSystem.Clear();
    mHiddenItemSystem.Clear();
    mMonsterHouse.Reset();
    mHungerSystem.Reset();
    mItemInventory.clear();
    mItemMenu.close();
    mCollectedCoins = 0;
    mTurnWarningShown = false;
}

int Dungeon::isOtherPos(Ivec2 _data_pos)
{
    int sameNum = -1;
    if (player.getDataPos() == _data_pos)
        sameNum++;
    for (const auto& partner : mPartners)
    {
        if (partner.getState() == DEAD)
            continue;
        if (partner.getDataPos() == _data_pos)
            sameNum++;
    }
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
    mItems = ItemSystem::GenerateFloorItems(floor_num, [this]() {
        return getRandomDataPos();
    });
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
            mEventBus.Publish(RescueEvent{
                target.getName(),
                mMission.getRescuedCount(),
                mMission.getRescueTarget(),
                target.getPos().x,
                target.getPos().y
            });
            RecruitmentSystem::TryQueueRecruitOnRescue(
                target.getName(),
                MetaSession::Instance().getProfile().getRoster().size(),
                mPendingRecruits,
                &mEventBus
            );
            return;
        }
    }
}

void Dungeon::pickUpItem()
{
    ItemSystem::PickUpAt(player.getDataPos(), mItems, mItemInventory, mCollectedCoins, &mEventBus);
}

std::vector<Room> Dungeon::collectFloorRooms() const
{
    std::vector<Room> rooms;
    if (!dungeonGenerator)
    {
        return rooms;
    }
    const int count = dungeonGenerator->roomCount();
    rooms.reserve(count);
    for (int i = 0; i < count; ++i)
    {
        rooms.push_back(dungeonGenerator->roomAt(i));
    }
    return rooms;
}

bool Dungeon::useItem(ITEM_TYPE _type)
{
    const std::vector<Room> rooms = collectFloorRooms();
    ItemUseContext ctx{
        player,
        enemies,
        floor,
        rooms,
        mItems,
        mItemInventory,
        &mEventBus,
        floor_num,
        mMission.getFloorCount(),
        [this]() { return getRandomDataPos(); },
        [this](int _amt) { return mHungerSystem.RestoreBelly(player, _amt, nullptr); }
    };
    const ItemUseResult res = ItemSystem::UseItem(_type, ctx);
    if (res.checkFloorPickups)
    {
        mLastPlayerPos = player.getDataPos();
        player.setCamera(camera);
        rescueTarget();
        pickUpItem();
    }
    if (res.advanceFloor)
    {
        go_next_floor = true;
    }
    if (res.escapeDungeon)
    {
        MetaSession::Instance().recordEscape(mItemInventory, mCollectedCoins);
        quit();
        gNowScene = SCENE::HOME;
    }
    return res.consumedTurn;
}

void Dungeon::onActionComplete()
{
    // プレイヤーの1アクションが完了したときの処理（P0-2/P0-3/P0-4）
    // ターン数はコマンドの実行時（眠り・しびれは Input）に数えているので、ここでは進めない
    rescueTarget();
    pickUpItem();
}

void Dungeon::useItemFromMenu(ITEM_TYPE _type)
{
    mItemMenu.close();
    // アイテム使用に成功した場合のみ1ターン消費して敵のターンへ（P4-3）
    if (useItem(_type))
    {
        if (!in_dungeon || gNowScene == SCENE::HOME)
        {
            return;
        }
        if (go_next_floor)
        {
            mTurnSystem.StartPlayerTurn();
            return;
        }
        mMission.advanceTurn();
        mTurnSystem.OnPlayerActionStarted();
    }
}

void Dungeon::dropItemFromMenu(ITEM_TYPE _type)
{
    if (ItemSystem::DropItem(_type, mItemInventory, mItems, player.getDataPos(), &mEventBus))
    {
        mItemMenu.close();
        mMission.advanceTurn();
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
    return PartnerAIController::IsPartyDefeated(player) || checkTurnLimit();
}

void Dungeon::placePartnersNearLeader(const Ivec2& _leaderPos)
{
    // 配置前に一時的にマップ外へ退避して相互判定をクリーンにする
    for (auto& partner : mPartners)
    {
        if (partner.getState() != DEAD)
        {
            partner.setDataPos(Ivec2(-10, -10));
        }
    }

    for (auto& partner : mPartners)
    {
        if (partner.getState() == DEAD)
        {
            continue;
        }
        partner.resetForNewFloor();

        bool placed = false;
        for (int radius = 1; radius <= 4 && !placed; ++radius)
        {
            for (int dy = -radius; dy <= radius && !placed; ++dy)
            {
                for (int dx = -radius; dx <= radius && !placed; ++dx)
                {
                    if (std::abs(dx) + std::abs(dy) != radius)
                    {
                        continue;
                    }
                    const Ivec2 candidate(_leaderPos.x + dx, _leaderPos.y + dy);
                    if (canGetOn(candidate) && floor[candidate.y][candidate.x] != STEP)
                    {
                        partner.setDataPos(candidate);
                        placed = true;
                    }
                }
            }
        }
        if (!placed)
        {
            partner.setDataPos(getRandomDataPos());
        }
    }
}

// ===== P8: ダンジョンギミック処理 =====

void Dungeon::restoreBelly(int _amount)
{
    mHungerSystem.RestoreBelly(player, _amount, &mEventBus);
}

void Dungeon::initFloorGimmicks(const Ivec2& _playerStartPos)
{
    mLastPlayerPos = _playerStartPos;
    mNextEnemyId = static_cast<int>(enemies.size());

    std::vector<Ivec2> forbidden;
    forbidden.push_back(_playerStartPos);
    for (const auto& target : mRescueTargets)
    {
        forbidden.push_back(target.getPos());
    }
    for (const auto& item : mItems)
    {
        forbidden.push_back(item.getPos());
    }

    auto getFloorCandidate = [this]() -> Ivec2 {
        return dungeonGenerator ? dungeonGenerator->randomFloorDataPos() : Ivec2(0, 0);
    };

    mHiddenItemSystem.InitFloor(floor_num, floor, forbidden, getFloorCandidate);
    for (const auto& hidden : mHiddenItemSystem.GetHiddenItems())
    {
        forbidden.push_back(hidden.pos);
    }

    mTrapSystem.InitFloor(floor_num, floor, forbidden, getFloorCandidate);

    if (dungeonGenerator)
    {
        mMonsterHouse.InitFloor(floor_num, *dungeonGenerator, _playerStartPos);
    }
    else
    {
        mMonsterHouse.Reset();
    }
}

void Dungeon::onPlayerActionResolved()
{
    const Ivec2 currentPos = player.getDataPos();
    if (currentPos == mLastPlayerPos)
    {
        return;
    }

    mLastPlayerPos = currentPos;
    rescueTarget();
    pickUpItem();

    auto findWarpTile = [this]() -> Ivec2 {
        return getRandomDataPos();
    };
    auto isFreeForSpawn = [this](Ivec2 _pos) -> bool {
        return canGetOn(_pos);
    };
    auto spawnEnemyAt = [this](Ivec2 _pos) {
        spawnGimmickEnemyAt(_pos);
    };

    mTrapSystem.OnPlayerSteppedOn(
        currentPos,
        player,
        enemies,
        floor,
        findWarpTile,
        isFreeForSpawn,
        spawnEnemyAt,
        &mEventBus
    );

    if (player.getDataPos() != currentPos)
    {
        mLastPlayerPos = player.getDataPos();
        player.setCamera(camera);
        rescueTarget();
        pickUpItem();
    }

    mMonsterHouse.CheckAndTrigger(
        mLastPlayerPos,
        floor,
        [this](Ivec2 _pos) { return !canGetOn(_pos); },
        spawnEnemyAt,
        &mEventBus
    );
}

void Dungeon::onTurnCompleted()
{
    mLastPlayerPos = player.getDataPos();
    mTrapSystem.TickStatus(player, &mEventBus);
    mHungerSystem.OnTurnEnd(player, &mEventBus);
}

void Dungeon::revealAdjacentGimmicks(int _chancePercent)
{
    const Ivec2 pos = player.getDataPos();
    mTrapSystem.TryRevealAdjacent(pos, _chancePercent, &mEventBus);
    mHiddenItemSystem.TryRevealAdjacent(
        pos,
        _chancePercent,
        [this](ITEM_TYPE _type, Ivec2 _itemPos) {
            mItems.push_back(Item(_type, _itemPos, ItemSystem::RollItemAmount(_type)));
        },
        &mEventBus
    );
}

void Dungeon::spawnGimmickEnemyAt(Ivec2 _pos)
{
    if (!canGetOn(_pos))
    {
        return;
    }
    ENEMY_TYPE type = getFloorEnemyType(floor_num);
    Enemy e = EnemyFactory::create(type, mNextEnemyId++, enemy_sprite_clips, _pos);
    e.isMoved = false;
    enemies.push_back(e);
}
