#pragma once

#include <functional>
#include <string>
#include <vector>

#include <SDL.h>
#include <SDL_ttf.h>

#include "Core/EventBus.h"
#include "Core/GameEvents.h"
#include "Core/ResourceManager.h"
#include "GenerateDungeon/Const.h"
#include "../../Ivec2.h"

/// @brief EventBusを購読してダンジョン内の視覚演出（わざVFX・パーティクル・特性カットイン・ダメージ数値・ヒットフラッシュ・画面揺れ・階遷移フェード）を描画するシステム
class EffectSystem
{
public:
    using TargetResolver = std::function<bool(const std::string& _name, Ivec2& _outTilePos, bool& _outIsPlayer)>;
    using PlayerPosGetter = std::function<Ivec2()>;

    EffectSystem();
    ~EffectSystem() = default;

    /// @brief フォント取得用のResourceManagerを設定する
    void SetResources(ResourceManager* _resources);

    /// @brief イベントにタイル座標が無い場合の名前解決コールバックを設定する
    void SetTargetResolver(TargetResolver _resolver);

    /// @brief プレイヤー現在位置取得コールバックを設定する
    void SetPlayerPosGetter(PlayerPosGetter _getter);

    /// @brief EventBusの各種イベントを購読する
    void SubscribeTo(EventBus& _bus);

    /// @brief 経過時間に基づき全エフェクトを更新する（非ブロッキング）
    void Update();

    /// @brief 現在の画面揺れカメラオフセットを返す
    Ivec2 GetShakeOffset() const { return mShakeOffset; }

    /// @brief ワールド座標系エフェクト（わざVFX・パーティクル・ヒットフラッシュ・気絶フェード・浮遊数値）を描画する
    void RenderWorld(SDL_Renderer* _renderer, const SDL_Rect& _camera);

    /// @brief スクリーンオーバーレイ（環境ダスト・ビネット・特性カットイン・モンスターハウス警告・階層遷移フェード）を描画する
    /// @param _noticesOnly 3D表示用。ダストと階層遷移を省き、カットインと警告だけを描く
    void RenderOverlay(SDL_Renderer* _renderer, bool _noticesOnly = false);

    /// @brief 進行中の全エフェクトをクリアする
    void Reset();

private:
    struct FloatingText
    {
        std::string text;
        Ivec2 tilePos;
        SDL_Color color;
        Uint32 startTime = 0;
        Uint32 duration = 0;
        bool isLarge = false;
        int initialOffsetY = 0;
    };

    struct HitFlash
    {
        Ivec2 tilePos;
        Uint32 startTime = 0;
        Uint32 duration = 0;
        bool isCritical = false;
    };

    struct FaintFade
    {
        Ivec2 tilePos;
        Uint32 startTime = 0;
        Uint32 duration = 0;
        SDL_Color color;
    };

    struct Particle
    {
        double x = 0.0;
        double y = 0.0;
        double vx = 0.0;
        double vy = 0.0;
        double drag = 0.94;
        double gravity = 0.0;
        int size = 4;
        SDL_Color color{255, 255, 255, 255};
        bool additive = true;
        Uint32 startTime = 0;
        Uint32 duration = 400;
    };

    struct SkillAnim
    {
        SKILL_ID skillId = SKILL_NONE;
        Ivec2 originTile{0, 0};
        DIRECTION dir = DOWN;
        int range = 1;
        Uint32 startTime = 0;
        Uint32 duration = 450;
    };

    struct AbilityToast
    {
        std::string title;
        std::string owner;
        SDL_Color accentColor{255, 210, 70, 255};
        Uint32 startTime = 0;
        Uint32 duration = 1350;
    };

    struct AmbientMote
    {
        double x = 0.0;
        double y = 0.0;
        double vx = 0.0;
        double vy = 0.0;
        double phase = 0.0;
        int size = 2;
        bool warm = true;
    };

    struct FloorTransition
    {
        bool active = false;
        std::string label;
        std::string subLabel;
        Uint32 startTime = 0;
        Uint32 fadeOutMs = 0;
        Uint32 holdMs = 0;
        Uint32 fadeInMs = 0;
    };

    struct BannerAlert
    {
        bool active = false;
        std::string text;
        Uint32 startTime = 0;
        Uint32 duration = 0;
        SDL_Color color{255, 90, 60, 255};
    };

    void initAmbientMotes();
    void spawnFloatingText(const std::string& _text, Ivec2 _tilePos, SDL_Color _color, Uint32 _duration, bool _isLarge);
    void spawnBurstParticles(double _worldX, double _worldY, int _count, SDL_Color _colorA, SDL_Color _colorB, double _minSpeed, double _maxSpeed, Uint32 _durationMs, int _size, bool _additive = true, double _gravity = 0.0);
    void spawnSkillVfx(const SkillUsedEvent& _evt);
    void renderSkillAnim(SDL_Renderer* _renderer, const SkillAnim& _anim, const SDL_Rect& _camera, Uint32 _now) const;
    void triggerShake(int _intensityPx, Uint32 _durationMs);
    bool resolveTilePos(int _tileX, int _tileY, const std::string& _name, Ivec2& _outPos, bool* _outIsPlayer = nullptr) const;
    TTF_Font* getEffectFont(int _ptSize) const;

    ResourceManager* mResources = nullptr;
    TargetResolver mTargetResolver;
    PlayerPosGetter mPlayerPosGetter;

    std::vector<FloatingText> mFloatingTexts;
    std::vector<HitFlash> mHitFlashes;
    std::vector<FaintFade> mFaintFades;
    std::vector<Particle> mParticles;
    std::vector<SkillAnim> mSkillAnims;
    std::vector<AbilityToast> mAbilityToasts;
    std::vector<AmbientMote> mAmbientMotes;
    FloorTransition mFloorTransition;
    BannerAlert mBannerAlert;

    Uint32 mLastUpdateTick = 0;
    Uint32 mShakeStartTime = 0;
    Uint32 mShakeDuration = 0;
    int mShakeIntensity = 0;
    Ivec2 mShakeOffset{0, 0};

    Uint32 mLastCritLogTick = 0;
};
