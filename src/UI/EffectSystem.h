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

/// @brief EventBusを購読してダンジョン内の視覚演出（ダメージ数値・ヒットフラッシュ・画面揺れ・階遷移フェード）を描画するシステム
class EffectSystem
{
public:
    using TargetResolver = std::function<bool(const std::string& _name, Ivec2& _outTilePos, bool& _outIsPlayer)>;
    using PlayerPosGetter = std::function<Ivec2()>;

    EffectSystem() = default;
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

    /// @brief ワールド座標系エフェクト（ヒットフラッシュ・気絶フェード・浮遊数値）を描画する
    void RenderWorld(SDL_Renderer* _renderer, const SDL_Rect& _camera);

    /// @brief スクリーンオーバーレイ（階層遷移フェードと "B2F" 表記）を描画する
    void RenderOverlay(SDL_Renderer* _renderer);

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

    struct FloorTransition
    {
        bool active = false;
        std::string label;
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

    void spawnFloatingText(const std::string& _text, Ivec2 _tilePos, SDL_Color _color, Uint32 _duration, bool _isLarge);
    void triggerShake(int _intensityPx, Uint32 _durationMs);
    bool resolveTilePos(int _tileX, int _tileY, const std::string& _name, Ivec2& _outPos, bool* _outIsPlayer = nullptr) const;
    TTF_Font* getEffectFont(int _ptSize) const;

    ResourceManager* mResources = nullptr;
    TargetResolver mTargetResolver;
    PlayerPosGetter mPlayerPosGetter;

    std::vector<FloatingText> mFloatingTexts;
    std::vector<HitFlash> mHitFlashes;
    std::vector<FaintFade> mFaintFades;
    FloorTransition mFloorTransition;
    BannerAlert mBannerAlert;

    Uint32 mShakeStartTime = 0;
    Uint32 mShakeDuration = 0;
    int mShakeIntensity = 0;
    Ivec2 mShakeOffset{0, 0};

    Uint32 mLastCritLogTick = 0;
};
