#include "Scene/4_Dungeon.h"
#include <algorithm>
#include <cmath>
#include "Core/AudioSystem.h"
#include "Gameplay/Commands/PlayerCommands.h"
#include "Gameplay/Commands/UseSkillCommand.h"
#include "Gameplay/Party/RecruitmentSystem.h"
#include "Gameplay/Systems/CombatSystem.h"
#include "Meta/MetaSession.h"
#include "Render3D/Effects3D.h"
#include "Render3D/Renderer3D.h"
#include "UI/TextCache.h"

extern SDL_Renderer *gRenderer;
extern TTF_Font *gFontN;
extern TTF_Font *gFontB;
extern SCENE gNowScene;
extern std::string gDefeatReason;
extern std::string gLastResult;

extern std::mt19937 random_engine;
extern std::uniform_int_distribution<int> random_num;

namespace
{
int renderHudText(SDL_Renderer *_renderer, TTF_Font *_font, const std::string &_text, int _x, int _y, SDL_Color _color)
{
    // 2D表示の上の帯は、桁が増えてもはみ出さないよう小さめの字でそろえる
    return TextCache::Instance().draw(_renderer, _text, _x, _y, _color, 14, _font == gFontB);
}

/// @brief 指定したデータ系座標のタイル中心にテキストを描画する
void renderTileText(SDL_Renderer *renderer, TTF_Font *font, const std::string &text, Ivec2 dataPos, SDL_Rect camera, SDL_Color color)
{
    TextCache& cache = TextCache::Instance();
    const SDL_Point size = cache.stampSize(renderer, font, text);
    const int x = dataPos.x * TILE_W - camera.x + (TILE_W - size.x) / 2;
    const int y = dataPos.y * TILE_H - camera.y + (TILE_H - size.y) / 2;
    // 床の色や模様に埋もれないよう、暗い縁を付ける
    for (const auto& o : {Ivec2(-2, 0), Ivec2(2, 0), Ivec2(0, -2), Ivec2(0, 2), Ivec2(-1, -1), Ivec2(1, -1), Ivec2(-1, 1), Ivec2(1, 1)})
    {
        cache.stamp(renderer, font, text, x + o.x, y + o.y, {0, 0, 0, 255});
    }
    cache.stamp(renderer, font, text, x, y, color);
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

/// @brief 単体では何もしないキー（押しただけでターンが進まないようにする）
bool isModifierKey(SDL_Keycode _key)
{
    switch (_key)
    {
    case SDLK_LSHIFT: case SDLK_RSHIFT:
    case SDLK_LCTRL: case SDLK_RCTRL:
    case SDLK_LALT: case SDLK_RALT:
    case SDLK_LGUI: case SDLK_RGUI:
        return true;
    default:
        return false;
    }
}

constexpr int BOSS_MUSIC_TILES = 8;         // 主にこれだけ近づいたら、戦いの曲に変える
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

    // 演出・音響システムがイベントバスを購読
    mEffectSystem.SubscribeTo(mEventBus);
    mView.SubscribeTo(mEventBus);
    // 音は 3D表示が決めた「見える時刻」に合わせるので、mView のあとに購読する
    AudioSystem::Instance().SubscribeTo(mEventBus);
    AudioSystem::Instance().SetCue([this]() { return mView.cue(); });
    // 油の残量回復イベントを購読
    mLampOilSystem.SubscribeTo(mEventBus, player);
    // 敵撃破時の道具ドロップを購読
    mEventBus.Subscribe<EnemyDefeatedEvent>([this](const EnemyDefeatedEvent& evt)
    {
        ItemSystem::TryDropEnemyItem(floor_num, Ivec2(evt.tileX, evt.tileY), mItems, evt.enemyName, &mEventBus, mFlames.level(FLAME_GLEAN) * FLAME_GLEAN_PERCENT);
        onShadowDefeated(evt);
        MetaSession::Instance().noteEnemyDefeated(evt.type);
        if (Enemy::IsBossType(evt.type))
        {
            mMission.markBossDefeated();
        }
    });
    // ことづての進み具合を数える
    mEventBus.Subscribe<TrapTriggeredEvent>([this](const TrapTriggeredEvent&) { mErrand.note(ERRAND_CAREFUL); });
    mEventBus.Subscribe<PartnerFaintedEvent>([this](const PartnerFaintedEvent&) { mErrand.note(ERRAND_TOGETHER); });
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
}

Dungeon::~Dungeon()
{
    AudioSystem::Instance().SetCue(nullptr);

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
}

void Dungeon::OnEnter()
{
    in_dungeon = true;
    mMission = MetaSession::Instance().getSelectedMission();
    mMission.reset();
    MetaSession::Instance().applyProfileToPlayer(player);
    mPartners = MetaSession::Instance().createActivePartners();
    mPendingRecruits.clear();
    MetaSession::Instance().loadStorageToInventory(mItemInventory);
    mCollectedCoins = 0;
    mErrand = MetaSession::Instance().getErrand();
    mItemMenu.close();
    mSkillGuide.close();
    mFaceOnly = false;
    mBossFight = false;
    mTurnWarningShown = false;
    mEffectSystem.Reset();
    mLampOilSystem.Reset();
    mView.reset();
    mMapOpen = false;
    mDescend = 0.0f;
    mOutcomeTimer = -1.0f;
    mHeldKey = SDLK_UNKNOWN;
    mMenuKey = SDLK_UNKNOWN;
    mHasBufferedInput = false;
}

void Dungeon::OnExit()
{
    mEffectSystem.Reset();
    mView.reset();
    mFloorWorld.reset();
}

void Dungeon::Input(SDL_Event event)
{
    const bool use3D = Renderer3D::Active();
    const SDL_Keycode pressedKey = event.key.keysym.sym;
    if (event.type == SDL_KEYDOWN || event.type == SDL_KEYUP)
    {
        mFaceOnly = (event.key.keysym.mod & KMOD_SHIFT) != 0;
    }
    if (isModifierKey(pressedKey))
    {
        return;
    }
    // 画面を閉じたキーを押し続けてもターンが進まないように、画面で押したキーは離すまで使わない
    const bool menuOpen = mItemMenu.isOpen() || mSkillGuide.isOpen() || mChoice.isOpen();
    if (event.type == SDL_KEYDOWN && menuOpen)
    {
        mMenuKey = pressedKey;
    }
    else if (event.type == SDL_KEYDOWN && event.key.repeat != 0 && pressedKey == mMenuKey)
    {
        return;
    }
    else if (event.type == SDL_KEYUP && pressedKey == mMenuKey)
    {
        mMenuKey = SDLK_UNKNOWN;
    }
    if (event.type == SDL_KEYDOWN && event.key.repeat == 0 && keyDirection(pressedKey) != NO_DIRECTION && !mFaceOnly && !menuOpen)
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

    // もらい火や、寄り道の場所での選択
    if (mChoice.isOpen())
    {
        const int picked = mChoice.handleInput(event);
        if (picked >= 0)
        {
            resolveChoice(picked);
        }
        else if (picked == ChoiceMenu::CANCEL)
        {
            mChoiceKind = ChoiceKind::NONE;
            mPendingSite = -1; // もう一度踏み入れるまで、開きなおさない
        }
        return;
    }

    // 道具選択メニュー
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

    // 灯技の確認（開いているあいだはターンが進まない）
    if (mSkillGuide.isOpen())
    {
        const SkillGuide::Result result = mSkillGuide.handleInput(event, player);
        if (result.action == SkillGuide::Action::TURN)
        {
            turnInPlace(result.dir);
        }
        else if (result.action == SkillGuide::Action::USE)
        {
            SDL_Event use{};
            use.type = SDL_KEYDOWN;
            use.key.keysym.sym = SDLK_1 + mSkillGuide.getSlot();
            Input(use);
        }
        return;
    }

    if (use3D && event.type == SDL_KEYDOWN)
    {
        if (pressedKey == SDLK_m)
        {
            mMapOpen = !mMapOpen;
            AudioSystem::Instance().Play(mMapOpen ? "ui_open" : "ui_cancel");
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

    // ターンを使わない操作
    if (mFaceOnly && keyDirection(pressedKey) != NO_DIRECTION)
    {
        turnInPlace(keyDirection(pressedKey));
        return;
    }
    if (pressedKey == SDLK_k)
    {
        if (event.key.repeat == 0)
        {
            mMapOpen = false;
            mSkillGuide.open(player);
        }
        return;
    }

    if (player.consumeSleep())
    {
        AudioSystem::Instance().Play("sleep_turn");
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
        if (event.key.repeat != 0)
        {
            return;
        }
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
                AudioSystem::Instance().Play("turn");
                revealAdjacentGimmicks(SEARCH_REVEAL_CHANCE_PERCENT);
            }
            else if (event.key.keysym.sym == SDLK_SPACE)
            {
                revealAdjacentGimmicks(WAIT_REVEAL_CHANCE_PERCENT);
            }
            mTurnSystem.OnPlayerActionStarted();
            onActionComplete();
        }
        else
        {
            AudioSystem::Instance().Play("ui_denied"); // まだ使えない灯技
        }
    }
}

void Dungeon::turnInPlace(DIRECTION _dir)
{
    if (_dir == player.getDir() || player.isSleeping() || player.isStunned())
    {
        return;
    }
    player.setDir(_dir);
    AudioSystem::Instance().Play("turn");
}

std::vector<DungeonView3D::Mark> Dungeon::aimedMarks() const
{
    std::vector<Ivec2> tiles;
    if (mSkillGuide.isOpen())
    {
        const SkillData& skill = SkillDatabase::Get(player.getSkillSlot(mSkillGuide.getSlot()));
        tiles = SkillSystem::ReachedTiles(skill, player.getDataPos(), player.getDir(), enemies, floor);
        if (skill.shape == SkillShape::PARTY_HEAL)
        {
            for (const Partner& partner : mPartners)
            {
                if (partner.getState() != DEAD) { tiles.push_back(partner.getDataPos()); }
            }
        }
    }
    else if (mFaceOnly)
    {
        const Ivec2 front = player.getDataPos() + SkillSystem::DirectionOffset(player.getDir());
        if (SkillSystem::IsWalkableTile(floor, front)) { tiles.push_back(front); }
    }

    std::vector<DungeonView3D::Mark> marks;
    for (const Ivec2& tile : tiles)
    {
        const bool hit = std::any_of(enemies.begin(), enemies.end(), [&](const Enemy& e) { return e.getState() != DEAD && e.getDataPos() == tile; });
        marks.push_back({tile, hit});
    }
    return marks;
}

Vec3 Dungeon::aimedColor() const
{
    return mSkillGuide.isOpen() ? Effects3D::skillColor(player.getSkillSlot(mSkillGuide.getSlot())) : Vec3(1.0f, 0.82f, 0.42f);
}

int Dungeon::countAimedFoes() const
{
    const std::vector<DungeonView3D::Mark> marks = aimedMarks();
    return static_cast<int>(std::count_if(marks.begin(), marks.end(), [](const DungeonView3D::Mark& m) { return m.hit; }));
}

void Dungeon::updateMusic()
{
    const Enemy* boss = nullptr;
    for (const Enemy& e : enemies)
    {
        if (e.isBoss() && e.getState() != DEAD) { boss = &e; }
    }
    if (boss == nullptr)
    {
        mBossFight = false;
    }
    else if (!mBossFight)
    {
        const Ivec2 at = player.getDataPos(), to = boss->getDataPos();
        mBossFight = std::max(std::abs(to.x - at.x), std::abs(to.y - at.y)) <= BOSS_MUSIC_TILES;
        if (mBossFight) { AudioSystem::Instance().PlayAt("boss_appear", to.x, to.y); }
    }
    AudioSystem::Instance().PlayMusic(
        !mBossFight ? AudioSystem::RealmSong(mMission.getRealmForFloor(floor_num)) : boss->getEnemyType() == BOSS_YONAKA ? "yonaka" : "boss");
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
    AudioSystem::Instance().SetListener(player.getDataPos());

    const bool use3D = Renderer3D::Active();
    if (go_next_floor)
    {
        // 階段まで歩き、降りきってから次のフロアを作る
        if (use3D && mView.hasFloor() && mDescend < 1.0f)
        {
            return;
        }
        mDescend = 0.0f;
        if (!use3D && floor_num > 0)
        {
            AudioSystem::Instance().Play("stairs");
        }
        InitDungeon();
        if (use3D && in_dungeon && !go_next_floor)
        {
            loadView();
        }
        return;
    }

    player.setCamera(camera);
    openPendingChoice();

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
        AudioSystem::Instance().Play("warn");
    }

    // 勝利判定: 迷い子を全員見つけ、主がいれば倒した
    if (checkVictory())
    {
        if (mOutcomeTimer < 0.0f)
        {
            AudioSystem::Instance().FadeOutMusic(1400);
        }
        if (holdOutcome())
        {
            return;
        }
        log.addText("迷い子は みんな見つかった！ 宿へ帰ろう！");
        finishErrand();
        MetaSession::Instance().recordVictory(mMission, floor_num, mItemInventory, mCollectedCoins, mPendingRecruits);
        gLastResult = "見つけた迷い子 " + std::to_string(mMission.getRescuedCount()) + " / " + std::to_string(mMission.getTurnCount()) + " ターン";
        quit();
        gNowScene = SCENE::CONGRATULATIONS;
        return;
    }

    // 命の火種による自動復活判定
    if ((player.getState() == DEAD || player.getNowHP() <= 0) &&
        ItemSystem::TryConsumeLifeEmber(player, mItemInventory, &mEventBus))
    {
        AudioSystem::Instance().Play("revive", mView.cue() + 0.3f);
        if (mTurnSystem.GetPhase() == TurnPhase::GAME_OVER)
        {
            mTurnSystem.StartPlayerTurn();
        }
    }

    // 敗北判定: 全滅またはターン制限超過
    if (checkDefeat() || mTurnSystem.GetPhase() == TurnPhase::GAME_OVER)
    {
        if (mOutcomeTimer < 0.0f)
        {
            AudioSystem::Instance().FadeOutMusic(900);
            AudioSystem::Instance().Play("hero_down", mView.cue() + 0.1f);
        }
        if (holdOutcome())
        {
            return;
        }
        gDefeatReason = (player.getState() == DEAD) ? "目の前が暗くなった..." : "帰り火が消えてしまった... 迷い子を見つけきれなかった...";
        log.addText(gDefeatReason);
        MetaSession::Instance().recordDefeat(mMission, floor_num, gDefeatReason);
        quit();
        gNowScene = SCENE::GAME_OVER;
        return;
    }

    updateMusic();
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

    // 最下階では、迷い子を残したまま先へは進めない
    const bool lostOnesLeft = !mMission.isEndless() && floor_num >= mMission.getFloorCount()
        && mMission.getRescuedCount() < mMission.getRescueTarget();
    mTurnSystem.SetStairsLock(lostOnesLeft ? "迷い子が まだ この階で 待っている！" : "");

    const TurnPhase prevPhase = mTurnSystem.GetPhase();

    mTurnSystem.Update(
        player,
        enemies,
        tileSet,
        floor,
        getRandomGoal,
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
    return {floor, player, mPartners, enemies, mItems, mRescueTargets, mTrapSystem.GetTraps(), mWaySites, mWayLamps};
}

DungeonPlan Dungeon::floorPlan() const
{
    DungeonPlan plan;
    plan.theme = dungeon3d::themeForRealm(mMission.getRealmForFloor(floor_num));
    plan.seed = mFloorSeed;
    for (int y = 0; y < FLOOR_H; ++y)
    {
        for (int x = 0; x < FLOOR_W; ++x)
        {
            plan.cell[y][x] = static_cast<uint8_t>(floor[y][x]);
        }
    }
    for (const Room& r : collectFloorRooms())
    {
        plan.rooms.push_back({r.x, r.y, r.w, r.h});
    }
    return plan;
}

const std::shared_ptr<VoxelWorld>& Dungeon::floorWorld(const DungeonPlan& _plan)
{
    if (!mFloorWorld)
    {
        mFloorWorld = dungeon3d::build(_plan);
        dungeon3d::applyMood(mFloorWorld->atmosphere, mMood);
    }
    return mFloorWorld;
}

void Dungeon::loadView()
{
    const DungeonPlan plan = floorPlan();
    mView.loadFloor(viewSource(), plan, floorWorld(plan));
    mView.setMood(mMood);
    markKnownPlaces();
    mHud.startBanner();
    mHasBufferedInput = false;
}

void Dungeon::continueInput()
{
    if (mOutcomeTimer >= 0.0f || mView.isBusy() || mItemMenu.isOpen() || mSkillGuide.isOpen() || mChoice.isOpen() || mTurnSystem.GetPhase() != TurnPhase::PLAYER_INPUT)
    {
        return;
    }
    // ここで渡す入力は実際のキー操作ではないので、押しっぱなしの記録を元に戻す
    const SDL_Keycode heldKey = mHeldKey;
    const Uint32 heldSince = mHeldSince;
    const bool faceOnly = mFaceOnly;
    if (mHasBufferedInput)
    {
        mHasBufferedInput = false;
        Input(mBufferedInput);
        mHeldKey = heldKey;
        mHeldSince = heldSince;
        mFaceOnly = faceOnly;
        return;
    }

    const DIRECTION dir = keyDirection(mHeldKey);
    if (dir == NO_DIRECTION || mFaceOnly || SDL_GetTicks() - mHeldSince < HOLD_REPEAT_MS || player.isSleeping() || player.isStunned())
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
        if (mDescend <= 0.0f)
        {
            AudioSystem::Instance().Play("stairs");
        }
        mDescend = std::min(1.0f, mDescend + _dt / DESCEND_SECONDS);
    }
    mView.setDescend(playing ? mDescend : 0.0f);
    mView.setMarks(aimedMarks(), aimedColor());
    mView.setInspect(mSkillGuide.isOpen());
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
            mMapOpen,
            mMood,
            mFlames,
            mErrand,
            mWayLamps
        };
        mHud.render(gRenderer, state, mView);
        mSkillGuide.render(gRenderer, player, countAimedFoes());
        mItemMenu.render(gRenderer, mItemInventory);
        mChoice.render(gRenderer);
        mEffectSystem.RenderOverlay(gRenderer, true);
        return;
    }

    SDL_Rect renderCamera = camera;
    const Ivec2 shakeOffset = mEffectSystem.GetShakeOffset();
    renderCamera.x += shakeOffset.x;
    renderCamera.y += shakeOffset.y;
    if (mSkillGuide.isOpen())
    {
        renderCamera.x -= 150; // 左の説明に、届くマスが隠れないようにする
    }

    if (!mTileMap.isLoaded())
    {
        const DungeonPlan plan = floorPlan();
        mTileMap.load(gRenderer, plan, *floorWorld(plan));
    }
    mTileMap.render(gRenderer, renderCamera);

    // 発見済みワナの描画
    mTrapSystem.Render(gRenderer, renderCamera);

    // 主が大技を溜めているあいだ、届くマスを赤く塗る
    for (const auto& e : enemies)
    {
        if (!e.isCharging() || e.getState() == DEAD)
        {
            continue;
        }
        const Ivec2 center = e.getDataPos();
        SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(gRenderer, 255, 50, 40, static_cast<Uint8>(90 + 40 * std::sin(SDL_GetTicks() * 0.009)));
        for (int y = std::max(0, center.y - CHARGE_SHAPE_REACH); y <= std::min(FLOOR_H - 1, center.y + CHARGE_SHAPE_REACH); ++y)
        {
            for (int x = std::max(0, center.x - CHARGE_SHAPE_REACH); x <= std::min(FLOOR_W - 1, center.x + CHARGE_SHAPE_REACH); ++x)
            {
                if (floor[y][x] >= FLOOR && e.chargeHits(Ivec2(x, y)))
                {
                    const SDL_Rect mark = {x * TILE_W - renderCamera.x + 4, y * TILE_H - renderCamera.y + 4, TILE_W - 8, TILE_H - 8};
                    SDL_RenderFillRect(gRenderer, &mark);
                }
            }
        }
    }

    // 向いている先や、灯技が届くマス
    const Vec3 aim = aimedColor();
    const auto channel = [](float _v) { return static_cast<Uint8>(90.0f + 165.0f * std::sqrt(clamp01(_v))); };
    for (const DungeonView3D::Mark& m : aimedMarks())
    {
        const SDL_Rect mark = {m.tile.x * TILE_W - renderCamera.x + 5, m.tile.y * TILE_H - renderCamera.y + 5, TILE_W - 10, TILE_H - 10};
        SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(gRenderer, channel(aim.x), channel(aim.y), channel(aim.z), m.hit ? 130 : 70);
        SDL_RenderFillRect(gRenderer, &mark);
        SDL_SetRenderDrawColor(gRenderer, channel(aim.x), channel(aim.y), channel(aim.z), 220);
        SDL_RenderDrawRect(gRenderer, &mark);
    }

    // 道具と迷い子の下にも影を敷く。上に立ったキャラクターを隠さないよう、先に描く
    const auto itemShade = [&](Ivec2 _tile) {
        SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(gRenderer, 8, 10, 18, 150);
        for (int dy = -28; dy <= 28; dy += 2)
        {
            const int half = static_cast<int>(34.0f * std::sqrt(1.0f - dy * dy / 900.0f)) / 2 * 2;
            const SDL_Rect row = {_tile.x * TILE_W - renderCamera.x + TILE_W / 2 - half, _tile.y * TILE_H - renderCamera.y + TILE_H / 2 + dy, half * 2, 2};
            SDL_RenderFillRect(gRenderer, &row);
        }
    };
    for (const auto& item : mItems) { itemShade(item.getPos()); }
    renderWaySites(renderCamera);
    for (const auto& target : mRescueTargets) { if (!target.isRescued()) { itemShade(target.getPos()); } }

    // 床の模様に埋もれないよう、足元に影と役の色の輪を敷く
    const auto footMark = [&](const Character& _c, FigureRole _role) {
        if (_c.getState() == DEAD)
        {
            return;
        }
        const Vec3 tone = roleColor(_role);
        const Ivec2 at = _c.getImagePos();
        const int cx = at.x - renderCamera.x + SPRITE_CHAR_WIDTH / 2, cy = at.y - renderCamera.y + SPRITE_CHAR_HEIGHT - 8;
        SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_BLEND);
        for (int dy = -18; dy <= 18; dy += 2)
        {
            const auto halfWidth = [&](float _rx, float _ry) { return std::abs(dy) >= _ry ? 0 : static_cast<int>(_rx * std::sqrt(1.0f - dy * dy / (_ry * _ry))) / 2 * 2; };
            const int outer = halfWidth(42.0f, 19.0f), inner = halfWidth(36.0f, 15.0f);
            const SDL_Rect whole = {cx - outer, cy + dy, outer * 2, 2}, hole = {cx - inner, cy + dy, inner * 2, 2};
            SDL_SetRenderDrawColor(gRenderer, channel(tone.x), channel(tone.y), channel(tone.z), 235);
            SDL_RenderFillRect(gRenderer, &whole);
            SDL_SetRenderDrawColor(gRenderer, 8, 10, 18, 190);
            SDL_RenderFillRect(gRenderer, &hole);
        }
    };
    footMark(player, FigureRole::HERO);
    for (const auto& partner : mPartners) { footMark(partner, FigureRole::PARTNER); }
    for (const auto& e : enemies) { if (!isHiddenByFog(e)) { footMark(e, FigureRole::ENEMY); } }

    player.render(renderCamera);

    for (auto& partner : mPartners)
    {
        partner.render(renderCamera);
    }

    for (auto &e : enemies)
    {
        if (!isHiddenByFog(e)) { e.render(renderCamera); }
    }
    renderEliteMarks(renderCamera);

    const Uint32 animTicks = SDL_GetTicks();

    // 道具の描画（P0-4 / P4: 柔らかい光輪と控えめな上下浮遊）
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

    // 迷い子の描画（脈打つ黄金のビーコン演出）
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

    renderFog(renderCamera);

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

    // 1. 階 (n/total format, e.g. "階: 2/5", 白色)
    x += renderHudText(gRenderer, gFontN, mMission.isEndless() ? "深さ: " + std::to_string(floor_num) + "階" : "階: " + std::to_string(floor_num) + "/" + std::to_string(mMission.getFloorCount()), x, y, floorColor) + spacing;

    // 2. HP (HP: Current/Max HP, e.g. "HP: 80/100", 通常白色・30%未満赤色)
    x += renderHudText(gRenderer, gFontN, "HP: " + std::to_string(player.getNowHP()) + "/" + std::to_string(player.getMaxHP()), x, y, hpColor) + spacing;

    // 3. 残りターン (Large, prominent display, e.g. "残りターン: 185", 黄色)
    TTF_Font *turnFont = gFontB ? gFontB : gFontN;
    x += renderHudText(gRenderer, turnFont, "残りターン: " + std::to_string(remainingTurns), x, y, turnCountColor) + spacing;

    // 4. 迷い子 (x/N format, e.g. "迷い子: 1/3", 緑色)
    x += renderHudText(gRenderer, gFontN, "迷い子: " + std::to_string(mMission.getRescuedCount()) + (mMission.isEndless() ? "人" : "/" + std::to_string(mMission.getRescueTarget())), x, y, rescueColor) + spacing;

    // 5. 所持品 (e.g. "もちもの: 3/20", 白色)
    x += renderHudText(gRenderer, gFontN, "もちもの: " + std::to_string(mItemInventory.getUsedCapacity()) + "/" + std::to_string(mItemInventory.getCapacity()), x, y, itemColor) + spacing;

    // 6. ターン表示 (e.g. "自ターン" / "敵ターン")
    x += renderHudText(gRenderer, gFontN, turnText, x, y, turnIndicatorColor) + spacing;

    // おなか・状態異常（2行目コンパクト表示: P8）
    const int statusY = 32;
    int statusX = 12;
    const int oil = player.getOil();
    SDL_Color oilColor = {255, 255, 255, 255};
    if (oil <= OIL_WARNING_CRITICAL)
    {
        oilColor = {255, 70, 70, 255};
    }
    else if (oil <= OIL_WARNING_LOW)
    {
        oilColor = {255, 200, 70, 255};
    }
    statusX += renderHudText(gRenderer, gFontN, "油: " + std::to_string(oil) + "/" + std::to_string(player.getMaxOil()), statusX, statusY, oilColor) + 18;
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
        statusX += renderHudText(gRenderer, gFontN, "[追い風(" + std::to_string(player.getSpeedBoostTurns()) + ")]", statusX, statusY, {130, 255, 180, 255}) + 10;
    }
    if (mCollectedCoins > 0)
    {
        statusX += renderHudText(gRenderer, gFontN, "ルク: " + std::to_string(mCollectedCoins), statusX, statusY, {255, 215, 0, 255}) + 10;
    }
    statusX += renderHudText(gRenderer, gFontN, NightMoods::Get(mMood).name, statusX + 8, statusY, {190, 205, 255, 255}) + 18;
    if (mErrand.isActive())
    {
        statusX += renderHudText(gRenderer, gFontN, "ことづて: " + mErrand.getProgress(mMission), statusX, statusY, {255, 222, 150, 255}) + 10;
    }
    if (!mWayLamps.empty() && mMood != MOOD_REST)
    {
        const auto lit = std::count_if(mWayLamps.begin(), mWayLamps.end(), [](const WayLamp& _lamp) { return _lamp.lit; });
        statusX += renderHudText(gRenderer, gFontN, "道灯: " + std::to_string(lit) + "/" + std::to_string(mWayLamps.size()), statusX, statusY, {255, 196, 120, 255}) + 10;
    }
    renderHudText(gRenderer, gFontN, compassText(), statusX, statusY, {150, 226, 255, 255});

    // 操作ガイド（3行目）
    renderHudText(gRenderer, gFontN, "[WASD]移動  [Shift+方向]向き  [1-4]灯技  [K]灯技の確認  [F]さがす  [Space]待機  [I]道具", 12, 56, subColor);

    mPartyHud.render(gRenderer, player, mPartners);
    mSkillHud.render(gRenderer, player);
    DungeonHud::renderFlames(gRenderer, mFlames, 86);
    log.render(gRenderer);
    mSkillGuide.render(gRenderer, player, countAimedFoes());

    // 道具選択メニュー（モーダルなのでHUD群より前面に描画）
    mItemMenu.render(gRenderer, mItemInventory);
    mChoice.render(gRenderer);

    // 階層遷移フェードなどのスクリーンオーバーレイ
    mEffectSystem.RenderOverlay(gRenderer);
}

bool Dungeon::LoadData()
{
    bool success = true;

    if (!player.mCharTexture.loadFromFile(resource_path("characters.png")))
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
        finishErrand();
        MetaSession::Instance().recordVictory(mMission, mMission.getFloorCount(), mItemInventory, mCollectedCoins, mPendingRecruits);
        gLastResult = "見つけた迷い子 " + std::to_string(mMission.getRescuedCount()) + " / " + std::to_string(mMission.getTurnCount()) + " ターン";
        quit();
        gNowScene = SCENE::CONGRATULATIONS;
        return;
    }

    log.reset();
    if (floor_num > 1)
    {
        mMission.extendTurns(mMission.getTraits().turnsPerFloor);
    }

    beginNight();
    const NightMoodInfo& mood = NightMoods::Get(mMood);
    mEventBus.Publish(FloorTransitionEvent{floor_num, floor_num == mMission.getFloorCount(), mood.name});

    if (floor_num > 1)
    {
        log.addText("次の階へ降りた！（" + std::to_string(floor_num) + (mMission.isEndless() ? "" : "/" + std::to_string(mMission.getFloorCount())) + "階）");
    }

    if (floor_num == mMission.getFloorCount())
    {
        log.addText("ついに最下層に到達した！");
    }
    if (mMood != MOOD_CALM)
    {
        log.addText(mood.name + "。" + mood.effect);
    }

    // GoF Strategy: 生成方式ファクトリ
    dungeonGenerator = DungeonGenerationStrategyFactory::create(floorLayout());
    dungeonGenerator->generate();
    dungeonGenerator->copyTo(floor);
    mFloorSeed = SDL_GetTicks() * 2654435761U + static_cast<uint32_t>(floor_num) * 977U;
    // 前の階の地形を残さない。2D表示のまま降りたあとで3D表示に戻しても、いまの階になる
    mFloorWorld.reset();
    mTileMap.reset();
    mView.reset();

    if (!setTiles())
        SDL_Log("InitDungeon: Failed to load tile set!");

    Ivec2 data_pos = getRandomDataPos();
    player.setDataPos(data_pos);
    player.isMoved = false;
    player.resetFloorAbilityState();
    player.clearStatusConditions();

    // 生存パートナーを灯守の近くに配置
    placePartnersNearLeader(data_pos);

    // 階層移動時の「灯すくい」発動
    if (floor_num > 1)
    {
        AbilitySystem::TriggerLightGleaner(player, &mEventBus);
        for (auto& partner : mPartners)
        {
            AbilitySystem::TriggerLightGleaner(partner, &mEventBus);
        }
    }

    // 敵の初期化（階層ごとの構成）
    spawnFloorEnemies();

    // 迷い子・道具のスポーン
    spawnRescueTargets();
    spawnItems();
    placeWaySites(data_pos);
    placeWayLamps(data_pos);

    // ワナ・闇だまり・隠し道具の初期化
    initFloorGimmicks(data_pos);
    settleNight();

    mItemMenu.close();
    mSkillGuide.close();
    mChoice.close();
    AudioSystem::Instance().SetGround(mMission.getRealmForFloor(floor_num));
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
    mShadowNest.Reset();
    mLampOilSystem.Reset();
    mItemInventory.clear();
    mItemMenu.close();
    mSkillGuide.close();
    mChoice.close();
    mBossFight = false;
    mCollectedCoins = 0;
    mTurnWarningShown = false;
    mMood = MOOD_CALM;
    mFlames.reset();
    mErrand = Errand();
    mWaySites.clear();
    mWayLamps.clear();
    mPendingGifts = 0;
    mPendingSite = -1;
    mLeapFrom.clear();
    mEliteSeen = false;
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
        // 死亡した敵は占有しない（死体の処理）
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

Ivec2 Dungeon::getEnemySpawnPos()
{
    const Ivec2 here = player.getDataPos();
    const std::vector<Room> rooms = collectFloorRooms();
    const auto inRoom = [](const Room& _room, Ivec2 _pos) {
        return _pos.x >= _room.x && _pos.x < _room.x + _room.w && _pos.y >= _room.y && _pos.y < _room.y + _room.h;
    };

    // 条件に合う場所がなければ、試したなかでいちばん遠い所にする
    constexpr int MAX_ATTEMPTS = 40;
    Ivec2 farthest = getRandomDataPos();
    for (int attempt = 0; attempt < MAX_ATTEMPTS; ++attempt)
    {
        const Ivec2 pos = getRandomDataPos();
        const bool sameRoom = std::any_of(rooms.begin(), rooms.end(), [&](const Room& _room) {
            return inRoom(_room, here) && inRoom(_room, pos);
        });
        if (!sameRoom && pos.manhattan(here) >= ENEMY_SPAWN_DISTANCE)
        {
            return pos;
        }
        if (pos.manhattan(here) > farthest.manhattan(here))
        {
            farthest = pos;
        }
    }
    return farthest;
}

Enemy* Dungeon::whichEnemy(Ivec2 _data_pos)
{
    for (auto &e : enemies)
    {
        // 死亡した敵は攻撃できない（安全な参照取得）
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

        if ((tileType >= 0) && (tileType < CELL_NUM))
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

    return tilesLoaded;
}

// ===== 新メソッド実装 =====

void Dungeon::spawnRescueTargets()
{
    mRescueTargets.clear();

    const int countToSpawn = mMood == MOOD_REST ? 0 : mMission.getLostOnesForFloor(floor_num);
    for (int i = 0; i < countToSpawn; i++)
    {
        // まだ宿にいない種族を優先し、もういる種族は呼び名（「雷ふくろう」など）で現れる
        const auto& meta = MetaSession::Instance();
        auto species = SPECIES_THUNDER_OWL;
        for (int attempt = 0; attempt < 3; ++attempt)
        {
            species = static_cast<PARTNER_SPECIES>(random_num(random_engine) % static_cast<int>(PARTNER_SPECIES_COUNT));
            if (!meta.isSpeciesOnRoster(species))
            {
                break;
            }
        }
        const PartnerSpeciesInfo& info = Partner::GetSpeciesInfo(species);
        const bool known = meta.isSpeciesOnRoster(species)
            || std::find(mPendingRecruits.begin(), mPendingRecruits.end(), species) != mPendingRecruits.end();
        mRescueTargets.push_back(RescueTarget(getRandomDataPos(), known ? info.kind : info.name));
    }
    if (countToSpawn > 0)
    {
        log.addText("この階のどこかに 迷い子が " + std::to_string(countToSpawn) + "人 いるようだ");
    }
}

void Dungeon::revealFloorMap()
{
    mKnowStairs = true;
    mKnowLost = true;
    mView.revealAll();
    if (mView.hasFloor())
    {
        return;
    }
    // 2D表示には地図がないので、階段の方角を伝える
    const Ivec2 at = player.getDataPos();
    for (int y = 0; y < FLOOR_H; ++y)
    {
        for (int x = 0; x < FLOOR_W; ++x)
        {
            if (floor[y][x] == STEP)
            {
                const std::string vertical = y < at.y ? "北" : (y > at.y ? "南" : "");
                const std::string horizontal = x < at.x ? "西" : (x > at.x ? "東" : "");
                log.addText("階段は ここから " + vertical + horizontal + "の方にある");
                return;
            }
        }
    }
}

void Dungeon::spawnItems()
{
    mItems = ItemSystem::GenerateFloorItems(floor_num, [this]() {
        return getRandomDataPos();
    });
    if (mMood == MOOD_REST)
    {
        mItems.resize(std::min<size_t>(mItems.size(), 2), Item(ITEM_FIREFLY_BERRY, Ivec2(0, 0)));
    }
    for (int i = 0; mMood == MOOD_TREASURE && i < MOOD_TREASURE_ITEMS; ++i)
    {
        const ITEM_TYPE type = ItemSystem::RollFloorItemType(floor_num, random_num(random_engine) % 100);
        mItems.emplace_back(type, getRandomDataPos(), ItemSystem::RollItemAmount(type));
    }
}

void Dungeon::spawnFloorEnemies()
{
    enemies.clear();
    mNextEnemyId = 0;
    mReinforceTimer = 0;

    if (mMood == MOOD_REST)
    {
        return;
    }
    const int count = mMission.getEnemyCountForFloor(floor_num);
    for (int i = 0; i < count; i++)
    {
        spawnEnemyAt(getEnemySpawnPos());
    }
    promoteShadow();

    // 主がいる階では、倒すまで階段が封じられる
    const ENEMY_TYPE bossType = mMission.getBossForFloor(floor_num);
    if (bossType != ENEMY_TYPE_NUMBER)
    {
        Enemy boss = EnemyFactory::create(bossType, mNextEnemyId++, enemy_sprite_clips, getEnemySpawnPos());
        log.addText(boss.getName() + "の 気配がする…");
        enemies.push_back(boss);
    }
}

void Dungeon::reinforceEnemies()
{
    const auto alive = std::count_if(enemies.begin(), enemies.end(), [](const Enemy& _enemy) {
        return !_enemy.isBoss() && _enemy.getState() != DEAD;
    });
    if (mMood == MOOD_REST || alive >= mMission.getEnemyCountForFloor(floor_num))
    {
        mReinforceTimer = 0;
        return;
    }
    if (++mReinforceTimer >= ENEMY_REINFORCE_INTERVAL)
    {
        mReinforceTimer = 0;
        spawnEnemyAt(getEnemySpawnPos());
    }
}

ENEMY_TYPE Dungeon::getFloorEnemyType(int _floor)
{
    // 土地にすむ影のなかから、深さと依頼の危険度に応じて選ぶ
    const auto shadows = EnemyFactory::shadowsOf(mMission.getRealmForFloor(_floor), _floor + mMission.getTraits().threat);
    return shadows[random_num(random_engine) % shadows.size()];
}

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
        // 仕様: 対象のいるマスを移動して踏むことで見つける（同一マス dist==0）
        if (dist == 0)
        {
            target.setRescued();
            mMission.addRescue();
            if (!mMission.isComplete())
            {
                ++mPendingGifts; // 見つけた迷い子が、灯を分けてくれる
            }
            log.addText(target.getName() + "を 見つけた！ (" + std::to_string(mMission.getRescuedCount()) + "/" + std::to_string(mMission.getRescueTarget()) + ")");
            mEventBus.Publish(RescueEvent{
                target.getName(),
                mMission.getRescuedCount(),
                mMission.getRescueTarget(),
                target.getPos().x,
                target.getPos().y
            });
            const PARTNER_SPECIES species = Partner::SpeciesFromName(target.getName());
            const bool known = MetaSession::Instance().isSpeciesOnRoster(species)
                || std::find(mPendingRecruits.begin(), mPendingRecruits.end(), species) != mPendingRecruits.end();
            if (!known)
            {
                RecruitmentSystem::TryQueueRecruitOnRescue(
                    target.getName(),
                    MetaSession::Instance().getProfile().getRoster().size(),
                    mPendingRecruits,
                    &mEventBus
                );
                return;
            }
            const ITEM_TYPE gift = RecruitmentSystem::PickThanksGift(random_num(random_engine));
            if (mItemInventory.add(gift))
            {
                log.addText(target.getName() + "「お礼に これを どうぞ」 " + Item::getNameForType(gift) + "を もらった！");
            }
            return;
        }
    }
}

void Dungeon::pickUpItem()
{
    const int coins = mCollectedCoins;
    ItemSystem::PickUpAt(player.getDataPos(), mItems, mItemInventory, mCollectedCoins, &mEventBus,
        player.getAbility() == ABILITY_TREASURE_NOSE ? ABILITY_TREASURE_NOSE_MULTIPLIER : 1.0);
    mErrand.note(ERRAND_COINS, mCollectedCoins - coins);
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
        mMission.isEndless() ? floor_num : mMission.getFloorCount(), // 底なしの夜では いつでも帰れる
        [this]() { return getRandomDataPos(); },
        [this](int _amt) { return mLampOilSystem.RestoreOil(player, _amt, nullptr); },
        [this]() { revealFloorMap(); },
        [this](int _amt) {
            for (auto& partner : mPartners)
            {
                if (partner.getState() != DEAD) { partner.healed(_amt); }
            }
        },
        [this](Ivec2& _dest) {
            for (const auto& target : mRescueTargets)
            {
                static const Ivec2 around[] = {Ivec2(0, 1), Ivec2(0, -1), Ivec2(1, 0), Ivec2(-1, 0)};
                for (const Ivec2& offset : around)
                {
                    if (!target.isRescued() && canGetOn(target.getPos() + offset))
                    {
                        _dest = target.getPos() + offset;
                        return true;
                    }
                }
            }
            return false;
        }
    };
    const ItemUseResult res = ItemSystem::UseItem(_type, ctx);
    if (res.consumedTurn || res.advanceFloor || res.escapeDungeon)
    {
        AudioSystem::Instance().PlayItem(_type);
    }
    else
    {
        AudioSystem::Instance().Play("ui_denied");
    }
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
        if (mMission.isEndless())
        {
            MetaSession::Instance().recordEndlessReturn(mMission, floor_num, mItemInventory, mCollectedCoins, mPendingRecruits);
        }
        else
        {
            MetaSession::Instance().recordEscape(mItemInventory, mCollectedCoins);
        }
        quit();
        gNowScene = mMission.isEndless() ? SCENE::CONGRATULATIONS : SCENE::HOME;
    }
    return res.consumedTurn;
}

void Dungeon::onActionComplete()
{
    // プレイヤーの1アクションが完了したときの処理
    // ターン数はコマンドの実行時（眠り・しびれは Input）に数えているので、ここでは進めない
    rescueTarget();
    pickUpItem();
}

void Dungeon::useItemFromMenu(ITEM_TYPE _type)
{
    mItemMenu.close();
    // 道具使用に成功した場合のみ1ターン消費して敵のターンへ
    if (useItem(_type))
    {
        mErrand.note(ERRAND_FRUGAL);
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
        AudioSystem::Instance().Play("item_drop");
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

void Dungeon::restoreOil(int _amount)
{
    mLampOilSystem.RestoreOil(player, _amount, &mEventBus);
}

void Dungeon::initFloorGimmicks(const Ivec2& _playerStartPos)
{
    mLastPlayerPos = _playerStartPos;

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
    for (const auto& site : mWaySites)
    {
        forbidden.push_back(site.pos);
    }
    for (const auto& lamp : mWayLamps)
    {
        forbidden.push_back(lamp.pos);
    }
    if (mMood == MOOD_REST)
    {
        mHiddenItemSystem.Clear();
        mTrapSystem.Clear();
        mShadowNest.Reset();
        return;
    }

    auto getFloorCandidate = [this]() -> Ivec2 {
        return dungeonGenerator ? dungeonGenerator->randomFloorDataPos() : Ivec2(0, 0);
    };

    mHiddenItemSystem.InitFloor(floor_num, floor, forbidden, getFloorCandidate);
    for (const auto& hidden : mHiddenItemSystem.GetHiddenItems())
    {
        forbidden.push_back(hidden.pos);
    }

    mTrapSystem.InitFloor(floor_num, floor, forbidden, getFloorCandidate, mMood == MOOD_TREASURE ? MOOD_TREASURE_TRAPS : 0);

    if (dungeonGenerator && mMood != MOOD_SLUMBER)
    {
        mShadowNest.InitFloor(floor_num, *dungeonGenerator, _playerStartPos);
    }
    else
    {
        mShadowNest.Reset();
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
    if (!Renderer3D::Active())
    {
        AudioSystem::Instance().PlayStep(); // 3D表示では、見た目の歩みに合わせて鳴る
    }
    rescueTarget();
    pickUpItem();

    auto findWarpTile = [this]() -> Ivec2 {
        return getRandomDataPos();
    };
    auto isFreeForSpawn = [this](Ivec2 _pos) -> bool {
        return canGetOn(_pos);
    };
    auto spawnShadow = [this](Ivec2 _pos) {
        spawnEnemyAt(_pos);
    };

    mTrapSystem.OnPlayerSteppedOn(
        currentPos,
        player,
        enemies,
        floor,
        findWarpTile,
        isFreeForSpawn,
        spawnShadow,
        &mEventBus
    );

    if (player.getDataPos() != currentPos)
    {
        mLastPlayerPos = player.getDataPos();
        player.setCamera(camera);
        rescueTarget();
        pickUpItem();
    }

    mShadowNest.CheckAndTrigger(
        mLastPlayerPos,
        floor,
        [this](Ivec2 _pos) { return !canGetOn(_pos); },
        spawnShadow,
        &mEventBus
    );
    enterWaySite();
    lightWayLamps();
}

void Dungeon::onTurnCompleted()
{
    mLastPlayerPos = player.getDataPos();
    tickNight();
    reinforceEnemies();
    mTrapSystem.TickStatus(player, &mEventBus);
    const int oil = player.getOil();
    mLampOilSystem.OnTurnEnd(player, &mEventBus);
    const auto dropped = [&](int _line) { return oil > _line && player.getOil() <= _line; };
    if (dropped(0))
    {
        AudioSystem::Instance().Play("oil_out");
    }
    else if (dropped(OIL_WARNING_LOW) || dropped(OIL_WARNING_CRITICAL))
    {
        AudioSystem::Instance().Play("oil_low");
    }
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

void Dungeon::spawnEnemyAt(Ivec2 _pos)
{
    if (!canGetOn(_pos))
    {
        return;
    }
    ENEMY_TYPE type = getFloorEnemyType(floor_num);
    Enemy e = EnemyFactory::create(type, mNextEnemyId++, enemy_sprite_clips, _pos);
    e.applyThreat(mMission.getThreatForFloor(floor_num));
    e.setSightBonus(mMood == MOOD_FOG ? MOOD_FOG_FIND_BONUS : mMood == MOOD_VOICES ? MOOD_VOICES_FIND_BONUS : 0);
    e.isMoved = false;
    enemies.push_back(e);
}
