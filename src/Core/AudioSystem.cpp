#include "Core/AudioSystem.h"

#include <algorithm>
#include <cmath>
#include <filesystem>

#include "Functions/Util.h"
#include "GenerateDungeon/Enemy.h"

namespace
{
constexpr int MUSIC_VOLUME = 100;       // 曲は少し下げ、効果音が埋もれないようにする
constexpr int SOUND_VOLUME = 116;
constexpr int MUSIC_FADE_MS = 700;
constexpr float SAME_SOUND_GAP = 0.04f; // 同じ音がこの間隔より近く重なったら1つにまとめる
constexpr float NEAR_TILES = 5.0f;      // ここまでは同じ大きさで聞こえる
constexpr float FAR_TILES = 18.0f;      // これより遠い音は鳴らさない

const char* skillSound(SKILL_ID _id)
{
    switch (_id)
    {
    case SKILL_LANTERN_BASH: return "skill_lantern_bash";
    case SKILL_SPARK_NEEDLE: return "skill_spark_needle";
    case SKILL_HEAVEN_DRUM: return "skill_heaven_drum";
    case SKILL_WARM_LIGHT: return "skill_warm_light";
    case SKILL_BELL_HAMMER: return "skill_bell_hammer";
    case SKILL_DUSK_BREATH: return "skill_dusk_breath";
    case SKILL_BONFIRE_WAVE: return "skill_bonfire_wave";
    case SKILL_TIDE_SPEAR: return "skill_tide_spear";
    case SKILL_ROOT_SIP: return "skill_root_sip";
    case SKILL_LULLABY_POLLEN: return "skill_lullaby_pollen";
    case SKILL_INK_BOMB: return "skill_ink_bomb";
    case SKILL_MOON_CUT: return "skill_moon_cut";
    case SKILL_FEATHER_FLURRY: return "skill_feather_flurry";
    case SKILL_EARTH_RUMBLE: return "skill_earth_rumble";
    case SKILL_FROST_RAY: return "skill_frost_ray";
    case SKILL_TAILWIND: return "skill_tailwind";
    case SKILL_SELF_BURN: return "skill_self_burn";
    case SKILL_DAWN_BELL: return "skill_dawn_bell";
    case SKILL_STONE_HAIL: return "skill_stone_hail";
    case SKILL_WHIRL_FAN: return "skill_whirl_fan";
    case SKILL_MIRROR_SHARD: return "skill_mirror_shard";
    case SKILL_STARFALL: return "skill_starfall";
    case SKILL_NIGHT_DEW: return "skill_night_dew";
    case SKILL_DEEP_BREATH: return "skill_deep_breath";
    case SKILL_THORN_CAGE: return "skill_thorn_cage";
    case SKILL_SNOW_LULLABY: return "skill_snow_lullaby";
    case SKILL_SUNSET_FEAST: return "skill_sunset_feast";
    case SKILL_COMET_THRUST: return "skill_comet_thrust";
    case SKILL_FIREWORKS: return "skill_fireworks";
    case SKILL_GREAT_DAWN: return "skill_great_dawn";
    default: return "swing";
    }
}

const char* trapSound(TRAP_TYPE _type)
{
    switch (_type)
    {
    case TRAP_POISON: return "trap_poison";
    case TRAP_SLEEP: return "trap_sleep";
    case TRAP_WARP: return "trap_warp";
    case TRAP_BLAST: return "trap_blast";
    case TRAP_SHADOW: return "trap_shadow";
    case TRAP_OIL_LEAK: return "trap_oil";
    case TRAP_SKILL_SEAL: return "trap_seal";
    default: return "trap_web";
    }
}

const char* itemSound(ITEM_TYPE _type)
{
    switch (_type)
    {
    case ITEM_FIREFLY_BERRY:
    case ITEM_AMBER_PLUM:
    case ITEM_PARTY_STEW: return "item_eat";
    case ITEM_LAMP_OIL:
    case ITEM_FINE_LAMP_OIL: return "item_oil";
    case ITEM_FIRECRACKER: return "item_firecracker";
    case ITEM_SWIFT_CANDY: return "item_candy";
    case ITEM_LEAP_MIRROR: return "item_mirror";
    case ITEM_LULLABY_BOX: return "item_music_box";
    case ITEM_HOMING_THREAD: return "item_thread";
    case ITEM_HUSH_BELL: return "item_bell";
    case ITEM_FEATHER_DART: return "item_dart";
    case ITEM_ICE_BALL: return "item_ice";
    case ITEM_STAR_CHART: return "item_chart";
    case ITEM_POWER_TEA:
    case ITEM_GUARD_TEA: return "item_tea";
    case ITEM_WIND_SPRING: return "item_spring";
    case ITEM_CALLING_WHISTLE: return "item_whistle";
    default: return "item_drink";
    }
}

const char* stepSound(REALM_TYPE _realm)
{
    switch (_realm)
    {
    case REALM_FOREST: return "step_grass_";
    case REALM_MIST:
    case REALM_FUNGAL: return "step_soft_";
    case REALM_ICE: return "step_snow_";
    case REALM_DESERT: return "step_sand_";
    case REALM_CLOCKWORK: return "step_metal_";
    default: return "step_stone_";
    }
}
} // namespace

AudioSystem& AudioSystem::Instance()
{
    static AudioSystem instance;
    return instance;
}

void AudioSystem::SetResources(ResourceManager* _resources)
{
    if (_resources == nullptr && mResources != nullptr)
    {
        Mix_HaltChannel(-1);
        Mix_HaltMusic();
        mPending.clear();
        mSong.clear();
        mNextSong.clear();
    }
    mResources = _resources;
    if (mResources != nullptr)
    {
        Mix_VolumeMusic(MUSIC_VOLUME);
    }
}

void AudioSystem::SubscribeTo(EventBus& _bus)
{
    _bus.Subscribe<CombatEvent>([this](const CombatEvent& e) {
        PlayAt(e.isCritical ? "hit_critical" : e.targetIsPlayer ? "hurt" : "hit", e.targetTileX, e.targetTileY, cue());
    });
    _bus.Subscribe<EnemyDefeatedEvent>([this](const EnemyDefeatedEvent& e) {
        PlayAt(Enemy::IsBossType(e.type) ? "boss_down" : "enemy_down", e.tileX, e.tileY, cue() + 0.05f);
    });
    _bus.Subscribe<HealEvent>([this](const HealEvent& e) {
        // 歩くたびの自然回復（+1）では鳴らさない
        if (e.amount > 1) { PlayAt("heal", e.targetTileX, e.targetTileY, cue()); }
    });
    _bus.Subscribe<SkillUsedEvent>([this](const SkillUsedEvent& e) {
        // 主の大技はスロットを持たない。音の山が命中の瞬間に来るように遅らせる
        if (e.slotIndex < 0) { PlayAt("boss_slam", e.originX, e.originY, cue() + 0.26f); }
        else { PlayAt(skillSound(e.skillId), e.originX, e.originY, cue()); }
    });
    _bus.Subscribe<BossChargeEvent>([this](const BossChargeEvent& e) { PlayAt("boss_charge", e.tileX, e.tileY, cue()); });
    _bus.Subscribe<RescueEvent>([this](const RescueEvent&) { Play("rescue", cue()); });
    _bus.Subscribe<PartnerRecruitedEvent>([this](const PartnerRecruitedEvent&) { Play("recruit", cue() + 1.0f); });
    _bus.Subscribe<PartnerFaintedEvent>([this](const PartnerFaintedEvent& e) { PlayAt("faint", e.tileX, e.tileY, cue()); });
    _bus.Subscribe<ItemPickupEvent>([this](const ItemPickupEvent& e) { Play(e.itemType == ITEM_LUK_COIN ? "coin" : "pickup", cue()); });
    _bus.Subscribe<LevelUpEvent>([this](const LevelUpEvent&) { Play("level_up", cue()); });
    _bus.Subscribe<TrapTriggeredEvent>([this](const TrapTriggeredEvent& e) { PlayAt(trapSound(e.trapType), e.tileX, e.tileY, cue()); });
    _bus.Subscribe<ShadowNestEvent>([this](const ShadowNestEvent&) { Play("nest", cue()); });
    _bus.Subscribe<AbilityTriggeredEvent>([this](const AbilityTriggeredEvent&) { Play("ability", cue()); });
}

// ---------------------------------------------------------------- 効果音

void AudioSystem::Play(const std::string& _name, float _delay)
{
    request({_name, _delay, 1.0f, 0.0f});
}

void AudioSystem::PlayAt(const std::string& _name, int _tileX, int _tileY, float _delay)
{
    if (_tileX < 0 || _tileY < 0)
    {
        Play(_name, _delay);
        return;
    }
    const float dx = static_cast<float>(_tileX - mListener.x), dy = static_cast<float>(_tileY - mListener.y);
    const float distance = std::sqrt(dx * dx + dy * dy);
    if (distance >= FAR_TILES)
    {
        return;
    }
    const float gain = distance <= NEAR_TILES ? 1.0f : 1.0f - (distance - NEAR_TILES) / (FAR_TILES - NEAR_TILES);
    request({_name, _delay, gain * gain, std::clamp(dx / 9.0f, -0.7f, 0.7f)});
}

void AudioSystem::PlayStep()
{
    mRightFoot = !mRightFoot;
    Play(std::string(stepSound(mGround)) + (mRightFoot ? "1" : "2"));
}

void AudioSystem::PlayItem(ITEM_TYPE _type)
{
    // 飲む音・食べる音には回復のひびきが入っているので、回復の音を重ねない
    Cancel("heal");
    Play(itemSound(_type));
}

void AudioSystem::Cancel(const std::string& _name)
{
    mPending.erase(std::remove_if(mPending.begin(), mPending.end(), [&](const Pending& p) { return p.name == _name; }), mPending.end());
}

void AudioSystem::request(const Pending& _sound)
{
    if (mResources == nullptr)
    {
        return;
    }
    for (Pending& p : mPending)
    {
        if (p.name == _sound.name && std::fabs(p.delay - _sound.delay) < SAME_SOUND_GAP)
        {
            if (_sound.gain > p.gain) { p = _sound; }
            return;
        }
    }
    mPending.push_back(_sound);
}

void AudioSystem::start(const Pending& _sound)
{
    const auto last = mLastPlayed.find(_sound.name);
    if (last != mLastPlayed.end() && mClock - last->second < SAME_SOUND_GAP)
    {
        return;
    }
    Mix_Chunk* chunk = mResources->GetSound("sound/" + _sound.name + ".ogg");
    if (chunk == nullptr)
    {
        return;
    }
    mLastPlayed[_sound.name] = mClock;
    // 空きがなければ、いちばん古い音を止めて使う
    int channel = Mix_GroupAvailable(-1);
    if (channel < 0)
    {
        channel = Mix_GroupOldest(-1);
        Mix_HaltChannel(channel);
    }
    Mix_Volume(channel, static_cast<int>(SOUND_VOLUME * _sound.gain));
    Mix_SetPanning(channel, static_cast<Uint8>(255.0f * std::min(1.0f, 1.0f - _sound.pan)), static_cast<Uint8>(255.0f * std::min(1.0f, 1.0f + _sound.pan)));
    Mix_PlayChannel(channel, chunk, 0);
}

/// @brief 初めて鳴らすときに引っかからないよう、効果音を1フレームに1つずつ読み込んでおく
void AudioSystem::preloadNext()
{
    if (!mListed)
    {
        mListed = true;
        std::error_code error;
        for (const auto& entry : std::filesystem::directory_iterator(resource_path("sound"), error))
        {
            mToLoad.push_back(entry.path().filename().string());
        }
    }
    if (!mToLoad.empty())
    {
        mResources->GetSound("sound/" + mToLoad.back());
        mToLoad.pop_back();
    }
}

// ---------------------------------------------------------------- 曲

void AudioSystem::PlayMusic(const std::string& _song)
{
    if (_song == mSong)
    {
        return;
    }
    FadeOutMusic(MUSIC_FADE_MS);
    mSong = _song;
}

void AudioSystem::PlayJingle(const std::string& _jingle, const std::string& _next)
{
    FadeOutMusic(200);
    mSong = _jingle;
    mNextSong = _next;
}

void AudioSystem::FadeOutMusic(int _ms)
{
    mSong.clear();
    mNextSong.clear();
    mSongStarted = false;
    if (mResources != nullptr && Mix_PlayingMusic() != 0)
    {
        Mix_FadeOutMusic(_ms);
    }
}

void AudioSystem::startMusic(const std::string& _song, bool _loop)
{
    if (Mix_Music* music = mResources->GetMusic("music/" + _song + ".ogg"))
    {
        Mix_PlayMusic(music, _loop ? -1 : 0);
    }
}

const char* AudioSystem::RealmSong(REALM_TYPE _realm)
{
    switch (_realm)
    {
    case REALM_FOREST: return "forest";
    case REALM_RUINS: return "ruins";
    case REALM_MIST: return "mist";
    case REALM_VOLCANO: return "volcano";
    case REALM_ICE: return "ice";
    case REALM_SANCTUM: return "sanctum";
    case REALM_DESERT: return "desert";
    case REALM_FUNGAL: return "fungal";
    case REALM_CLOCKWORK: return "clockwork";
    default: return "abyss";
    }
}

void AudioSystem::OnSceneChanged(SCENE _scene)
{
    switch (_scene)
    {
    case START:
        PlayMusic("title");
        break;
    case HOME:
        PlayMusic("inn");
        break;
    case DUNGEON_MENU:
        PlayMusic("depart");
        break;
    case CONGRATULATIONS:
        PlayJingle("jingle_victory", "victory");
        break;
    case GAME_OVER:
        PlayJingle("jingle_defeat", "defeat");
        break;
    default:
        break;
    }
}

void AudioSystem::Update(float _dt)
{
    if (mResources == nullptr)
    {
        return;
    }
    mClock += _dt;
    for (size_t i = 0; i < mPending.size();)
    {
        mPending[i].delay -= _dt;
        if (mPending[i].delay > 0.0f)
        {
            ++i;
            continue;
        }
        start(mPending[i]);
        mPending.erase(mPending.begin() + static_cast<std::ptrdiff_t>(i));
    }

    // 前の曲が消えきってから次を始める
    if (Mix_PlayingMusic() == 0)
    {
        if (!mSongStarted && !mSong.empty())
        {
            mSongStarted = true;
            startMusic(mSong, mNextSong.empty());
        }
        else if (mSongStarted && !mNextSong.empty())
        {
            mSong = mNextSong;
            mNextSong.clear();
            startMusic(mSong, true);
        }
    }
    preloadNext();
}
