#include "UI/EffectSystem.h"

#include <algorithm>
#include <cmath>
#include <random>

extern TTF_Font* gFontN;
extern TTF_Font* gFontB;

namespace
{
constexpr double kPi = 3.14159265358979323846;

std::mt19937& fxRng()
{
    static std::mt19937 rng(0x51A7F00D);
    return rng;
}

double randRange(double _min, double _max)
{
    std::uniform_real_distribution<double> dist(_min, _max);
    return dist(fxRng());
}

void drawFilledCircleApprox(SDL_Renderer* _renderer, int _cx, int _cy, int _radius)
{
    if (_radius <= 0)
    {
        return;
    }

    for (int dy = -_radius; dy <= _radius; ++dy)
    {
        int dx = static_cast<int>(std::sqrt(static_cast<double>(_radius * _radius - dy * dy)));
        SDL_RenderDrawLine(_renderer, _cx - dx, _cy + dy, _cx + dx, _cy + dy);
    }
}

void drawRingApprox(SDL_Renderer* _renderer, int _cx, int _cy, int _radius, int _thickness = 2)
{
    if (_radius <= 1)
    {
        return;
    }
    const int steps = std::max(24, _radius * 2);
    for (int t = 0; t < _thickness; ++t)
    {
        const int r = _radius - t;
        if (r <= 0)
        {
            break;
        }
        int prevX = _cx + r;
        int prevY = _cy;
        for (int i = 1; i <= steps; ++i)
        {
            const double angle = (2.0 * kPi * i) / steps;
            const int nx = _cx + static_cast<int>(std::round(std::cos(angle) * r));
            const int ny = _cy + static_cast<int>(std::round(std::sin(angle) * r));
            SDL_RenderDrawLine(_renderer, prevX, prevY, nx, ny);
            prevX = nx;
            prevY = ny;
        }
    }
}

void drawThickLine(SDL_Renderer* _renderer, int _x1, int _y1, int _x2, int _y2, int _thickness)
{
    const int half = _thickness / 2;
    for (int dy = -half; dy <= half; ++dy)
    {
        for (int dx = -half; dx <= half; ++dx)
        {
            if (dx * dx + dy * dy <= half * half + 1)
            {
                SDL_RenderDrawLine(_renderer, _x1 + dx, _y1 + dy, _x2 + dx, _y2 + dy);
            }
        }
    }
}

void drawLightningBolt(SDL_Renderer* _renderer, int _x1, int _y1, int _x2, int _y2, int _segments, int _jitter, Uint32 _seed)
{
    const double dx = static_cast<double>(_x2 - _x1);
    const double dy = static_cast<double>(_y2 - _y1);
    const double len = std::sqrt(dx * dx + dy * dy);
    if (len < 1.0)
    {
        return;
    }
    const double perpX = -dy / len;
    const double perpY = dx / len;

    int prevX = _x1;
    int prevY = _y1;
    for (int i = 1; i <= _segments; ++i)
    {
        const double t = static_cast<double>(i) / _segments;
        double bx = _x1 + dx * t;
        double by = _y1 + dy * t;
        if (i < _segments)
        {
            const double wave = std::sin(static_cast<double>(_seed) * 0.37 + i * 2.91) * _jitter;
            bx += perpX * wave;
            by += perpY * wave;
        }
        const int nx = static_cast<int>(std::round(bx));
        const int ny = static_cast<int>(std::round(by));
        SDL_RenderDrawLine(_renderer, prevX, prevY, nx, ny);
        prevX = nx;
        prevY = ny;
    }
}

Ivec2 dirOffset(DIRECTION _dir)
{
    switch (_dir)
    {
    case LEFT:  return Ivec2(-1, 0);
    case RIGHT: return Ivec2(1, 0);
    case UP:    return Ivec2(0, -1);
    case DOWN:  return Ivec2(0, 1);
    default:    return Ivec2(0, 1);
    }
}

/// @brief 2D表示で使う演出の型。ランクで覚える灯技は、動きの近い基本の灯技の絵を使う
SKILL_ID baseSkillLook(SKILL_ID _skillId)
{
    switch (_skillId)
    {
    case SKILL_STONE_HAIL:   return SKILL_INK_BOMB;
    case SKILL_WHIRL_FAN:    return SKILL_EARTH_RUMBLE;
    case SKILL_MIRROR_SHARD: return SKILL_FROST_RAY;
    case SKILL_STARFALL:     return SKILL_HEAVEN_DRUM;
    case SKILL_NIGHT_DEW:    return SKILL_LULLABY_POLLEN;
    case SKILL_DEEP_BREATH:  return SKILL_WARM_LIGHT;
    case SKILL_THORN_CAGE:   return SKILL_EARTH_RUMBLE;
    case SKILL_SNOW_LULLABY: return SKILL_FROST_RAY;
    case SKILL_SUNSET_FEAST: return SKILL_ROOT_SIP;
    case SKILL_COMET_THRUST: return SKILL_TIDE_SPEAR;
    case SKILL_FIREWORKS:    return SKILL_BONFIRE_WAVE;
    case SKILL_GREAT_DAWN:   return SKILL_HEAVEN_DRUM;
    default:                 return _skillId;
    }
}

SDL_Color abilityAccentColor(ABILITY_TYPE _ability)
{
    switch (_ability)
    {
    case ABILITY_FLARE_UP:        return {255, 120, 50, 255};
    case ABILITY_EMBER_HEART:       return {210, 195, 145, 255};
    case ABILITY_QUICK_STEP:        return {115, 235, 255, 255};
    case ABILITY_THICK_SHELL:   return {165, 195, 235, 255};
    case ABILITY_KEEN_EYE:       return {255, 70, 95, 255};
    case ABILITY_BURR_COAT:   return {255, 140, 80, 255};
    case ABILITY_TOXIC_SCALES: return {205, 95, 255, 255};
    case ABILITY_CRACKLE_FUR:       return {255, 235, 70, 255};
    case ABILITY_LIGHT_GLEANER:  return {100, 245, 140, 255};
    case ABILITY_NIGHT_WATCH: return {255, 190, 90, 255};
    case ABILITY_CLEAN_BLOOD:     return {130, 245, 210, 255};
    case ABILITY_FINE_HANDS:   return {135, 185, 255, 255};
    case ABILITY_OIL_SAVER:    return {240, 170, 60, 255};
    case ABILITY_TREASURE_NOSE: return {255, 215, 90, 255};
    case ABILITY_INSPIRATION:  return {185, 150, 255, 255};
    case ABILITY_FINISHER:     return {255, 95, 60, 255};
    default:                   return {255, 215, 90, 255};
    }
}

void drawOutlinedText(SDL_Renderer* _renderer, TTF_Font* _font, const std::string& _text, int _centerX, int _centerY, SDL_Color _color, Uint8 _alpha)
{
    if (!_renderer || !_font || _text.empty() || _alpha == 0)
    {
        return;
    }

    SDL_Surface* shadowSurf = TTF_RenderUTF8_Blended(_font, _text.c_str(), {0, 0, 0, 255});
    SDL_Surface* mainSurf = TTF_RenderUTF8_Blended(_font, _text.c_str(), _color);
    if (!mainSurf)
    {
        if (shadowSurf)
        {
            SDL_FreeSurface(shadowSurf);
        }
        return;
    }

    int drawX = _centerX - mainSurf->w / 2;
    int drawY = _centerY - mainSurf->h / 2;

    if (shadowSurf)
    {
        SDL_Texture* shadowTex = SDL_CreateTextureFromSurface(_renderer, shadowSurf);
        if (shadowTex)
        {
            SDL_SetTextureBlendMode(shadowTex, SDL_BLENDMODE_BLEND);
            SDL_SetTextureAlphaMod(shadowTex, _alpha);
            SDL_Rect shadowDst = {drawX + 2, drawY + 2, shadowSurf->w, shadowSurf->h};
            SDL_RenderCopy(_renderer, shadowTex, nullptr, &shadowDst);
            SDL_DestroyTexture(shadowTex);
        }
        SDL_FreeSurface(shadowSurf);
    }

    SDL_Texture* mainTex = SDL_CreateTextureFromSurface(_renderer, mainSurf);
    if (mainTex)
    {
        SDL_SetTextureBlendMode(mainTex, SDL_BLENDMODE_BLEND);
        SDL_SetTextureAlphaMod(mainTex, _alpha);
        SDL_Rect mainDst = {drawX, drawY, mainSurf->w, mainSurf->h};
        SDL_RenderCopy(_renderer, mainTex, nullptr, &mainDst);
        SDL_DestroyTexture(mainTex);
    }

    SDL_FreeSurface(mainSurf);
}

void drawLeftText(SDL_Renderer* _renderer, TTF_Font* _font, const std::string& _text, int _x, int _y, SDL_Color _color, Uint8 _alpha)
{
    if (!_renderer || !_font || _text.empty() || _alpha == 0)
    {
        return;
    }

    SDL_Surface* shadowSurf = TTF_RenderUTF8_Blended(_font, _text.c_str(), {0, 0, 0, 255});
    if (shadowSurf)
    {
        SDL_Texture* shadowTex = SDL_CreateTextureFromSurface(_renderer, shadowSurf);
        if (shadowTex)
        {
            SDL_SetTextureBlendMode(shadowTex, SDL_BLENDMODE_BLEND);
            SDL_SetTextureAlphaMod(shadowTex, _alpha);
            SDL_Rect dst = {_x + 1, _y + 1, shadowSurf->w, shadowSurf->h};
            SDL_RenderCopy(_renderer, shadowTex, nullptr, &dst);
            SDL_DestroyTexture(shadowTex);
        }
        SDL_FreeSurface(shadowSurf);
    }

    SDL_Surface* surf = TTF_RenderUTF8_Blended(_font, _text.c_str(), _color);
    if (surf)
    {
        SDL_Texture* tex = SDL_CreateTextureFromSurface(_renderer, surf);
        if (tex)
        {
            SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
            SDL_SetTextureAlphaMod(tex, _alpha);
            SDL_Rect dst = {_x, _y, surf->w, surf->h};
            SDL_RenderCopy(_renderer, tex, nullptr, &dst);
            SDL_DestroyTexture(tex);
        }
        SDL_FreeSurface(surf);
    }
}
} // namespace

EffectSystem::EffectSystem()
{
    initAmbientMotes();
}

void EffectSystem::initAmbientMotes()
{
    mAmbientMotes.clear();
    constexpr int kMoteCount = 26;
    mAmbientMotes.reserve(kMoteCount);
    for (int i = 0; i < kMoteCount; ++i)
    {
        AmbientMote mote;
        mote.x = randRange(0.0, static_cast<double>(SCREEN_WIDTH));
        mote.y = randRange(80.0, static_cast<double>(SCREEN_HEIGHT - 130));
        mote.vx = randRange(-10.0, 12.0);
        mote.vy = randRange(-14.0, -4.0);
        mote.phase = randRange(0.0, 6.28);
        mote.size = (i % 3 == 0) ? 3 : 2;
        mote.warm = (i % 2 == 0);
        mAmbientMotes.push_back(mote);
    }
}

void EffectSystem::SetResources(ResourceManager* _resources)
{
    mResources = _resources;
}

void EffectSystem::SetTargetResolver(TargetResolver _resolver)
{
    mTargetResolver = std::move(_resolver);
}

void EffectSystem::SetPlayerPosGetter(PlayerPosGetter _getter)
{
    mPlayerPosGetter = std::move(_getter);
}

void EffectSystem::SubscribeTo(EventBus& _bus)
{
    _bus.Subscribe<LogMessageEvent>([this](const LogMessageEvent& evt)
    {
        if (evt.message.find("会心の一撃") != std::string::npos)
        {
            mLastCritLogTick = SDL_GetTicks();
        }
    });

    _bus.Subscribe<SkillUsedEvent>([this](const SkillUsedEvent& evt)
    {
        spawnSkillVfx(evt);
    });

    _bus.Subscribe<AbilityTriggeredEvent>([this](const AbilityTriggeredEvent& evt)
    {
        if (evt.abilityName.empty())
        {
            return;
        }
        // 直近の同一気質トーストが重複連打されないよう最大3件まで管理
        if (mAbilityToasts.size() >= 3)
        {
            mAbilityToasts.erase(mAbilityToasts.begin());
        }
        mAbilityToasts.push_back(AbilityToast{
            "★ " + evt.abilityName + " 発動！",
            evt.ownerName,
            abilityAccentColor(evt.ability),
            SDL_GetTicks(),
            1450
        });
    });

    _bus.Subscribe<CombatEvent>([this](const CombatEvent& evt)
    {
        Uint32 now = SDL_GetTicks();
        bool isCrit = evt.isCritical || (now - mLastCritLogTick <= 50);

        Ivec2 tilePos(0, 0);
        bool targetIsPlayer = evt.targetIsPlayer;
        if (!resolveTilePos(evt.targetTileX, evt.targetTileY, evt.defenderName, tilePos, &targetIsPlayer))
        {
            return;
        }

        // 浮遊ダメージ数値（通常: 白、会心: 黄色+大サイズ）
        SDL_Color dmgColor = isCrit ? SDL_Color{255, 230, 45, 255} : SDL_Color{255, 255, 255, 255};
        std::string dmgText = std::to_string(evt.damage) + (isCrit ? "!" : "");
        Uint32 dmgDuration = static_cast<Uint32>(isCrit ? FX_CRIT_NUMBER_DURATION_MS : FX_DAMAGE_NUMBER_DURATION_MS);
        spawnFloatingText(dmgText, tilePos, dmgColor, dmgDuration, isCrit);

        // ヒットフラッシュ＋ヒット火花パーティクル
        mHitFlashes.push_back(HitFlash{
            tilePos,
            now,
            static_cast<Uint32>(FX_HIT_FLASH_DURATION_MS),
            isCrit
        });

        const double wx = tilePos.x * TILE_W + TILE_W * 0.5;
        const double wy = tilePos.y * TILE_H + TILE_H * 0.5;
        spawnBurstParticles(
            wx, wy,
            isCrit ? 18 : 8,
            isCrit ? SDL_Color{255, 240, 90, 255} : SDL_Color{255, 220, 170, 255},
            isCrit ? SDL_Color{255, 120, 40, 255} : SDL_Color{255, 110, 90, 255},
            70.0, isCrit ? 260.0 : 160.0,
            isCrit ? 480 : 320,
            isCrit ? 6 : 4,
            true,
            120.0
        );

        // 敵撃破時の気絶フェードアウト＋消滅パーティクル演出
        if (evt.defenderDied && !targetIsPlayer)
        {
            mFaintFades.push_back(FaintFade{
                tilePos,
                now,
                static_cast<Uint32>(FX_FAINT_FADE_DURATION_MS),
                {255, 210, 150, 255}
            });
            spawnBurstParticles(
                wx, wy, 20,
                {255, 245, 200, 255}, {255, 150, 110, 255},
                45.0, 170.0, 560, 5, true, -60.0
            );
        }

        // 会心の一撃またはプレイヤー大ダメージ時に画面揺れ
        if (targetIsPlayer && evt.damage >= FX_BIG_DAMAGE_THRESHOLD)
        {
            triggerShake(FX_SHAKE_INTENSITY_BIG_HIT_PX, static_cast<Uint32>(FX_SHAKE_DURATION_BIG_HIT_MS));
        }
        else if (isCrit)
        {
            triggerShake(FX_SHAKE_INTENSITY_CRIT_PX, static_cast<Uint32>(FX_SHAKE_DURATION_CRIT_MS));
        }
    });

    _bus.Subscribe<HealEvent>([this](const HealEvent& evt)
    {
        if (evt.amount <= 0)
        {
            return;
        }

        Ivec2 tilePos(0, 0);
        if (!resolveTilePos(evt.targetTileX, evt.targetTileY, evt.targetName, tilePos))
        {
            return;
        }

        SDL_Color healColor = {80, 255, 130, 255};
        spawnFloatingText("+" + std::to_string(evt.amount), tilePos, healColor, static_cast<Uint32>(FX_DAMAGE_NUMBER_DURATION_MS), false);

        if (evt.amount >= 5)
        {
            const double wx = tilePos.x * TILE_W + TILE_W * 0.5;
            const double wy = tilePos.y * TILE_H + TILE_H * 0.5;
            spawnBurstParticles(
                wx, wy, 12,
                {110, 255, 160, 255}, {225, 255, 180, 255},
                30.0, 110.0, 560, 4, true, -90.0
            );
        }
    });

    _bus.Subscribe<RescueEvent>([this](const RescueEvent& evt)
    {
        Ivec2 tilePos(evt.tileX, evt.tileY);
        if (tilePos.x < 0 || tilePos.y < 0)
        {
            if (mPlayerPosGetter)
            {
                tilePos = mPlayerPosGetter();
            }
            else
            {
                return;
            }
        }

        spawnFloatingText("見つけた!", tilePos, {255, 225, 60, 255}, static_cast<Uint32>(FX_CRIT_NUMBER_DURATION_MS), true);
        mFaintFades.push_back(FaintFade{
            tilePos,
            SDL_GetTicks(),
            static_cast<Uint32>(FX_RESCUE_BURST_DURATION_MS),
            {255, 230, 90, 255}
        });
        const double wx = tilePos.x * TILE_W + TILE_W * 0.5;
        const double wy = tilePos.y * TILE_H + TILE_H * 0.5;
        spawnBurstParticles(
            wx, wy, 28,
            {255, 240, 100, 255}, {130, 240, 255, 255},
            70.0, 230.0, 760, 6, true, -40.0
        );
    });

    _bus.Subscribe<ItemPickupEvent>([this](const ItemPickupEvent& evt)
    {
        Ivec2 tilePos(evt.tileX, evt.tileY);
        if (tilePos.x < 0 || tilePos.y < 0)
        {
            if (mPlayerPosGetter)
            {
                tilePos = mPlayerPosGetter();
            }
            else
            {
                return;
            }
        }

        spawnFloatingText(evt.itemName, tilePos, {120, 240, 255, 255}, static_cast<Uint32>(FX_DAMAGE_NUMBER_DURATION_MS), false);
        mFaintFades.push_back(FaintFade{
            tilePos,
            SDL_GetTicks(),
            static_cast<Uint32>(FX_PICKUP_SPARKLE_DURATION_MS),
            {120, 240, 255, 255}
        });
        const double wx = tilePos.x * TILE_W + TILE_W * 0.5;
        const double wy = tilePos.y * TILE_H + TILE_H * 0.5;
        spawnBurstParticles(
            wx, wy, 10,
            {140, 245, 255, 255}, {255, 255, 210, 255},
            40.0, 120.0, 420, 4, true, -60.0
        );
    });

    _bus.Subscribe<LevelUpEvent>([this](const LevelUpEvent&)
    {
        if (!mPlayerPosGetter)
        {
            return;
        }
        Ivec2 tilePos = mPlayerPosGetter();
        spawnFloatingText("LEVEL UP!", tilePos, {255, 235, 70, 255}, static_cast<Uint32>(FX_CRIT_NUMBER_DURATION_MS), true);
        const double wx = tilePos.x * TILE_W + TILE_W * 0.5;
        const double wy = tilePos.y * TILE_H + TILE_H * 0.5;
        spawnBurstParticles(
            wx, wy, 26,
            {255, 245, 110, 255}, {255, 180, 70, 255},
            60.0, 200.0, 750, 6, true, -80.0
        );
    });

    _bus.Subscribe<FloorTransitionEvent>([this](const FloorTransitionEvent& evt)
    {
        mFloorTransition.active = true;
        mFloorTransition.label = "B" + std::to_string(evt.currentFloor) + "F";
        mFloorTransition.subLabel = evt.isLastFloor ? "— 最下層 —" : "YOMOSHIBI";
        mFloorTransition.startTime = SDL_GetTicks();
        mFloorTransition.fadeOutMs = (evt.currentFloor > 1) ? static_cast<Uint32>(FX_FLOOR_FADE_OUT_MS) : 0;
        mFloorTransition.holdMs = static_cast<Uint32>(FX_FLOOR_HOLD_MS);
        mFloorTransition.fadeInMs = static_cast<Uint32>(FX_FLOOR_FADE_IN_MS);
    });

    _bus.Subscribe<TrapTriggeredEvent>([this](const TrapTriggeredEvent& evt)
    {
        Ivec2 tilePos(evt.tileX, evt.tileY);
        if (tilePos.x < 0 || tilePos.y < 0)
        {
            if (mPlayerPosGetter)
            {
                tilePos = mPlayerPosGetter();
            }
            else
            {
                return;
            }
        }
        spawnFloatingText(evt.trapName + "!", tilePos, {255, 165, 75, 255}, static_cast<Uint32>(FX_CRIT_NUMBER_DURATION_MS), false);
        const double wx = tilePos.x * TILE_W + TILE_W * 0.5;
        const double wy = tilePos.y * TILE_H + TILE_H * 0.5;

        if (evt.trapType == TRAP_BLAST)
        {
            triggerShake(FX_SHAKE_INTENSITY_BIG_HIT_PX, static_cast<Uint32>(FX_SHAKE_DURATION_BIG_HIT_MS));
            mFaintFades.push_back(FaintFade{
                tilePos,
                SDL_GetTicks(),
                static_cast<Uint32>(FX_RESCUE_BURST_DURATION_MS),
                {255, 110, 45, 255}
            });
            spawnBurstParticles(wx, wy, 30, {255, 220, 70, 255}, {255, 75, 35, 255}, 90.0, 320.0, 620, 7, true, 80.0);
        }
        else if (evt.trapType == TRAP_POISON)
        {
            spawnBurstParticles(wx, wy, 16, {210, 80, 255, 255}, {140, 40, 200, 255}, 40.0, 140.0, 520, 5, true, -50.0);
        }
        else if (evt.trapType == TRAP_SLEEP)
        {
            spawnBurstParticles(wx, wy, 16, {120, 200, 255, 255}, {210, 180, 255, 255}, 30.0, 100.0, 620, 5, true, -40.0);
        }
        else if (evt.trapType == TRAP_WARP)
        {
            spawnBurstParticles(wx, wy, 20, {255, 240, 110, 255}, {150, 230, 255, 255}, 60.0, 190.0, 520, 5, true, 0.0);
        }
    });

    _bus.Subscribe<ShadowNestEvent>([this](const ShadowNestEvent&)
    {
        mBannerAlert.active = true;
        mBannerAlert.text = "闇だまりだ！";
        mBannerAlert.startTime = SDL_GetTicks();
        mBannerAlert.duration = 1650;
        mBannerAlert.color = {255, 95, 65, 255};
        triggerShake(FX_SHAKE_INTENSITY_BIG_HIT_PX, 500);
    });
}

void EffectSystem::spawnBurstParticles(
    double _worldX,
    double _worldY,
    int _count,
    SDL_Color _colorA,
    SDL_Color _colorB,
    double _minSpeed,
    double _maxSpeed,
    Uint32 _durationMs,
    int _size,
    bool _additive,
    double _gravity)
{
    const Uint32 now = SDL_GetTicks();
    for (int i = 0; i < _count; ++i)
    {
        const double angle = randRange(0.0, 2.0 * kPi);
        const double speed = randRange(_minSpeed, _maxSpeed);
        const double t = randRange(0.0, 1.0);
        SDL_Color col{
            static_cast<Uint8>(_colorA.r + (_colorB.r - _colorA.r) * t),
            static_cast<Uint8>(_colorA.g + (_colorB.g - _colorA.g) * t),
            static_cast<Uint8>(_colorA.b + (_colorB.b - _colorA.b) * t),
            255
        };
        Particle p;
        p.x = _worldX + randRange(-14.0, 14.0);
        p.y = _worldY + randRange(-14.0, 14.0);
        p.vx = std::cos(angle) * speed;
        p.vy = std::sin(angle) * speed;
        p.drag = 0.92;
        p.gravity = _gravity;
        p.size = std::max(2, _size + static_cast<int>(randRange(-1.5, 2.5)));
        p.color = col;
        p.additive = _additive;
        p.startTime = now;
        p.duration = static_cast<Uint32>(_durationMs * randRange(0.75, 1.25));
        mParticles.push_back(p);
    }
}

void EffectSystem::spawnSkillVfx(const SkillUsedEvent& _evt)
{
    if (_evt.skillId == SKILL_NONE)
    {
        return;
    }

    Ivec2 origin(_evt.originX, _evt.originY);
    if (origin.x < 0 || origin.y < 0)
    {
        if (!resolveTilePos(_evt.originX, _evt.originY, _evt.userName, origin))
        {
            return;
        }
    }

    const SKILL_ID look = baseSkillLook(static_cast<SKILL_ID>(_evt.skillId));
    const Uint32 now = SDL_GetTicks();
    Uint32 duration = 460;
    if (look == SKILL_EARTH_RUMBLE || look == SKILL_HEAVEN_DRUM || look == SKILL_DAWN_BELL)
    {
        duration = 620;
    }
    else if (look == SKILL_FEATHER_FLURRY || look == SKILL_LULLABY_POLLEN)
    {
        duration = 560;
    }

    mSkillAnims.push_back(SkillAnim{
        look,
        origin,
        _evt.dir,
        std::max(1, _evt.range),
        now,
        duration
    });

    const double ox = origin.x * TILE_W + TILE_W * 0.5;
    const double oy = origin.y * TILE_H + TILE_H * 0.5;
    const Ivec2 step = dirOffset(_evt.dir);
    const double fx = (origin.x + step.x) * TILE_W + TILE_W * 0.5;
    const double fy = (origin.y + step.y) * TILE_H + TILE_H * 0.5;

    switch (look)
    {
    case SKILL_BONFIRE_WAVE:
        for (int s = 1; s <= std::max(1, _evt.range); ++s)
        {
            spawnBurstParticles(ox + step.x * TILE_W * s * 0.75, oy + step.y * TILE_H * s * 0.75,
                8, {255, 225, 70, 255}, {255, 70, 25, 255}, 45.0, 150.0, 480, 6, true, -45.0);
        }
        break;
    case SKILL_TIDE_SPEAR:
        for (int s = 1; s <= std::max(1, _evt.range); ++s)
        {
            spawnBurstParticles(ox + step.x * TILE_W * s * 0.75, oy + step.y * TILE_H * s * 0.75,
                8, {120, 235, 255, 255}, {230, 250, 255, 255}, 55.0, 175.0, 440, 5, true, 60.0);
        }
        break;
    case SKILL_SPARK_NEEDLE:
    case SKILL_HEAVEN_DRUM:
        spawnBurstParticles(ox, oy, 22, {255, 250, 120, 255}, {255, 190, 35, 255}, 90.0, 250.0, 460, 5, true, 0.0);
        triggerShake(4, 180);
        break;
    case SKILL_FROST_RAY:
        for (int s = 1; s <= std::max(1, _evt.range); ++s)
        {
            spawnBurstParticles(ox + step.x * TILE_W * s * 0.75, oy + step.y * TILE_H * s * 0.75,
                7, {180, 245, 255, 255}, {100, 185, 255, 255}, 40.0, 130.0, 500, 5, true, 20.0);
        }
        break;
    case SKILL_INK_BOMB:
        spawnBurstParticles(fx, fy, 18, {215, 95, 255, 255}, {125, 45, 190, 255}, 55.0, 170.0, 520, 6, true, 80.0);
        break;
    case SKILL_DUSK_BREATH:
        for (int s = 1; s <= std::max(1, _evt.range); ++s)
        {
            spawnBurstParticles(ox + step.x * TILE_W * s * 0.75, oy + step.y * TILE_H * s * 0.75,
                8, {185, 115, 255, 255}, {95, 230, 255, 255}, 50.0, 160.0, 480, 6, true, -20.0);
        }
        break;
    case SKILL_EARTH_RUMBLE:
        spawnBurstParticles(ox, oy, 36, {215, 160, 85, 255}, {150, 95, 50, 255}, 110.0, 330.0, 620, 7, false, 180.0);
        triggerShake(FX_SHAKE_INTENSITY_BIG_HIT_PX, 360);
        break;
    case SKILL_LULLABY_POLLEN:
        spawnBurstParticles(ox, oy, 26, {185, 175, 255, 255}, {125, 235, 210, 255}, 60.0, 170.0, 640, 5, true, -35.0);
        break;
    case SKILL_ROOT_SIP:
        spawnBurstParticles(fx, fy, 16, {90, 255, 135, 255}, {195, 255, 110, 255}, 45.0, 140.0, 520, 5, true, -40.0);
        break;
    case SKILL_WARM_LIGHT:
    case SKILL_DAWN_BELL:
        spawnBurstParticles(ox, oy, 24, {120, 255, 175, 255}, {255, 245, 145, 255}, 40.0, 140.0, 640, 5, true, -110.0);
        break;
    case SKILL_TAILWIND:
        spawnBurstParticles(ox, oy, 20, {110, 240, 255, 255}, {235, 255, 255, 255}, 120.0, 260.0, 420, 4, true, 0.0);
        break;
    case SKILL_SELF_BURN:
        spawnBurstParticles(fx, fy, 24, {255, 235, 120, 255}, {255, 80, 60, 255}, 90.0, 260.0, 460, 6, true, 60.0);
        triggerShake(FX_SHAKE_INTENSITY_CRIT_PX, 220);
        break;
    case SKILL_MOON_CUT:
    case SKILL_FEATHER_FLURRY:
    case SKILL_LANTERN_BASH:
    case SKILL_BELL_HAMMER:
    default:
        spawnBurstParticles(fx, fy, 14, {255, 250, 210, 255}, {255, 180, 95, 255}, 70.0, 190.0, 380, 5, true, 40.0);
        break;
    }
}

void EffectSystem::Update()
{
    const Uint32 now = SDL_GetTicks();
    const double dt = (mLastUpdateTick > 0 && now > mLastUpdateTick)
        ? std::min(0.05, static_cast<double>(now - mLastUpdateTick) / 1000.0)
        : (1.0 / 60.0);
    mLastUpdateTick = now;

    // ワールドパーティクル更新
    for (auto& p : mParticles)
    {
        p.x += p.vx * dt;
        p.y += p.vy * dt;
        p.vy += p.gravity * dt;
        p.vx *= p.drag;
        p.vy *= p.drag;
    }
    mParticles.erase(
        std::remove_if(mParticles.begin(), mParticles.end(), [now](const Particle& p)
        {
            return (now - p.startTime) >= p.duration;
        }),
        mParticles.end()
    );

    // 環境ダスト更新
    for (auto& mote : mAmbientMotes)
    {
        mote.x += (mote.vx + std::sin(now * 0.0014 + mote.phase) * 8.0) * dt;
        mote.y += mote.vy * dt;
        if (mote.y < 76.0)
        {
            mote.y = static_cast<double>(SCREEN_HEIGHT - 132);
            mote.x = randRange(0.0, static_cast<double>(SCREEN_WIDTH));
        }
        if (mote.x < 0.0) mote.x += SCREEN_WIDTH;
        if (mote.x > SCREEN_WIDTH) mote.x -= SCREEN_WIDTH;
    }

    mSkillAnims.erase(
        std::remove_if(mSkillAnims.begin(), mSkillAnims.end(), [now](const SkillAnim& sa)
        {
            return (now - sa.startTime) >= sa.duration;
        }),
        mSkillAnims.end()
    );

    mAbilityToasts.erase(
        std::remove_if(mAbilityToasts.begin(), mAbilityToasts.end(), [now](const AbilityToast& at)
        {
            return (now - at.startTime) >= at.duration;
        }),
        mAbilityToasts.end()
    );

    mFloatingTexts.erase(
        std::remove_if(mFloatingTexts.begin(), mFloatingTexts.end(), [now](const FloatingText& ft)
        {
            return (now - ft.startTime) >= ft.duration;
        }),
        mFloatingTexts.end()
    );

    mHitFlashes.erase(
        std::remove_if(mHitFlashes.begin(), mHitFlashes.end(), [now](const HitFlash& hf)
        {
            return (now - hf.startTime) >= hf.duration;
        }),
        mHitFlashes.end()
    );

    mFaintFades.erase(
        std::remove_if(mFaintFades.begin(), mFaintFades.end(), [now](const FaintFade& ff)
        {
            return (now - ff.startTime) >= ff.duration;
        }),
        mFaintFades.end()
    );

    if (mFloorTransition.active)
    {
        Uint32 total = mFloorTransition.fadeOutMs + mFloorTransition.holdMs + mFloorTransition.fadeInMs;
        if ((now - mFloorTransition.startTime) >= total)
        {
            mFloorTransition.active = false;
        }
    }

    if (mBannerAlert.active && (now - mBannerAlert.startTime) >= mBannerAlert.duration)
    {
        mBannerAlert.active = false;
    }

    if (mShakeDuration > 0 && (now - mShakeStartTime) < mShakeDuration)
    {
        Uint32 elapsed = now - mShakeStartTime;
        double decay = 1.0 - (static_cast<double>(elapsed) / static_cast<double>(mShakeDuration));
        double phase = static_cast<double>(elapsed) * 0.19;
        mShakeOffset.x = static_cast<int>(std::round(std::sin(phase * 2.7) * mShakeIntensity * decay));
        mShakeOffset.y = static_cast<int>(std::round(std::cos(phase * 3.1) * mShakeIntensity * decay));
    }
    else
    {
        mShakeDuration = 0;
        mShakeOffset = Ivec2(0, 0);
    }
}

void EffectSystem::renderSkillAnim(SDL_Renderer* _renderer, const SkillAnim& _anim, const SDL_Rect& _camera, Uint32 _now) const
{
    const double progress = std::clamp(static_cast<double>(_now - _anim.startTime) / static_cast<double>(_anim.duration), 0.0, 1.0);
    const double fade = (progress < 0.7) ? 1.0 : (1.0 - progress) / 0.3;
    const Uint8 alpha = static_cast<Uint8>(std::clamp(235.0 * fade, 0.0, 255.0));

    const int ox = _anim.originTile.x * TILE_W - _camera.x + TILE_W / 2;
    const int oy = _anim.originTile.y * TILE_H - _camera.y + TILE_H / 2;
    const Ivec2 step = dirOffset(_anim.dir);
    const int fx = ox + step.x * TILE_W;
    const int fy = oy + step.y * TILE_H;

    SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_ADD);

    switch (_anim.skillId)
    {
    case SKILL_BONFIRE_WAVE:
    case SKILL_TIDE_SPEAR:
    case SKILL_FROST_RAY:
    case SKILL_DUSK_BREATH:
    {
        const double reach = std::min(1.0, progress * 2.4);
        const int ex = ox + static_cast<int>(step.x * TILE_W * _anim.range * reach);
        const int ey = oy + static_cast<int>(step.y * TILE_H * _anim.range * reach);

        SDL_Color outer{255, 110, 30, alpha};
        SDL_Color inner{255, 240, 140, alpha};
        if (_anim.skillId == SKILL_TIDE_SPEAR)
        {
            outer = {45, 165, 255, alpha};
            inner = {210, 250, 255, alpha};
        }
        else if (_anim.skillId == SKILL_FROST_RAY)
        {
            outer = {95, 210, 255, alpha};
            inner = {235, 252, 255, alpha};
        }
        else if (_anim.skillId == SKILL_DUSK_BREATH)
        {
            outer = {175, 75, 255, alpha};
            inner = {145, 240, 255, alpha};
        }

        SDL_SetRenderDrawColor(_renderer, outer.r, outer.g, outer.b, static_cast<Uint8>(alpha * 0.7));
        drawThickLine(_renderer, ox, oy, ex, ey, 16);
        SDL_SetRenderDrawColor(_renderer, inner.r, inner.g, inner.b, alpha);
        drawThickLine(_renderer, ox, oy, ex, ey, 6);

        // 先端フレア
        drawFilledCircleApprox(_renderer, ex, ey, static_cast<int>(20.0 * (1.0 - progress * 0.4)));
        break;
    }

    case SKILL_SPARK_NEEDLE:
    {
        const int ex = ox + step.x * TILE_W * _anim.range;
        const int ey = oy + step.y * TILE_H * _anim.range;
        SDL_SetRenderDrawColor(_renderer, 255, 210, 45, alpha);
        drawLightningBolt(_renderer, ox, oy, ex, ey, 10, 18, _now / 35);
        SDL_SetRenderDrawColor(_renderer, 255, 255, 210, alpha);
        drawLightningBolt(_renderer, ox, oy, ex, ey, 10, 10, _now / 35 + 7);
        break;
    }

    case SKILL_HEAVEN_DRUM:
    {
        const int ringR = static_cast<int>(28.0 + progress * (TILE_W * 1.15));
        SDL_SetRenderDrawColor(_renderer, 255, 225, 65, static_cast<Uint8>(alpha * 0.85));
        drawRingApprox(_renderer, ox, oy, ringR, 4);
        for (int dy = -1; dy <= 1; ++dy)
        {
            for (int dx = -1; dx <= 1; ++dx)
            {
                if (dx == 0 && dy == 0) continue;
                const int tx = ox + dx * TILE_W;
                const int ty = oy + dy * TILE_H;
                SDL_SetRenderDrawColor(_renderer, 255, 240, 100, alpha);
                drawLightningBolt(_renderer, ox, oy, tx, ty, 6, 14, _now / 40 + static_cast<Uint32>((dy + 2) * 5 + dx));
            }
        }
        break;
    }

    case SKILL_EARTH_RUMBLE:
    {
        const int r1 = static_cast<int>(24.0 + progress * (TILE_W * 2.25));
        const int r2 = static_cast<int>(12.0 + std::max(0.0, progress - 0.18) * (TILE_W * 2.1));
        SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(_renderer, 235, 165, 75, alpha);
        drawRingApprox(_renderer, ox, oy, r1, 5);
        if (r2 > 14)
        {
            SDL_SetRenderDrawColor(_renderer, 255, 215, 125, static_cast<Uint8>(alpha * 0.8));
            drawRingApprox(_renderer, ox, oy, r2, 3);
        }
        break;
    }

    case SKILL_LULLABY_POLLEN:
    {
        const int r = static_cast<int>(26.0 + progress * (TILE_W * 1.1));
        SDL_SetRenderDrawColor(_renderer, 165, 175, 255, static_cast<Uint8>(alpha * 0.7));
        drawRingApprox(_renderer, ox, oy, r, 4);
        drawRingApprox(_renderer, ox, oy, std::max(8, r - 24), 2);
        break;
    }

    case SKILL_INK_BOMB:
    {
        const int px = ox + static_cast<int>(step.x * TILE_W * _anim.range * progress);
        const int py = oy + static_cast<int>(step.y * TILE_H * _anim.range * progress);
        SDL_SetRenderDrawColor(_renderer, 195, 70, 245, alpha);
        drawFilledCircleApprox(_renderer, px, py, 16);
        SDL_SetRenderDrawColor(_renderer, 245, 175, 255, alpha);
        drawFilledCircleApprox(_renderer, px - 4, py - 4, 7);
        break;
    }

    case SKILL_ROOT_SIP:
    {
        // 敵位置から術者へ戻るエネルギーオーブ
        for (int i = 0; i < 4; ++i)
        {
            const double t = std::clamp(progress * 1.25 - i * 0.1, 0.0, 1.0);
            const double orbX = fx + (ox - fx) * t + std::sin(t * kPi * 2.0 + i) * 16.0;
            const double orbY = fy + (oy - fy) * t + std::cos(t * kPi * 2.0 + i) * 16.0;
            SDL_SetRenderDrawColor(_renderer, 95, 255, 140, alpha);
            drawFilledCircleApprox(_renderer, static_cast<int>(orbX), static_cast<int>(orbY), 8);
        }
        break;
    }

    case SKILL_WARM_LIGHT:
    case SKILL_DAWN_BELL:
    {
        const int pillarW = static_cast<int>(56.0 * (1.0 - progress * 0.45));
        const int pillarH = static_cast<int>(110.0 + progress * 45.0);
        SDL_Rect pillar{ox - pillarW / 2, oy - pillarH + 28, pillarW, pillarH};
        SDL_SetRenderDrawColor(_renderer, 110, 255, 165, static_cast<Uint8>(alpha * 0.45));
        SDL_RenderFillRect(_renderer, &pillar);
        SDL_SetRenderDrawColor(_renderer, 255, 245, 140, alpha);
        drawRingApprox(_renderer, ox, oy, static_cast<int>(18.0 + progress * 64.0), 3);
        if (_anim.skillId == SKILL_DAWN_BELL)
        {
            drawRingApprox(_renderer, ox, oy, static_cast<int>(12.0 + progress * 125.0), 2);
        }
        break;
    }

    case SKILL_TAILWIND:
    {
        SDL_SetRenderDrawColor(_renderer, 110, 240, 255, alpha);
        drawRingApprox(_renderer, ox, oy, static_cast<int>(20.0 + progress * 72.0), 3);
        for (int i = -2; i <= 2; ++i)
        {
            const int yOff = i * 14;
            const int xShift = static_cast<int>((progress - 0.5) * 80.0);
            SDL_RenderDrawLine(_renderer, ox - 40 + xShift, oy + yOff, ox + 40 + xShift, oy + yOff);
        }
        break;
    }

    case SKILL_FEATHER_FLURRY:
    {
        for (int h = 0; h < 3; ++h)
        {
            const double localP = (progress - h * 0.22) / 0.45;
            if (localP < 0.0 || localP > 1.0) continue;
            const Uint8 hAlpha = static_cast<Uint8>(255.0 * (1.0 - localP));
            const int off = (h - 1) * 16;
            SDL_SetRenderDrawColor(_renderer, 255, 245, 175, hAlpha);
            drawThickLine(_renderer, fx - 32 + off, fy - 28, fx + 32 + off, fy + 28, 4);
        }
        break;
    }

    case SKILL_MOON_CUT:
    {
        SDL_SetRenderDrawColor(_renderer, 255, 110, 90, alpha);
        drawThickLine(_renderer, fx - 42, fy - 38, fx + 42, fy + 38, 7);
        SDL_SetRenderDrawColor(_renderer, 255, 245, 155, alpha);
        drawThickLine(_renderer, fx + 42, fy - 38, fx - 42, fy + 38, 5);
        break;
    }

    case SKILL_LANTERN_BASH:
    case SKILL_BELL_HAMMER:
    case SKILL_SELF_BURN:
    default:
    {
        const int r = static_cast<int>(16.0 + progress * 56.0);
        const SDL_Color col = (_anim.skillId == SKILL_SELF_BURN)
            ? SDL_Color{255, 130, 60, alpha}
            : SDL_Color{255, 230, 145, alpha};
        SDL_SetRenderDrawColor(_renderer, col.r, col.g, col.b, alpha);
        drawRingApprox(_renderer, fx, fy, r, 4);
        drawThickLine(_renderer, fx - 26, fy - 26, fx + 26, fy + 26, 3);
        drawThickLine(_renderer, fx + 26, fy - 26, fx - 26, fy + 26, 3);
        break;
    }
    }

    SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE);
}

void EffectSystem::RenderWorld(SDL_Renderer* _renderer, const SDL_Rect& _camera)
{
    if (!_renderer)
    {
        return;
    }

    Uint32 now = SDL_GetTicks();

    // 1. 気絶フェードアウト・見つけた演出/道具スパークル
    for (const auto& ff : mFaintFades)
    {
        double progress = std::clamp(static_cast<double>(now - ff.startTime) / static_cast<double>(ff.duration), 0.0, 1.0);
        int centerX = ff.tilePos.x * TILE_W - _camera.x + TILE_W / 2;
        int centerY = ff.tilePos.y * TILE_H - _camera.y + TILE_H / 2 - static_cast<int>(progress * 18.0);

        Uint8 alpha = static_cast<Uint8>(190.0 * (1.0 - progress));
        int radius = static_cast<int>(16.0 + progress * 38.0);

        SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_ADD);
        SDL_SetRenderDrawColor(_renderer, ff.color.r, ff.color.g, ff.color.b, static_cast<Uint8>(alpha * 0.65));
        drawFilledCircleApprox(_renderer, centerX, centerY, radius);
        SDL_SetRenderDrawColor(_renderer, 255, 255, 255, alpha);
        drawRingApprox(_renderer, centerX, centerY, radius + 6, 2);
        SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE);
    }

    // 2. 灯技固有VFXアニメーション
    for (const auto& anim : mSkillAnims)
    {
        renderSkillAnim(_renderer, anim, _camera, now);
    }

    // 3. 物理パーティクル（炎・火花・水飛沫・回復光など）
    for (const auto& p : mParticles)
    {
        const double progress = std::clamp(static_cast<double>(now - p.startTime) / static_cast<double>(p.duration), 0.0, 1.0);
        const Uint8 alpha = static_cast<Uint8>(std::clamp(245.0 * (1.0 - progress), 0.0, 255.0));
        const int sz = std::max(1, static_cast<int>(std::round(p.size * (1.0 - progress * 0.55))));
        const int sx = static_cast<int>(std::round(p.x)) - _camera.x;
        const int sy = static_cast<int>(std::round(p.y)) - _camera.y;

        if (sx < -20 || sx > SCREEN_WIDTH + 20 || sy < -20 || sy > SCREEN_HEIGHT + 20)
        {
            continue;
        }

        SDL_SetRenderDrawBlendMode(_renderer, p.additive ? SDL_BLENDMODE_ADD : SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(_renderer, p.color.r, p.color.g, p.color.b, alpha);
        SDL_Rect rect{sx - sz / 2, sy - sz / 2, sz, sz};
        SDL_RenderFillRect(_renderer, &rect);
    }
    SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE);

    // 4. 被弾キャラクターの白/赤ヒットフラッシュ＋斬撃
    for (const auto& hf : mHitFlashes)
    {
        double progress = std::clamp(static_cast<double>(now - hf.startTime) / static_cast<double>(hf.duration), 0.0, 1.0);
        SDL_Rect spriteRect = {
            hf.tilePos.x * TILE_W - _camera.x + TILE_W / 4,
            hf.tilePos.y * TILE_H - _camera.y + TILE_H / 4,
            SPRITE_CHAR_WIDTH,
            SPRITE_CHAR_HEIGHT
        };

        if (progress < 0.35)
        {
            double localT = progress / 0.35;
            Uint8 whiteAlpha = static_cast<Uint8>(215.0 * (1.0 - localT * 0.4));
            SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_ADD);
            SDL_SetRenderDrawColor(_renderer, 255, 255, 255, whiteAlpha);
            SDL_RenderFillRect(_renderer, &spriteRect);

            SDL_SetRenderDrawColor(_renderer, 255, hf.isCritical ? 240 : 255, hf.isCritical ? 110 : 255, 255);
            drawThickLine(_renderer, spriteRect.x + 4, spriteRect.y + 4, spriteRect.x + spriteRect.w - 4, spriteRect.y + spriteRect.h - 4, hf.isCritical ? 5 : 3);
            if (hf.isCritical)
            {
                drawThickLine(_renderer, spriteRect.x + spriteRect.w - 4, spriteRect.y + 4, spriteRect.x + 4, spriteRect.y + spriteRect.h - 4, 5);
            }
        }
        else
        {
            double localT = (progress - 0.35) / 0.65;
            Uint8 redAlpha = static_cast<Uint8>(175.0 * (1.0 - localT));
            SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(_renderer, 255, 45, 45, redAlpha);
            SDL_RenderFillRect(_renderer, &spriteRect);
        }
        SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE);
    }

    // 5. 浮遊ダメージ・回復数値
    TTF_Font* normalFont = getEffectFont(FX_FONT_SIZE_NORMAL);
    TTF_Font* critFont = getEffectFont(FX_FONT_SIZE_CRIT);

    for (const auto& ft : mFloatingTexts)
    {
        double progress = std::clamp(static_cast<double>(now - ft.startTime) / static_cast<double>(ft.duration), 0.0, 1.0);
        double easeOut = 1.0 - (1.0 - progress) * (1.0 - progress);
        int riseY = static_cast<int>(easeOut * FX_FLOAT_RISE_PX);

        Uint8 alpha = 255;
        if (progress > 0.55)
        {
            double fadeT = (progress - 0.55) / 0.45;
            alpha = static_cast<Uint8>(std::clamp(255.0 * (1.0 - fadeT), 0.0, 255.0));
        }

        int screenX = ft.tilePos.x * TILE_W - _camera.x + TILE_W / 2;
        int screenY = ft.tilePos.y * TILE_H - _camera.y + TILE_H / 4 - riseY - ft.initialOffsetY;

        TTF_Font* font = ft.isLarge ? (critFont ? critFont : normalFont) : normalFont;
        drawOutlinedText(_renderer, font, ft.text, screenX, screenY, ft.color, alpha);
    }
}

void EffectSystem::RenderOverlay(SDL_Renderer* _renderer, bool _noticesOnly)
{
    if (!_renderer)
    {
        return;
    }

    const Uint32 now = SDL_GetTicks();

    // 1. ダンジョン環境ダスト（神秘的な光の粒）＆ソフトビネット
    SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_ADD);
    for (const auto& mote : mAmbientMotes)
    {
        if (_noticesOnly)
        {
            break;
        }
        const double pulse = 0.55 + 0.45 * std::sin(now * 0.003 + mote.phase);
        const Uint8 a = static_cast<Uint8>(55.0 * pulse);
        if (mote.warm)
        {
            SDL_SetRenderDrawColor(_renderer, 255, 225, 130, a);
        }
        else
        {
            SDL_SetRenderDrawColor(_renderer, 125, 225, 255, a);
        }
        SDL_Rect r{static_cast<int>(mote.x), static_cast<int>(mote.y), mote.size, mote.size};
        SDL_RenderFillRect(_renderer, &r);
    }
    SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE);

    // 2. 気質発動カットイン（画面右上にスライドイン）
    if (!mAbilityToasts.empty())
    {
        TTF_Font* toastFont = getEffectFont(16);
        int baseY = _noticesOnly ? 300 : 86;
        for (const auto& toast : mAbilityToasts)
        {
            const double p = std::clamp(static_cast<double>(now - toast.startTime) / static_cast<double>(toast.duration), 0.0, 1.0);
            double slide = 1.0;
            if (p < 0.14)
            {
                slide = p / 0.14;
            }
            else if (p > 0.78)
            {
                slide = (1.0 - p) / 0.22;
            }
            const double ease = 1.0 - (1.0 - slide) * (1.0 - slide);
            const Uint8 alpha = static_cast<Uint8>(std::clamp(245.0 * ease, 0.0, 255.0));

            constexpr int W = 250;
            constexpr int H = 40;
            const int x = SCREEN_WIDTH - static_cast<int>((W + 12) * ease);

            SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_BLEND);
            SDL_Rect bg{x, baseY, W, H};
            SDL_SetRenderDrawColor(_renderer, 16, 22, 38, static_cast<Uint8>(alpha * 0.88));
            SDL_RenderFillRect(_renderer, &bg);
            SDL_Rect accent{x, baseY, 6, H};
            SDL_SetRenderDrawColor(_renderer, toast.accentColor.r, toast.accentColor.g, toast.accentColor.b, alpha);
            SDL_RenderFillRect(_renderer, &accent);
            SDL_SetRenderDrawColor(_renderer, toast.accentColor.r, toast.accentColor.g, toast.accentColor.b, static_cast<Uint8>(alpha * 0.85));
            SDL_RenderDrawRect(_renderer, &bg);
            SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE);

            drawLeftText(_renderer, toastFont, toast.title, x + 14, baseY + 11, toast.accentColor, alpha);
            baseY += H + 6;
        }
    }

    // 3. 闇だまり警告バナー
    if (mBannerAlert.active && mBannerAlert.duration > 0)
    {
        Uint32 elapsed = now - mBannerAlert.startTime;
        double progress = std::clamp(static_cast<double>(elapsed) / static_cast<double>(mBannerAlert.duration), 0.0, 1.0);
        double alphaFactor = (progress < 0.7) ? 1.0 : std::clamp((1.0 - progress) / 0.3, 0.0, 1.0);
        Uint8 textAlpha = static_cast<Uint8>(255.0 * alphaFactor);
        Uint8 bgAlpha = static_cast<Uint8>(175.0 * alphaFactor);

        SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(_renderer, 90, 12, 16, bgAlpha);
        SDL_Rect bannerRect = {0, SCREEN_HEIGHT / 2 - 48, SCREEN_WIDTH, 96};
        SDL_RenderFillRect(_renderer, &bannerRect);

        SDL_SetRenderDrawColor(_renderer, 255, 195, 75, textAlpha);
        SDL_Rect topStripe = {0, SCREEN_HEIGHT / 2 - 48, SCREEN_WIDTH, 4};
        SDL_Rect botStripe = {0, SCREEN_HEIGHT / 2 + 44, SCREEN_WIDTH, 4};
        SDL_RenderFillRect(_renderer, &topStripe);
        SDL_RenderFillRect(_renderer, &botStripe);

        TTF_Font* bannerFont = getEffectFont(FX_FONT_SIZE_FLOOR);
        drawOutlinedText(_renderer, bannerFont, mBannerAlert.text, SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2, mBannerAlert.color, textAlpha);
        SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE);
    }

    if (!mFloorTransition.active || _noticesOnly)
    {
        return;
    }

    Uint32 elapsed = now - mFloorTransition.startTime;
    Uint8 bgAlpha = 0;
    Uint8 textAlpha = 0;

    if (elapsed < mFloorTransition.fadeOutMs)
    {
        double t = static_cast<double>(elapsed) / static_cast<double>(mFloorTransition.fadeOutMs);
        bgAlpha = static_cast<Uint8>(255.0 * t);
        textAlpha = static_cast<Uint8>(255.0 * std::clamp((t - 0.4) / 0.6, 0.0, 1.0));
    }
    else if (elapsed < mFloorTransition.fadeOutMs + mFloorTransition.holdMs)
    {
        bgAlpha = 255;
        textAlpha = 255;
    }
    else
    {
        Uint32 fadeInElapsed = elapsed - mFloorTransition.fadeOutMs - mFloorTransition.holdMs;
        double t = std::clamp(static_cast<double>(fadeInElapsed) / static_cast<double>(mFloorTransition.fadeInMs), 0.0, 1.0);
        bgAlpha = static_cast<Uint8>(255.0 * (1.0 - t));
        textAlpha = bgAlpha;
    }

    SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(_renderer, 8, 12, 22, bgAlpha);
    SDL_Rect fullScreen = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
    SDL_RenderFillRect(_renderer, &fullScreen);

    if (textAlpha > 0)
    {
        SDL_SetRenderDrawColor(_renderer, 255, 225, 110, textAlpha);
        SDL_Rect topLine = {SCREEN_WIDTH / 2 - 140, SCREEN_HEIGHT / 2 - 42, 280, 2};
        SDL_Rect botLine = {SCREEN_WIDTH / 2 - 140, SCREEN_HEIGHT / 2 + 36, 280, 3};
        SDL_RenderFillRect(_renderer, &topLine);
        SDL_RenderFillRect(_renderer, &botLine);

        TTF_Font* floorFont = getEffectFont(FX_FONT_SIZE_FLOOR);
        TTF_Font* subFont = getEffectFont(18);
        drawOutlinedText(_renderer, floorFont, mFloorTransition.label, SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 - 6, {255, 255, 255, 255}, textAlpha);
        if (!mFloorTransition.subLabel.empty())
        {
            drawOutlinedText(_renderer, subFont, mFloorTransition.subLabel, SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 + 56, {255, 225, 130, 255}, textAlpha);
        }
    }

    SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE);
}

void EffectSystem::Reset()
{
    mFloatingTexts.clear();
    mHitFlashes.clear();
    mFaintFades.clear();
    mParticles.clear();
    mSkillAnims.clear();
    mAbilityToasts.clear();
    mFloorTransition.active = false;
    mBannerAlert.active = false;
    mShakeDuration = 0;
    mShakeIntensity = 0;
    mShakeOffset = Ivec2(0, 0);
}

void EffectSystem::spawnFloatingText(const std::string& _text, Ivec2 _tilePos, SDL_Color _color, Uint32 _duration, bool _isLarge)
{
    Uint32 now = SDL_GetTicks();
    int overlapCount = 0;
    for (const auto& ft : mFloatingTexts)
    {
        if (ft.tilePos == _tilePos && (now - ft.startTime) < 350)
        {
            overlapCount++;
        }
    }

    mFloatingTexts.push_back(FloatingText{
        _text,
        _tilePos,
        _color,
        now,
        _duration,
        _isLarge,
        overlapCount * 22
    });
}

void EffectSystem::triggerShake(int _intensityPx, Uint32 _durationMs)
{
    Uint32 now = SDL_GetTicks();
    if (mShakeDuration > 0 && (now - mShakeStartTime) < mShakeDuration && mShakeIntensity > _intensityPx)
    {
        return;
    }

    mShakeStartTime = now;
    mShakeDuration = _durationMs;
    mShakeIntensity = _intensityPx;
}

bool EffectSystem::resolveTilePos(int _tileX, int _tileY, const std::string& _name, Ivec2& _outPos, bool* _outIsPlayer) const
{
    if (_tileX >= 0 && _tileY >= 0)
    {
        _outPos = Ivec2(_tileX, _tileY);
        return true;
    }

    if (mTargetResolver)
    {
        bool isPlayer = false;
        if (mTargetResolver(_name, _outPos, isPlayer))
        {
            if (_outIsPlayer)
            {
                *_outIsPlayer = isPlayer;
            }
            return true;
        }
    }

    return false;
}

TTF_Font* EffectSystem::getEffectFont(int _ptSize) const
{
    if (mResources)
    {
        TTF_Font* font = mResources->GetFont("JF-Dot-K14B.ttf", _ptSize);
        if (font)
        {
            return font;
        }
    }
    return gFontB ? gFontB : gFontN;
}
