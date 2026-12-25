#include "Render3D/DungeonView3D.h"

#include <algorithm>
#include <cmath>

#include "Core/AudioSystem.h"
#include "Render3D/Creatures.h"
#include "UI/TextCache.h"

namespace
{
constexpr int HERO_KEY = 0;
constexpr int PARTNER_KEY = 100;
constexpr int ENEMY_KEY = 1000;
constexpr float WALK_SPEED = 80.0f;     // 1秒に進む距離（1マス=16）
constexpr float HIT_DELAY = 0.11f;      // 振りかぶってから当たるまで
constexpr float BEAT = 0.23f;           // 攻撃1回ぶんの間
const Vec3 LAMP_OFFSET(-3.8f, 0.0f, -4.4f); // 道灯は、マスの奥の角に立てる

float wrapAngle(float _a)
{
    return std::remainder(_a, 2.0f * PI_F);
}

Weather themeWeather(DungeonTheme _theme)
{
    switch (_theme)
    {
    case DungeonTheme::FOREST: return Weather::SUNNY;
    case DungeonTheme::RUINS: return Weather::DUST;
    case DungeonTheme::MIST: return Weather::SPORE;
    case DungeonTheme::VOLCANO: return Weather::ASH;
    case DungeonTheme::ICE: return Weather::SNOW;
    case DungeonTheme::DESERT: return Weather::SAND;
    case DungeonTheme::FUNGAL: return Weather::SPORE;
    case DungeonTheme::CLOCKWORK: return Weather::DUST;
    case DungeonTheme::ABYSS: return Weather::NIGHT;
    default: return Weather::STARS;
    }
}

/// @brief 夜模様によって変わる空もよう
Weather moodWeather(NIGHT_MOOD _mood, DungeonTheme _theme)
{
    switch (_mood)
    {
    case MOOD_STARFALL: return Weather::STARS;
    case MOOD_REST: return Weather::PETALS;
    default: return themeWeather(_theme);
    }
}

/// @brief 足元の輪の大きさ。体が大きいものほど外へ広げて、体に隠れないようにする
float ringRadius(const VoxelModel& _model, bool _boss)
{
    float reach = 0.0f;
    for (const ModelVertex& vertex : _model.vertices)
    {
        reach = std::max(reach, std::fabs(static_cast<float>(vertex.x)) * _model.voxelSize);
    }
    return std::clamp(reach + 0.8f, 6.6f, _boss ? 14.0f : 10.5f);
}

SDL_Color roleTone(FigureRole _role)
{
    const Vec3 c = roleColor(_role);
    const auto channel = [](float _v) { return static_cast<Uint8>(255.0f * std::sqrt(clamp01(_v))); };
    return {channel(c.x), channel(c.y), channel(c.z), 255};
}

Vec3 stairsColor(DungeonTheme _theme)
{
    switch (_theme)
    {
    case DungeonTheme::MIST: return {0.80f, 0.45f, 1.0f};
    case DungeonTheme::ICE: case DungeonTheme::SANCTUM: case DungeonTheme::ABYSS: return {1.0f, 0.80f, 0.38f};
    default: return {0.40f, 0.85f, 1.0f};
    }
}
} // namespace

float DungeonView3D::dirYaw(DIRECTION _dir)
{
    switch (_dir)
    {
    case LEFT: return -PI_F * 0.5f;
    case RIGHT: return PI_F * 0.5f;
    case UP: return PI_F;
    default: return 0.0f;
    }
}

void DungeonView3D::reset()
{
    mWorld.reset();
    mActors.clear();
    mPending.clear();
    mPopups.clear();
    mPickups.clear();
    mTargets.clear();
    mTraps.clear();
    mSites.clear();
    mLamps.clear();
    mStairs.clear();
    mFx.clear();
    mBeat = 0.0f;
    mCue = 0.0f;
    mDescend = 0.0f;
    mMarks.clear();
    mSealed = false;
    mRevealAll = false;
}

void DungeonView3D::revealAll()
{
    mRevealAll = true;
    for (auto& row : mSeen) { row.fill(1); }
}

void DungeonView3D::markKnown(Ivec2 _tile, int _reach)
{
    for (int y = std::max(0, _tile.y - _reach); y <= std::min(FLOOR_H - 1, _tile.y + _reach); ++y)
    {
        for (int x = std::max(0, _tile.x - _reach); x <= std::min(FLOOR_W - 1, _tile.x + _reach); ++x) { mSeen[y][x] = 1; }
    }
}

void DungeonView3D::loadFloor(const Source& _src, const DungeonPlan& _plan, const std::shared_ptr<VoxelWorld>& _world)
{
    reset();
    mTheme = _plan.theme;
    for (int y = 0; y < FLOOR_H; ++y)
    {
        for (int x = 0; x < FLOOR_W; ++x)
        {
            const uint8_t c = _plan.cell[y][x];
            mCells[y][x] = c;
            mSeen[y][x] = 0;
            if (c == STEP)
            {
                mStairs.push_back(Ivec2(x, y));
            }
        }
    }
    mRooms = _plan.rooms;
    mWorld = _world;
    mIntro = 1.0f;
    mZoom = mZoomTarget;
    sync(_src);
    for (auto& entry : mActors)
    {
        entry.second.pos = entry.second.goal;
        entry.second.yaw = entry.second.yawGoal;
        entry.second.appear = 1.0f;
    }
    if (mActors.count(HERO_KEY) != 0)
    {
        mFocus = mActors[HERO_KEY].pos;
    }
}

void DungeonView3D::place(int _key, Kind _kind, const VoxelModel& _model, int _type, const Character& _c)
{
    const bool isNew = mActors.count(_key) == 0;
    Actor& a = mActors[_key];
    const Ivec2 px = _c.getImagePos();
    const Vec3 goal((px.x + TILE_W / 4) / 8.0f, dungeon3d::FLOOR_Y, (px.y + TILE_H / 4) / 8.0f);
    const bool dead = _c.getState() == DEAD;
    const float jump = length(goal - a.goal);
    // 倒された敵は同じ番号で別の場所に現れるので、別人として扱う
    if (isNew || a.type != _type || (a.dead && !dead) || jump > 56.0f)
    {
        const bool warped = !isNew && a.type == _type && !a.dead && jump > 56.0f;
        if (warped)
        {
            mFx.warp(a.pos);
            mFx.warp(goal);
        }
        a = Actor();
        a.pos = goal;
        a.seed = static_cast<float>(_key % 97) * 0.37f;
        a.appear = _kind == Kind::ENEMY ? -0.4f : 0.0f;
        a.shownHp = static_cast<float>(_c.getNowHP()) / std::max(1, _c.getMaxHP());
        a.yaw = dirYaw(_c.getDir());
    }
    a.kind = _kind;
    a.model = &_model;
    a.type = _type;
    if (a.ring <= 0.0f) { a.ring = ringRadius(_model, _kind == Kind::ENEMY && _type >= static_cast<int>(ENEMY_NORMAL_NUMBER)); }
    a.name = _c.getName();
    a.goal = goal;
    a.dead = dead;
    a.hp = _c.getNowHP();
    a.maxHp = std::max(1, _c.getMaxHP());
    a.asleep = _c.isSleeping();
    a.stunned = _c.isStunned();
    a.poisoned = _c.isPoisoned();
    a.fast = _c.isSpeedBoosted();
    if (a.attack < 0.0f)
    {
        a.yawGoal = dirYaw(_c.getDir());
    }
}

void DungeonView3D::sync(const Source& _src)
{
    if (!mWorld)
    {
        return;
    }
    place(HERO_KEY, Kind::HERO, models::hero(), 0, _src.player);
    mOilRatio = static_cast<float>(_src.player.getOil()) / std::max(1, std::min(_src.player.getMaxOil(), OIL_MAX));
    mSealed = false;
    size_t index = 0;
    for (const Partner& p : _src.partners)
    {
        place(PARTNER_KEY + static_cast<int>(index), Kind::PARTNER, models::partner(p.getSpecies()), p.getSpecies(), p);
        ++index;
    }
    std::vector<int> alive;
    for (Enemy& e : _src.enemies)
    {
        const int key = ENEMY_KEY + e.ID;
        alive.push_back(key);
        place(key, Kind::ENEMY, models::enemy(e.getEnemyType()), e.getEnemyType(), e);
        mActors[key].boss = e.isBoss();
        if (e.isElite() && !mActors[key].elite) { mActors[key].ring = std::min(12.0f, mActors[key].ring * 1.28f); }
        mActors[key].elite = e.isElite();
        mActors[key].charging = e.isCharging();
        mActors[key].shape = e.getChargeShape();
        mSealed = mSealed || (e.isBoss() && e.getState() != DEAD);
    }
    for (auto it = mActors.begin(); it != mActors.end();)
    {
        const bool gone = it->first >= ENEMY_KEY && !it->second.ghost && std::find(alive.begin(), alive.end(), it->first) == alive.end();
        it = gone ? mActors.erase(it) : std::next(it);
    }

    // 道具は位置と種類で対応付け、新しく現れたものを弾ませる
    for (Pickup& p : mPickups) { p.present = false; }
    for (Item& item : _src.items)
    {
        const Ivec2 pos = item.getPos();
        const ITEM_TYPE type = item.getType();
        const auto it = std::find_if(mPickups.begin(), mPickups.end(), [&](const Pickup& p) { return !p.present && p.type == type && p.tile == pos; });
        if (it != mPickups.end()) { it->present = true; }
        else { mPickups.push_back({type, pos, 0.0f, true}); }
    }
    mPickups.erase(std::remove_if(mPickups.begin(), mPickups.end(), [](const Pickup& p) { return !p.present; }), mPickups.end());

    mTargets.clear();
    for (RescueTarget& t : _src.targets)
    {
        if (!t.isRescued()) { mTargets.push_back({t.getPos(), t.getName(), Partner::SpeciesFromName(t.getName())}); }
    }
    mTraps.clear();
    for (const Trap& t : _src.traps)
    {
        if (t.isRevealed() && t.isActive()) { mTraps.push_back(t); }
    }
    mSites = _src.sites;
    if (mLamps.size() != _src.lamps.size())
    {
        mLamps.clear();
        for (const WayLamp& lamp : _src.lamps) { mLamps.push_back({lamp.pos, lamp.lit, lamp.lit ? 1.0f : 0.0f}); }
    }
    for (size_t i = 0; i < mLamps.size(); ++i)
    {
        if (_src.lamps[i].lit && !mLamps[i].lit)
        {
            mLamps[i].lit = true;
            const Vec3 at = tileCenter(mLamps[i].tile.x, mLamps[i].tile.y) + LAMP_OFFSET;
            mFx.pickup(at + Vec3(0, 6, 0), Vec3(1.0f, 0.62f, 0.22f));
            popup(at + Vec3(0, 20, 0), "道灯", {255, 206, 130, 255}, false, 1.0f);
        }
    }
    reveal();
}

void DungeonView3D::reveal()
{
    const Vec3 at = mActors[HERO_KEY].goal;
    const int px = static_cast<int>(at.x) / 16, py = static_cast<int>(at.z) / 16;
    const auto mark = [&](int x, int y) {
        if (x >= 0 && y >= 0 && x < FLOOR_W && y < FLOOR_H) { mSeen[y][x] = 1; }
    };
    for (int y = py - 2; y <= py + 2; ++y) { for (int x = px - 2; x <= px + 2; ++x) { mark(x, y); } }
    for (const auto& r : mRooms)
    {
        if (px >= r.x && py >= r.y && px < r.x + r.w && py < r.y + r.h && mCells[py][px] != AISLE)
        {
            for (int y = r.y - 1; y <= r.y + r.h; ++y) { for (int x = r.x - 1; x <= r.x + r.w; ++x) { mark(x, y); } }
        }
    }
}

// ---------------------------------------------------------------- 出来事

int DungeonView3D::findActor(const std::string& _name, const Vec3& _near) const
{
    int best = -1;
    float bestDist = 1e9f;
    for (const auto& entry : mActors)
    {
        const Actor& a = entry.second;
        if (a.ghost || a.dead || a.name != _name)
        {
            continue;
        }
        const float d = length(a.goal - _near);
        if (d < bestDist)
        {
            bestDist = d;
            best = entry.first;
        }
    }
    return best;
}

void DungeonView3D::popup(const Vec3& _pos, const std::string& _text, SDL_Color _color, bool _large, float _life)
{
    Popup p;
    p.pos = _pos; p.text = _text; p.color = _color; p.large = _large; p.life = _life;
    p.drift = static_cast<float>(static_cast<int>(mPopups.size() % 5) - 2) * 5.0f;
    mPopups.push_back(p);
}

void DungeonView3D::SubscribeTo(EventBus& _bus)
{
    _bus.Subscribe<CombatEvent>([this](const CombatEvent& e) { if (mWorld) onCombat(e); });
    _bus.Subscribe<SkillUsedEvent>([this](const SkillUsedEvent& e) { if (mWorld) onSkill(e); });
    _bus.Subscribe<HealEvent>([this](const HealEvent& e) {
        if (!mWorld) return;
        const Vec3 at = e.targetTileX >= 0 ? tileCenter(e.targetTileX, e.targetTileY) : mFocus;
        const int key = findActor(e.targetName, at);
        const int amount = e.amount;
        mCue = mBeat;
        schedule(mBeat, [this, key, at, amount]() {
            const auto it = mActors.find(key);
            const Vec3 p = it != mActors.end() ? it->second.pos : at;
            mFx.heal(p);
            popup(p + Vec3(0, 17, 0), "+" + std::to_string(amount), {120, 255, 150, 255}, false);
        });
    });
    _bus.Subscribe<LevelUpEvent>([this](const LevelUpEvent& e) {
        if (!mWorld) return;
        const int level = e.newLevel;
        mCue = mBeat + 0.15f;
        schedule(mBeat + 0.15f, [this, level]() {
            const Vec3 p = mActors[HERO_KEY].pos;
            mFx.levelUp(p);
            popup(p + Vec3(0, 20, 0), "LEVEL UP! Lv." + std::to_string(level), {255, 225, 90, 255}, true, 1.8f);
        });
    });
    _bus.Subscribe<EnemyDefeatedEvent>([this](const EnemyDefeatedEvent& e) {
        if (!mWorld || e.expGained <= 0) return;
        const int exp = e.expGained;
        schedule(mBeat + 0.10f, [this, exp]() { popup(mActors[HERO_KEY].pos + Vec3(0, 14, 0), "EXP +" + std::to_string(exp), {150, 220, 255, 255}, false, 1.2f); });
    });
    _bus.Subscribe<RescueEvent>([this](const RescueEvent& e) {
        if (!mWorld) return;
        const Vec3 at = e.tileX >= 0 ? tileCenter(e.tileX, e.tileY) : mFocus;
        mCue = 0.12f;
        schedule(0.12f, [this, at]() { mFx.rescue(at); popup(at + Vec3(0, 20, 0), "見つけた！", {255, 235, 120, 255}, true, 1.8f); });
    });
    _bus.Subscribe<ItemPickupEvent>([this](const ItemPickupEvent& e) {
        if (!mWorld) return;
        const Vec3 at = e.tileX >= 0 ? tileCenter(e.tileX, e.tileY) : mFocus;
        const Vec3 color = models::itemGlow(e.itemType);
        const std::string name = e.itemName;
        mCue = 0.12f;
        schedule(0.12f, [this, at, color, name]() { mFx.pickup(at, color); popup(at + Vec3(0, 15, 0), name, {255, 255, 255, 255}, false, 1.1f); });
    });
    _bus.Subscribe<TrapTriggeredEvent>([this](const TrapTriggeredEvent& e) {
        if (!mWorld) return;
        const Vec3 at = e.tileX >= 0 ? tileCenter(e.tileX, e.tileY) : mFocus;
        const TRAP_TYPE type = e.trapType;
        const std::string name = e.trapName;
        mCue = 0.16f;
        schedule(0.16f, [this, at, type, name]() { mFx.trap(type, at); popup(at + Vec3(0, 18, 0), name, {255, 150, 110, 255}, true, 1.3f); });
    });
    _bus.Subscribe<ShadowNestEvent>([this](const ShadowNestEvent& e) {
        if (!mWorld) return;
        const Vec3 at((e.roomX + e.roomW * 0.5f) * 16.0f, dungeon3d::FLOOR_Y, (e.roomY + e.roomH * 0.5f) * 16.0f);
        mCue = 0.0f;
        mFx.light(at + Vec3(0, 30, 0), Vec3(14, 1.5f, 1.2f), 200.0f, 1.6f);
        mFx.shake(5.0f);
    });
    _bus.Subscribe<AbilityTriggeredEvent>([this](const AbilityTriggeredEvent& e) {
        if (!mWorld) return;
        const int key = findActor(e.ownerName, mFocus);
        mCue = mBeat;
        schedule(mBeat, [this, key]() {
            const auto it = mActors.find(key);
            if (it != mActors.end()) { mFx.ability(it->second.pos, Vec3(1.0f, 0.75f, 0.28f)); }
        });
    });
    _bus.Subscribe<PartnerFaintedEvent>([this](const PartnerFaintedEvent& e) {
        if (!mWorld) return;
        const Vec3 at = e.tileX >= 0 ? tileCenter(e.tileX, e.tileY) : mFocus;
        mCue = mBeat;
        schedule(mBeat, [this, at]() { mFx.faint(at); });
    });
    _bus.Subscribe<BossChargeEvent>([this](const BossChargeEvent&) { mCue = mBeat; });
}

void DungeonView3D::onSkill(const SkillUsedEvent& _evt)
{
    const Vec3 origin = _evt.originX >= 0 ? tileCenter(_evt.originX, _evt.originY) : mFocus;
    const int key = findActor(_evt.userName, origin);
    const float yaw = dirYaw(_evt.dir), start = mBeat;
    const Vec3 dir(std::sin(yaw), 0.0f, std::cos(yaw));
    const int id = _evt.skillId, range = _evt.range;
    const std::string name = _evt.skillName;
    schedule(start, [this, key, origin, dir, yaw, id, range, name]() {
        Vec3 from = origin;
        const auto it = mActors.find(key);
        if (it != mActors.end())
        {
            it->second.attack = 0.0f;
            it->second.yawGoal = it->second.yaw = yaw;
            from = it->second.pos;
        }
        mFx.skill(id, from, dir, range);
        const bool hero = key == HERO_KEY;
        popup(from + Vec3(0, hero ? 31.0f : 23.0f, 0), name, {255, 240, 170, 255}, hero, 0.9f);
    });
    mCue = start;
    mSkillUser = _evt.userName;
    mSkillLand = start + 0.30f;
    mBeat = start + 0.52f;
}

void DungeonView3D::onCombat(const CombatEvent& _evt)
{
    const Vec3 at = _evt.targetTileX >= 0 ? tileCenter(_evt.targetTileX, _evt.targetTileY) : mFocus;
    int target = findActor(_evt.defenderName, at);
    const bool bySkill = mSkillLand >= 0.0f && _evt.attackerName == mSkillUser;
    float land = 0.0f;
    if (bySkill)
    {
        land = mSkillLand; // 範囲灯技は同時に当たる
    }
    else
    {
        const int attacker = findActor(_evt.attackerName, at);
        land = mBeat + (attacker >= 0 ? HIT_DELAY : 0.0f);
        if (attacker >= 0 && attacker != target)
        {
            const Vec3 d = at - mActors[attacker].goal;
            const float yaw = std::atan2(d.x, d.z);
            schedule(mBeat, [this, attacker, yaw]() {
                const auto it = mActors.find(attacker);
                if (it == mActors.end()) { return; }
                it->second.attack = 0.0f;
                it->second.yawGoal = it->second.yaw = yaw;
                AudioSystem::Instance().PlayAt("swing", static_cast<int>(it->second.goal.x) / 16, static_cast<int>(it->second.goal.z) / 16);
            });
        }
        mBeat += BEAT;
    }
    mCue = land;

    const bool died = _evt.defenderDied, critical = _evt.isCritical, party = target >= 0 && target < ENEMY_KEY;
    if (died && target >= ENEMY_KEY)
    {
        // 倒れる演出は分身に任せ、本体はロジックに従って再出現できるようにする
        const int ghost = mNextGhost++;
        mActors[ghost] = mActors[target];
        mActors[ghost].ghost = true;
        mActors[target].dead = true;
        target = ghost;
    }
    const int damage = _evt.damage;
    const Vec3 color = bySkill ? Effects3D::skillColor(SKILL_NONE) : party ? Vec3(1.0f, 0.35f, 0.25f) : Vec3(1.0f, 0.85f, 0.5f);
    schedule(land, [this, target, at, damage, critical, died, party, color]() {
        Vec3 pos = at;
        const auto it = mActors.find(target);
        if (it != mActors.end())
        {
            Actor& a = it->second;
            pos = a.pos;
            a.hurt = 1.0f;
            a.flash = 1.0f;
            a.flashColor = critical ? Vec3(1.0f, 0.85f, 0.4f) : party ? Vec3(1.0f, 0.25f, 0.2f) : Vec3(1.0f, 1.0f, 1.0f);
            a.barTimer = 2.6f;
            if (a.ghost)
            {
                mFx.shatter(*a.model, a.pos, a.yaw);
                a.dissolve = 1.0f;
            }
            else if (died)
            {
                mFx.faint(a.pos);
            }
        }
        mFx.hit(pos + Vec3(0, 8, 0), Vec3(0, 0.3f, 0), color, critical);
        if (target == HERO_KEY)
        {
            mHurtScreen = 1.0f;
        }
        popup(pos + Vec3(0, 16, 0), critical ? std::to_string(damage) + "!" : std::to_string(damage), critical ? SDL_Color{255, 220, 70, 255} : party ? SDL_Color{255, 120, 105, 255} : SDL_Color{255, 255, 255, 255}, true, 0.95f);
    });
}

bool DungeonView3D::isBusy() const
{
    if (!mWorld)
    {
        return false;
    }
    if (mBeat > 0.03f)
    {
        return true;
    }
    const auto it = mActors.find(HERO_KEY);
    return it != mActors.end() && length(it->second.goal - it->second.pos) > 2.6f;
}

// ---------------------------------------------------------------- 毎フレーム

Vec3 DungeonView3D::floorTint(const Vec3& _pos) const
{
    const Mat m = mWorld->grid.get(static_cast<int>(_pos.x), static_cast<int>(dungeon3d::FLOOR_Y) - 1, static_cast<int>(_pos.z));
    return m == 0 ? Vec3(0.4f, 0.35f, 0.3f) : srgbToLinear(mWorld->palette.get(m).rgb);
}

void DungeonView3D::updateActor(int _key, Actor& _a, float _dt)
{
    const Vec3 to = _a.goal - _a.pos;
    const float dist = length(to);
    const float speed = WALK_SPEED * (dist > 20.0f ? 1.0f + (dist - 20.0f) * 0.06f : 1.0f);
    const bool moving = dist > 0.05f && mBeat <= 0.4f;
    if (moving)
    {
        const float step = std::min(dist, speed * _dt);
        _a.pos = _a.pos + to * (step / dist);
        _a.yawGoal = std::atan2(to.x, to.z);
        _a.walkPhase += step * (2.0f * PI_F / 16.0f);
        if (_key == HERO_KEY)
        {
            mStepCarry += step;
            if (mStepCarry > 8.0f)
            {
                mStepCarry -= 8.0f;
                mFx.footstep(_a.pos, floorTint(_a.pos));
                mStepSound = !mStepSound;
                if (mStepSound) { AudioSystem::Instance().PlayStep(); }
            }
        }
    }
    _a.walk += ((moving ? 1.0f : 0.0f) - _a.walk) * damp(moving ? 22.0f : 12.0f, _dt);
    _a.yaw = wrapAngle(_a.yaw + wrapAngle(_a.yawGoal - _a.yaw) * damp(20.0f, _dt));
    if (_a.attack >= 0.0f)
    {
        _a.attack += _dt / 0.34f;
        if (_a.attack >= 1.0f) { _a.attack = -1.0f; }
    }
    _a.hurt = std::max(0.0f, _a.hurt - _dt * 3.6f);
    _a.flash = std::max(0.0f, _a.flash - _dt * 5.5f);
    _a.appear = std::min(1.0f, _a.appear + _dt * 2.6f);
    _a.barTimer = std::max(0.0f, _a.barTimer - _dt);
    const float ratio = _a.ghost ? 0.0f : clamp01(static_cast<float>(_a.hp) / _a.maxHp);
    if (mBeat < 0.15f || _a.hurt > 0.0f) { _a.shownHp += (ratio - _a.shownHp) * damp(9.0f, _dt); }
    if (_a.dead && !_a.ghost && mBeat < 0.05f) { _a.dissolve = std::min(1.0f, _a.dissolve + _dt * 1.4f); }

    // 濃い霧の夜は、離れた影が見えなくなる
    const Vec3 apart = _a.goal - mActors[HERO_KEY].goal;
    const bool veiled = mMood == MOOD_FOG && _a.kind == Kind::ENEMY && !_a.boss && std::max(std::fabs(apart.x), std::fabs(apart.z)) > (MOOD_FOG_SIGHT + 0.5f) * 16.0f;
    _a.veil = std::clamp(_a.veil + (veiled ? 3.0f : -4.0f) * _dt, 0.0f, 1.0f);

    // 状態異常の目印
    _a.statusTimer -= _dt;
    if (_a.statusTimer <= 0.0f && !_a.dead && !_a.ghost && _a.veil < 0.5f)
    {
        _a.statusTimer = 0.16f;
        const float h = _a.model->height * _a.model->voxelSize;
        const float r1 = rand01(static_cast<int>(mTime * 100.0f), _key, 1, 7), r2 = rand01(static_cast<int>(mTime * 100.0f), _key, 2, 7);
        Effects3D::Particle p;
        p.pos = _a.pos + Vec3((r1 - 0.5f) * 10.0f, 3.0f + r2 * h * 0.8f, (r2 - 0.5f) * 10.0f);
        p.glow = true;
        if (_a.poisoned) { p.color = Vec3(0.65f, 0.2f, 1.0f); p.vel = Vec3(0, 7, 0); p.size = 1.1f; p.life = 0.8f; mFx.add(p); }
        if (_a.stunned) { p.color = Vec3(1.0f, 0.9f, 0.25f); p.vel = Vec3(0, 2, 0); p.size = 1.0f; p.stretch = 2.6f; p.life = 0.25f; mFx.add(p); }
        if (_a.asleep) { p.pos = _a.pos + Vec3(3.0f, h + 1.0f, 0); p.color = Vec3(0.6f, 0.8f, 1.0f); p.vel = Vec3(3.5f, 7, 0); p.size = 0.9f; p.sizeEnd = 1.8f; p.life = 1.0f; mFx.add(p); }
        if (_a.fast) { p.color = Vec3(0.4f, 1.0f, 0.75f); p.vel = Vec3(0, 14, 0); p.size = 0.6f; p.stretch = 3.0f; p.life = 0.4f; mFx.add(p); }
    }
}

void DungeonView3D::drawActor(int _key, const Actor& _a) const
{
    if (_a.model == nullptr || _a.dissolve >= 1.0f || _a.veil >= 1.0f || _a.appear <= 0.0f || (_a.dead && !_a.ghost && _key >= ENEMY_KEY))
    {
        return;
    }
    AnimState s;
    s.time = mTime + _a.seed;
    s.seed = _a.seed;
    s.walk = _a.walk;
    s.walkPhase = _a.walkPhase;
    s.attack = _a.attack;
    s.hurt = _a.hurt;
    s.sleep = _a.asleep || (_a.dead && !_a.ghost) ? 1.0f : 0.0f;
    // 攻撃は1マス分ほど踏み込む
    const float lunge = _a.attack >= 0.0f ? std::sin(clamp01(_a.attack * 1.15f) * PI_F) * 6.5f : 0.0f;
    const Vec3 pos = _a.pos + Vec3(std::sin(_a.yaw), 0.0f, std::cos(_a.yaw)) * lunge;
    const float grow = _a.appear < 1.0f ? 0.4f + 0.6f * smoothstepf(0.0f, 1.0f, _a.appear) : 1.0f;
    ModelInstance m = poseModel(*_a.model, pos, _a.yaw, s, grow * (_a.elite ? 1.28f : 1.0f) * (1.0f - 0.6f * _a.veil));
    m.flash = std::max(_a.flash * 0.85f, _a.appear < 1.0f ? (1.0f - _a.appear) * 0.9f : 0.0f);
    m.flashColor = _a.appear < 1.0f ? Vec3(0.8f, 0.4f, 1.0f) : _a.flashColor;
    m.dissolve = _a.dissolve;
    // 明るい色のキャラクターが日なたや灯りのそばで白く飛ばないよう、少し沈める
    m.tint = _a.poisoned ? Vec3(0.66f, 0.54f, 0.80f) : _a.elite ? Vec3(0.86f, 0.62f, 0.94f) : Vec3(0.74f, 0.74f, 0.74f);
    m.xray = 0.6f;
    m.role = _a.kind == Kind::HERO ? FigureRole::HERO : _a.kind == Kind::PARTNER ? FigureRole::PARTNER : FigureRole::ENEMY;
    m.xrayColor = _a.kind == Kind::HERO ? Vec3(0.25f, 0.75f, 1.3f) : _a.kind == Kind::PARTNER ? Vec3(0.25f, 1.0f, 0.45f) : Vec3(1.2f, 0.22f, 0.18f);
    Renderer3D& r = Renderer3D::Instance();
    r.drawModel(m);
    if (_a.elite && !_a.ghost)
    {
        r.addLight({_a.pos + Vec3(0, 14, 5), Vec3(2.4f, 0.8f, 3.6f) * (0.75f + 0.25f * std::sin(mTime * 3.4f + _a.seed)), 46.0f, 0.1f});
    }
    if (_a.dissolve <= 0.0f && _a.veil <= 0.0f && _a.appear >= 1.0f && !(_a.dead && !_a.ghost && _key >= ENEMY_KEY))
    {
        r.addRing({_a.pos, _a.ring, m.role});
    }
    if (_key == HERO_KEY)
    {
        r.setFacing(_a.pos, Vec3(std::sin(_a.yaw), 0.0f, std::cos(_a.yaw)));
    }
}

void DungeonView3D::drawCamera(float _dt)
{
    const Actor& hero = mActors[HERO_KEY];
    mFocus = mFocus + (hero.pos - mFocus) * damp(length(hero.pos - mFocus) > 90.0f ? 60.0f : 9.0f, _dt);
    mZoom += (mZoomTarget - mZoom) * damp(8.0f, _dt);
    mInspect += ((mInspecting ? 1.0f : 0.0f) - mInspect) * damp(9.0f, _dt);
    mIntro = std::max(0.0f, mIntro - _dt * 0.75f);
    const float intro = mIntro * mIntro * (3.0f - 2.0f * mIntro), sink = mDescend * mDescend;

    View3D v;
    // マップの外側が画面に広く入らないよう、端では注視点を内側にとどめる
    constexpr float MAP = FLOOR_W * 16.0f;
    const Vec3 inside(std::clamp(mFocus.x, 96.0f, MAP - 96.0f), mFocus.y, std::clamp(mFocus.z, 74.0f, MAP - 84.0f));
    v.target = inside + (mFocus - inside) * sink + Vec3(-34.0f * mInspect, 5.0f - sink * 10.0f, -4.0f);
    const float dist = 232.0f * (mZoom + (std::max(mZoom, 1.25f) - mZoom) * mInspect) * (1.0f + intro * 0.55f) * (1.0f - sink * 0.6f), pitch = (52.0f + intro * 14.0f) * PI_F / 180.0f;
    v.eye = v.target + Vec3(std::sin(intro * 0.5f) * dist * 0.5f, std::sin(pitch) * dist, std::cos(pitch) * dist);
    const float shake = mFx.getShake();
    if (shake > 0.01f)
    {
        const Vec3 s(std::sin(mTime * 71.0f) * shake, std::sin(mTime * 83.0f + 1.0f) * shake * 0.6f, std::cos(mTime * 67.0f) * shake);
        v.eye = v.eye + s;
        v.target = v.target + s * 0.8f;
    }
    v.fovDeg = 30.0f;
    v.focusRange = 84.0f;
    v.maxBlur = 4.0f;
    v.separation = 1.0f;
    v.hurt = mHurtScreen * 0.55f + (hero.maxHp > 0 && hero.hp > 0 && hero.hp * 4 <= hero.maxHp ? 0.22f + 0.10f * std::sin(mTime * 4.0f) : 0.0f);
    v.fade = mDescend;
    Renderer3D::Instance().setView(v);
    mHurtScreen = std::max(0.0f, mHurtScreen - _dt * 2.6f);
}

void DungeonView3D::frame(float _time, float _dt)
{
    if (!mWorld)
    {
        return;
    }
    mTime = _time;
    Renderer3D& r = Renderer3D::Instance();
    r.setWorld(mWorld);

    // 予約した演出を順に始める
    for (Pending& p : mPending) { p.delay -= _dt; }
    std::vector<Pending> due;
    for (auto it = mPending.begin(); it != mPending.end();)
    {
        if (it->delay <= 0.0f) { due.push_back(std::move(*it)); it = mPending.erase(it); }
        else { ++it; }
    }
    for (Pending& p : due) { p.action(); }
    mBeat = std::max(0.0f, mBeat - _dt);
    mCue = std::max(0.0f, mCue - _dt);
    if (mSkillLand >= 0.0f) { mSkillLand -= _dt; }

    for (auto it = mActors.begin(); it != mActors.end();)
    {
        updateActor(it->first, it->second, _dt);
        if (it->second.ghost && it->second.dissolve >= 1.0f) { it = mActors.erase(it); }
        else { ++it; }
    }
    drawCamera(_dt);

    const float range = 250.0f * std::max(1.0f, mZoom);
    const auto near = [&](const Vec3& p) { return std::fabs(p.x - mFocus.x) < range && std::fabs(p.z - mFocus.z) < range; };
    for (const auto& entry : mActors)
    {
        if (near(entry.second.pos)) { drawActor(entry.first, entry.second); }
    }
    const Actor& hero = mActors[HERO_KEY];
    const Vec3 facing(std::sin(hero.yaw), 0.0f, std::cos(hero.yaw));
    // ランタンは油が残り少なくなるほど暗く、届く範囲も狭くなる
    const float oil = smoothstepf(0.0f, 0.35f, mOilRatio);
    const float flicker = oil < 0.6f ? 1.0f - (1.0f - oil) * 0.25f * (0.5f + 0.5f * std::sin(mTime * 13.0f) * std::sin(mTime * 7.3f)) : 1.0f;
    const float lantern = (mTheme == DungeonTheme::FOREST ? 0.45f : 1.0f) * (0.22f + 0.78f * oil) * flicker;
    r.addLight({hero.pos + facing * 5.0f + Vec3(0, 25, 9), Vec3(3.4f, 2.2f, 1.0f) * lantern, 58.0f + 34.0f * oil, 0.45f});

    // 主が大技を溜めているあいだ、届くマスを赤く照らして知らせる
    for (const auto& entry : mActors)
    {
        const Actor& a = entry.second;
        if (!a.charging || a.dead || a.ghost) { continue; }
        const int cx = static_cast<int>(a.goal.x) / 16, cy = static_cast<int>(a.goal.z) / 16;
        const float pulse = 0.5f + 0.5f * std::sin(mTime * 9.0f);
        for (int y = cy - CHARGE_SHAPE_REACH; y <= cy + CHARGE_SHAPE_REACH; ++y)
        {
            for (int x = cx - CHARGE_SHAPE_REACH; x <= cx + CHARGE_SHAPE_REACH; ++x)
            {
                if (!chargeShapeHits(a.shape, Ivec2(x - cx, y - cy)) || x < 0 || y < 0 || x >= FLOOR_W || y >= FLOOR_H || mCells[y][x] < FLOOR) { continue; }
                const Vec3 at = tileCenter(x, y) + Vec3(0, 1.4f, 0);
                CubeInstance mark;
                mark.pos = at; mark.size = 14.4f; mark.stretch = 0.02f; mark.color = Vec3(1.0f, 0.10f, 0.06f); mark.alpha = 0.16f + 0.16f * pulse;
                r.addGlow(mark);
                mark.pos = at + Vec3(0, 0.3f, 0); mark.size = 4.6f + 8.0f * std::fmod(mTime * 1.4f, 1.0f); mark.stretch = 0.05f; mark.alpha = 0.22f * (1.0f - std::fmod(mTime * 1.4f, 1.0f)); // 内側から広がる波
                r.addGlow(mark);
            }
        }
        r.addLight({a.pos + Vec3(0, 26, 6), Vec3(5.5f, 0.8f, 0.4f) * (0.5f + 0.5f * pulse), 95.0f, 0.1f});
    }

    // 向いている先や、灯技が届くマス。敵に当たるマスは強く光らせる
    for (const Mark& m : mMarks)
    {
        const float pulse = 0.5f + 0.5f * std::sin(mTime * 5.0f - (std::abs(m.tile.x * 16 + 8 - hero.goal.x) + std::abs(m.tile.y * 16 + 8 - hero.goal.z)) * 0.05f);
        const Vec3 at = tileCenter(m.tile.x, m.tile.y) + Vec3(0, 1.2f, 0);
        CubeInstance mark;
        mark.pos = at; mark.size = 14.0f; mark.stretch = 0.02f; mark.color = mMarkColor; mark.alpha = (m.hit ? 0.34f : 0.16f) + 0.10f * pulse;
        r.addGlow(mark);
        for (int side = 0; side < 4; ++side) // 縁取り。明るい床でも読めるよう、暗い枠の上に光る枠を重ねる
        {
            const bool along = side < 2;
            const float edge = side % 2 == 0 ? 6.9f : -6.9f;
            CubeInstance bar;
            bar.pos = at + Vec3(along ? 0.0f : edge, -0.7f, along ? edge : 0.0f);
            bar.rotX = PI_F * 0.5f; bar.rotY = along ? PI_F * 0.5f : 0.0f;
            bar.size = 2.2f; bar.stretch = 15.8f / bar.size; bar.color = Vec3(0.02f, 0.02f, 0.04f);
            r.addCube(bar);
            bar.pos.y += 0.9f;
            bar.size = 1.1f; bar.stretch = 14.6f / bar.size; bar.color = mMarkColor; bar.emissive = (m.hit ? 2.4f : 1.1f) + 0.5f * pulse;
            r.addCube(bar);
        }
        if (m.hit)
        {
            mark.pos = at + Vec3(0, 11.0f, 0); mark.size = 13.6f; mark.stretch = 1.6f; mark.alpha = 0.05f + 0.05f * pulse;
            r.addGlow(mark);
        }
    }

    for (Pickup& p : mPickups)
    {
        p.age += _dt;
        const Vec3 at = tileCenter(p.tile.x, p.tile.y);
        if (!near(at)) { continue; }
        const float pop = p.age < 0.5f ? std::sin(p.age / 0.5f * PI_F) * 9.0f : 0.0f, phase = p.tile.x * 1.3f + p.tile.y * 0.7f;
        AnimState s;
        s.time = mTime + phase;
        const VoxelModel& model = models::item(p.type);
        ModelInstance item = poseModel(model, at + Vec3(0, 2.2f + std::sin(mTime * 2.2f + phase) * 0.9f + pop, 0), mTime * 1.1f + phase, s, 1.12f);
        item.role = FigureRole::ITEM;
        r.drawModel(item);
        const Vec3 glow = models::itemGlow(p.type);
        r.addLight({at + Vec3(0, 7, 3), glow * 1.5f, 32.0f, 0.1f});
        CubeInstance ray;
        ray.pos = at + Vec3(0, 9, 0); ray.size = 1.0f; ray.stretch = 15.0f; ray.color = glow; ray.alpha = 0.13f + 0.05f * std::sin(mTime * 3.0f + phase); ray.rotY = mTime;
        r.addGlow(ray);
    }
    for (const Target& t : mTargets)
    {
        const Vec3 at = tileCenter(t.tile.x, t.tile.y);
        if (!near(at)) { continue; }
        AnimState s;
        s.time = mTime + t.tile.x; s.seed = static_cast<float>(t.tile.y); s.cheer = 0.35f + 0.35f * std::sin(mTime * 1.3f + t.tile.x);
        const Vec3 d = hero.pos - at;
        ModelInstance lost = poseModel(models::partner(t.species), at, length(d) < 90.0f ? std::atan2(d.x, d.z) : 0.0f, s);
        lost.role = FigureRole::LOST;
        r.drawModel(lost);
        r.addRing({at, 6.6f, FigureRole::LOST});
        Effects3D::beam(r, at, Vec3(1.0f, 0.78f, 0.28f), 66.0f, 7.5f, mTime);
        r.addLight({at + Vec3(0, 16, 6), Vec3(3.6f, 2.7f, 1.0f), 58.0f, 0.1f});
    }
    for (const Trap& t : mTraps)
    {
        const Vec3 at = tileCenter(t.getPos().x, t.getPos().y);
        if (!near(at)) { continue; }
        AnimState s;
        s.time = mTime;
        r.drawModel(poseModel(models::trap(t.getType()), at, 0.0f, s));
        r.addLight({at + Vec3(0, 5, 0), models::trapGlow(t.getType()) * (1.6f + 0.6f * std::sin(mTime * 4.0f)), 34.0f, 0.0f});
    }
    for (Lamp& lamp : mLamps)
    {
        const Vec3 at = tileCenter(lamp.tile.x, lamp.tile.y) + LAMP_OFFSET;
        lamp.glow += ((lamp.lit ? 1.0f : 0.0f) - lamp.glow) * damp(5.0f, _dt);
        if (!near(at)) { continue; }
        AnimState s;
        s.time = mTime + lamp.tile.x;
        ModelInstance m = poseModel(models::wayLamp(lamp.lit), at, 0.0f, s, 1.25f);
        if (!lamp.lit) { m.role = FigureRole::ITEM; } // まだともしていないものは、見つけやすいよう縁を光らせる
        r.drawModel(m);
        if (lamp.glow > 0.02f)
        {
            const float flicker = 1.0f + 0.07f * std::sin(mTime * 9.0f + lamp.tile.x * 2.1f) * std::sin(mTime * 5.3f + lamp.tile.y);
            r.addLight({at + Vec3(0, 19, 6), Vec3(3.6f, 2.1f, 0.85f) * (lamp.glow * flicker), 74.0f, 0.3f});
        }
    }
    for (const WaySite& site : mSites)
    {
        const Vec3 at = tileCenter(site.pos.x, site.pos.y);
        if (!near(at)) { continue; }
        AnimState s;
        s.time = mTime + site.pos.x;
        ModelInstance m = poseModel(models::site(site.type), at, 0.0f, s);
        const Vec3 glow = models::siteGlow(site.type);
        if (site.used)
        {
            m.tint = Vec3(0.42f, 0.42f, 0.48f); // 用の済んだ場所は、灯が落ちて見える
            r.drawModel(m);
            continue;
        }
        m.role = FigureRole::ITEM;
        r.drawModel(m);
        r.addLight({at + Vec3(0, 20, 13), glow * (0.85f + 0.2f * std::sin(mTime * 2.6f + site.pos.x)), 58.0f, 0.1f});
        for (int side = -1; side <= 1; side += 2) // 両わきに立つ、細い光
        {
            Effects3D::beam(r, at + Vec3(side * 8.6f, 0, -7.6f), glow, 34.0f, 1.6f, mTime + side);
        }
    }
    for (const Ivec2& t : mStairs)
    {
        const Vec3 at = tileCenter(t.x, t.y);
        if (near(at)) { Effects3D::beam(r, at - Vec3(0, 6, 0), mSealed ? Vec3(1.0f, 0.15f, 0.12f) : stairsColor(mTheme), 62.0f, 6.5f, mTime); }
    }

    mFx.ambient(*mWorld, mFocus, 210.0f, _dt);
    mFx.weather(moodWeather(mMood, mTheme), mFocus, 150.0f, _dt);
    mFx.update(_dt);
    mFx.draw(r);

    for (Popup& p : mPopups) { p.age += _dt; }
    mPopups.erase(std::remove_if(mPopups.begin(), mPopups.end(), [](const Popup& p) { return p.age >= p.life; }), mPopups.end());
}

// ---------------------------------------------------------------- UI座標の表示

void DungeonView3D::renderLabels(SDL_Renderer* _renderer)
{
    if (!mWorld)
    {
        return;
    }
    const Renderer3D& r = Renderer3D::Instance();
    TextCache& text = TextCache::Instance();
    float x = 0.0f, y = 0.0f;
    for (const auto& entry : mActors)
    {
        const Actor& a = entry.second;
        const bool show = a.barTimer > 0.0f || (entry.first >= ENEMY_KEY && a.hp < a.maxHp);
        if (a.boss || a.veil > 0.3f) { continue; } // 主は画面の上に大きく出す
        if (a.elite && !a.dead && !a.ghost && r.project(a.pos + Vec3(0, a.model->height * a.model->voxelSize * 1.28f + 6.0f, 0), x, y))
        {
            text.draw(_renderer, a.name, static_cast<int>(x), static_cast<int>(y) - 26, {232, 176, 255, 255}, 14, true, TextCache::CENTER);
        }
        if (a.dead || a.ghost || !show || a.appear < 1.0f || !r.project(a.pos + Vec3(0, a.model->height * a.model->voxelSize + 3.0f, 0), x, y))
        {
            continue;
        }
        const int w = 44, bx = static_cast<int>(x) - w / 2, by = static_cast<int>(y) - 6;
        if (bx < -w || bx > SCREEN_WIDTH || by < 0 || by > SCREEN_HEIGHT) { continue; }
        const SDL_Color bar = a.shownHp > 0.5f ? SDL_Color{95, 235, 120, 255} : a.shownHp > 0.25f ? SDL_Color{250, 210, 70, 255} : SDL_Color{250, 80, 70, 255};
        fillRect(_renderer, bx - 2, by - 2, w + 4, 8, {10, 12, 24, 220});
        fillRect(_renderer, bx, by, w, 4, {60, 34, 44, 255});
        fillRect(_renderer, bx, by, static_cast<int>(std::ceil(w * clamp01(a.shownHp))), 4, bar);
    }
    for (const auto& entry : mActors)
    {
        const Actor& a = entry.second;
        if (!a.boss || a.dead || a.ghost || length(a.pos - mFocus) > 210.0f) { continue; }
        const int w = 380, bx = (SCREEN_WIDTH - w) / 2, by = 78;
        fillRect(_renderer, bx - 3, by - 3, w + 6, 16, {10, 8, 20, 225});
        fillRect(_renderer, bx, by, w, 10, {54, 22, 40, 255});
        fillRect(_renderer, bx, by, static_cast<int>(std::ceil(w * clamp01(a.shownHp))), 10, a.charging ? SDL_Color{255, 90, 60, 255} : SDL_Color{214, 62, 96, 255});
        text.draw(_renderer, a.name, SCREEN_WIDTH / 2, by - 25, {255, 226, 214, 255}, 18, true, TextCache::CENTER);
        if (a.charging)
        {
            text.draw(_renderer, "大技がくる！ 赤いマスから離れろ！", SCREEN_WIDTH / 2, by + 16, {255, 120, 96, 255}, 16, true, TextCache::CENTER);
        }
    }
    for (const Target& t : mTargets)
    {
        if (r.project(tileCenter(t.tile.x, t.tile.y) + Vec3(0, 24.0f + std::sin(mTime * 3.0f) * 1.2f, 0), x, y) && x > -60 && x < SCREEN_WIDTH + 60 && y > 0 && y < SCREEN_HEIGHT)
        {
            text.draw(_renderer, "!", static_cast<int>(x), static_cast<int>(y) - 30, {255, 226, 80, 255}, 28, true, TextCache::CENTER);
            text.draw(_renderer, t.name, static_cast<int>(x), static_cast<int>(y), {255, 255, 255, 255}, 14, false, TextCache::CENTER);
        }
    }
    for (const WaySite& site : mSites)
    {
        const Vec3 at = tileCenter(site.pos.x, site.pos.y);
        if (!site.used && length(at - mFocus) < 130.0f && r.project(at + Vec3(0, 22, -4), x, y) && y > 0)
        {
            text.draw(_renderer, WaySite::NameOf(site.type), static_cast<int>(x), static_cast<int>(y) - 10, {255, 240, 200, 255}, 14, false, TextCache::CENTER);
        }
    }
    for (const Popup& p : mPopups)
    {
        const float t = p.age / p.life, rise = 1.0f - (1.0f - t) * (1.0f - t);
        if (!r.project(p.pos + Vec3(0, rise * 9.0f, 0), x, y)) { continue; }
        const float hop = p.age < 0.16f ? std::sin(p.age / 0.16f * PI_F) * 9.0f : 0.0f;
        const Uint8 alpha = static_cast<Uint8>(255.0f * (1.0f - smoothstepf(0.65f, 1.0f, t)));
        text.draw(_renderer, p.text, static_cast<int>(x + p.drift * rise), static_cast<int>(y - hop) - 14, p.color, p.large ? 28 : 14, p.large, TextCache::CENTER, alpha);
    }
}

void DungeonView3D::renderMinimap(SDL_Renderer* _renderer, const SDL_Rect& _area, bool _large)
{
    const int cell = std::max(2, std::min(_area.w / FLOOR_W, _area.h / FLOOR_H));
    const int ox = _area.x + (_area.w - cell * FLOOR_W) / 2, oy = _area.y + (_area.h - cell * FLOOR_H) / 2;
    const auto dot = [&](int tx, int ty, SDL_Color c, int grow) { fillRect(_renderer, ox + tx * cell - grow, oy + ty * cell - grow, cell + grow * 2, cell + grow * 2, c); };
    const auto seen = [&](int tx, int ty) { return tx >= 0 && ty >= 0 && tx < FLOOR_W && ty < FLOOR_H && mSeen[ty][tx] != 0; };
    const Uint8 alpha = _large ? 235 : 190;
    for (int y = 0; y < FLOOR_H; ++y)
    {
        for (int x = 0; x < FLOOR_W; ++x)
        {
            if (!mSeen[y][x]) { continue; }
            const int c = mCells[y][x];
            if (c >= FLOOR)
            {
                dot(x, y, c == AISLE ? SDL_Color{66, 86, 128, alpha} : SDL_Color{86, 112, 160, alpha}, 0);
                continue;
            }
            // 床に面した壁だけ輪郭として描く
            bool edge = false;
            for (int d = 0; d < 4; ++d)
            {
                const int nx = x + (d == 0) - (d == 1), ny = y + (d == 2) - (d == 3);
                edge = edge || (nx >= 0 && ny >= 0 && nx < FLOOR_W && ny < FLOOR_H && mCells[ny][nx] >= FLOOR && mSeen[ny][nx]);
            }
            if (edge) { dot(x, y, {42, 56, 92, alpha}, 0); }
        }
    }
    // 床の色に埋もれないよう、暗い縁を付けた点で示す
    const auto figure = [&](int tx, int ty, FigureRole role, int grow) { dot(tx, ty, {8, 10, 22, 255}, grow + 1); dot(tx, ty, roleTone(role), grow); };
    const bool blink = std::fmod(mTime, 0.9f) < 0.6f;
    for (const Ivec2& t : mStairs) { if (seen(t.x, t.y)) { dot(t.x, t.y, mSealed ? SDL_Color{255, 90, 90, 255} : SDL_Color{90, 240, 255, 255}, 1); } }
    for (const Pickup& p : mPickups) { if (seen(p.tile.x, p.tile.y)) { figure(p.tile.x, p.tile.y, FigureRole::ITEM, -1); } }
    for (const Trap& t : mTraps) { dot(t.getPos().x, t.getPos().y, {190, 90, 240, 255}, 0); }
    for (const Lamp& lamp : mLamps)
    {
        if (seen(lamp.tile.x, lamp.tile.y)) { dot(lamp.tile.x, lamp.tile.y, lamp.lit ? SDL_Color{255, 176, 84, 255} : SDL_Color{150, 154, 172, 255}, 0); }
    }
    for (const WaySite& site : mSites)
    {
        if (site.used || !seen(site.pos.x, site.pos.y)) { continue; }
        const unsigned c = WaySite::ColorOf(site.type);
        dot(site.pos.x, site.pos.y, {8, 10, 22, 255}, 2);
        dot(site.pos.x, site.pos.y, {static_cast<Uint8>(c >> 16 & 0xFF), static_cast<Uint8>(c >> 8 & 0xFF), static_cast<Uint8>(c & 0xFF), 255}, 1);
    }
    for (const Target& t : mTargets) { if (seen(t.tile.x, t.tile.y) && blink) { figure(t.tile.x, t.tile.y, FigureRole::LOST, 1); } }
    const Vec3 heroPos = mActors[HERO_KEY].goal;
    for (const auto& entry : mActors)
    {
        const Actor& a = entry.second;
        if (a.dead || a.ghost) { continue; }
        const int tx = static_cast<int>(a.goal.x) / 16, ty = static_cast<int>(a.goal.z) / 16;
        if (entry.first == HERO_KEY) { continue; }
        if (entry.first < ENEMY_KEY) { figure(tx, ty, FigureRole::PARTNER, 0); }
        else if (a.veil < 0.5f && seen(tx, ty) && (mRevealAll || length(a.goal - heroPos) < 190.0f)) { figure(tx, ty, FigureRole::ENEMY, 0); }
    }
    figure(static_cast<int>(heroPos.x) / 16, static_cast<int>(heroPos.z) / 16, FigureRole::HERO, 1);
    dot(static_cast<int>(heroPos.x) / 16, static_cast<int>(heroPos.z) / 16, {255, 255, 255, 255}, blink ? 1 : 0);
}
