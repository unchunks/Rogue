#include "UI/EffectSystem.h"

#include <algorithm>
#include <cmath>

extern TTF_Font* gFontN;
extern TTF_Font* gFontB;

namespace
{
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
} // namespace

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

        // ヒットフラッシュ
        mHitFlashes.push_back(HitFlash{
            tilePos,
            now,
            static_cast<Uint32>(FX_HIT_FLASH_DURATION_MS),
            isCrit
        });

        // 敵撃破時の気絶フェードアウト演出
        if (evt.defenderDied && !targetIsPlayer)
        {
            mFaintFades.push_back(FaintFade{
                tilePos,
                now,
                static_cast<Uint32>(FX_FAINT_FADE_DURATION_MS),
                {255, 220, 200, 255}
            });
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

        SDL_Color healColor = {80, 255, 115, 255};
        spawnFloatingText("+" + std::to_string(evt.amount), tilePos, healColor, static_cast<Uint32>(FX_DAMAGE_NUMBER_DURATION_MS), false);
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

        spawnFloatingText("救助!", tilePos, {255, 225, 60, 255}, static_cast<Uint32>(FX_CRIT_NUMBER_DURATION_MS), true);
        mFaintFades.push_back(FaintFade{
            tilePos,
            SDL_GetTicks(),
            static_cast<Uint32>(FX_RESCUE_BURST_DURATION_MS),
            {255, 230, 90, 255}
        });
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
    });

    _bus.Subscribe<LevelUpEvent>([this](const LevelUpEvent&)
    {
        if (!mPlayerPosGetter)
        {
            return;
        }
        Ivec2 tilePos = mPlayerPosGetter();
        spawnFloatingText("LEVEL UP!", tilePos, {255, 235, 70, 255}, static_cast<Uint32>(FX_CRIT_NUMBER_DURATION_MS), true);
    });

    _bus.Subscribe<FloorTransitionEvent>([this](const FloorTransitionEvent& evt)
    {
        mFloorTransition.active = true;
        mFloorTransition.label = "B" + std::to_string(evt.currentFloor) + "F";
        mFloorTransition.startTime = SDL_GetTicks();
        // 1階への初期突入は黒からフェードイン、階段移動は黒へフェードして戻る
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
        if (evt.trapType == TRAP_BLAST)
        {
            triggerShake(FX_SHAKE_INTENSITY_BIG_HIT_PX, static_cast<Uint32>(FX_SHAKE_DURATION_BIG_HIT_MS));
            mFaintFades.push_back(FaintFade{
                tilePos,
                SDL_GetTicks(),
                static_cast<Uint32>(FX_RESCUE_BURST_DURATION_MS),
                {255, 110, 45, 255}
            });
        }
    });

    _bus.Subscribe<MonsterHouseEvent>([this](const MonsterHouseEvent&)
    {
        mBannerAlert.active = true;
        mBannerAlert.text = "モンスターハウスだ！";
        mBannerAlert.startTime = SDL_GetTicks();
        mBannerAlert.duration = 1500;
        mBannerAlert.color = {255, 85, 55, 255};
        triggerShake(FX_SHAKE_INTENSITY_BIG_HIT_PX, 450);
    });
}

void EffectSystem::Update()
{
    Uint32 now = SDL_GetTicks();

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

void EffectSystem::RenderWorld(SDL_Renderer* _renderer, const SDL_Rect& _camera)
{
    if (!_renderer)
    {
        return;
    }

    Uint32 now = SDL_GetTicks();

    // 1. 気絶フェードアウト・救助/アイテムスパークル
    for (const auto& ff : mFaintFades)
    {
        double progress = std::clamp(static_cast<double>(now - ff.startTime) / static_cast<double>(ff.duration), 0.0, 1.0);
        int centerX = ff.tilePos.x * TILE_W - _camera.x + TILE_W / 2;
        int centerY = ff.tilePos.y * TILE_H - _camera.y + TILE_H / 2 - static_cast<int>(progress * 18.0);

        Uint8 alpha = static_cast<Uint8>(190.0 * (1.0 - progress));
        int radius = static_cast<int>(16.0 + progress * 34.0);

        SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(_renderer, ff.color.r, ff.color.g, ff.color.b, alpha);
        drawFilledCircleApprox(_renderer, centerX, centerY, radius);
        SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE);
    }

    // 2. 被弾キャラクターの白/赤ヒットフラッシュ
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

            // 斬撃ライン（会心時はさらに太く強調）
            SDL_SetRenderDrawColor(_renderer, 255, hf.isCritical ? 240 : 255, hf.isCritical ? 120 : 255, 255);
            SDL_RenderDrawLine(_renderer, spriteRect.x + 6, spriteRect.y + 6, spriteRect.x + spriteRect.w - 6, spriteRect.y + spriteRect.h - 6);
            if (hf.isCritical)
            {
                SDL_RenderDrawLine(_renderer, spriteRect.x + spriteRect.w - 6, spriteRect.y + 6, spriteRect.x + 6, spriteRect.y + spriteRect.h - 6);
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

    // 3. 浮遊ダメージ・回復数値
    TTF_Font* normalFont = getEffectFont(FX_FONT_SIZE_NORMAL);
    TTF_Font* critFont = getEffectFont(FX_FONT_SIZE_CRIT);

    for (const auto& ft : mFloatingTexts)
    {
        double progress = std::clamp(static_cast<double>(now - ft.startTime) / static_cast<double>(ft.duration), 0.0, 1.0);
        // 序盤でスッと浮き、後半で減速してフェードアウト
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

void EffectSystem::RenderOverlay(SDL_Renderer* _renderer)
{
    if (!_renderer)
    {
        return;
    }

    if (mBannerAlert.active && mBannerAlert.duration > 0)
    {
        Uint32 elapsed = SDL_GetTicks() - mBannerAlert.startTime;
        double progress = std::clamp(static_cast<double>(elapsed) / static_cast<double>(mBannerAlert.duration), 0.0, 1.0);
        double alphaFactor = (progress < 0.7) ? 1.0 : std::clamp((1.0 - progress) / 0.3, 0.0, 1.0);
        Uint8 textAlpha = static_cast<Uint8>(255.0 * alphaFactor);
        Uint8 bgAlpha = static_cast<Uint8>(145.0 * alphaFactor);

        SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(_renderer, 80, 10, 10, bgAlpha);
        SDL_Rect bannerRect = {0, SCREEN_HEIGHT / 2 - 44, SCREEN_WIDTH, 88};
        SDL_RenderFillRect(_renderer, &bannerRect);

        TTF_Font* bannerFont = getEffectFont(FX_FONT_SIZE_FLOOR);
        drawOutlinedText(_renderer, bannerFont, mBannerAlert.text, SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2, mBannerAlert.color, textAlpha);
        SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE);
    }

    if (!mFloorTransition.active)
    {
        return;
    }

    Uint32 elapsed = SDL_GetTicks() - mFloorTransition.startTime;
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
    SDL_SetRenderDrawColor(_renderer, 0, 0, 0, bgAlpha);
    SDL_Rect fullScreen = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
    SDL_RenderFillRect(_renderer, &fullScreen);

    if (textAlpha > 0)
    {
        // 中央の装飾ライン
        SDL_SetRenderDrawColor(_renderer, 255, 225, 110, textAlpha);
        SDL_Rect lineRect = {SCREEN_WIDTH / 2 - 110, SCREEN_HEIGHT / 2 + 28, 220, 3};
        SDL_RenderFillRect(_renderer, &lineRect);

        TTF_Font* floorFont = getEffectFont(FX_FONT_SIZE_FLOOR);
        drawOutlinedText(_renderer, floorFont, mFloorTransition.label, SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 - 8, {255, 255, 255, 255}, textAlpha);
    }

    SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE);
}

void EffectSystem::Reset()
{
    mFloatingTexts.clear();
    mHitFlashes.clear();
    mFaintFades.clear();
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
    // すでに強い揺れが継続中なら弱い揺れで上書きしない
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
