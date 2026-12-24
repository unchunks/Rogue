#pragma once

#include <array>
#include <memory>
#include <string>
#include <vector>

#include <SDL.h>

#include "Render3D/Voxel.h"
#include "Render3D/VoxelModel.h"
#include "UI/UiCanvas.h"

struct DungeonPlan;

/// @brief カメラと画面効果
struct View3D
{
    Vec3 eye{0.0f, 100.0f, 100.0f};
    Vec3 target;
    float fovDeg = 30.0f;
    float roll = 0.0f;
    float focus = -1.0f;        // 負なら注視点までの距離
    float focusRange = 60.0f;
    float maxBlur = 0.0f;       // 被写界深度の強さ（縦1000画素換算のピクセル）
    float fade = 0.0f;
    Vec3 fadeColor;
    Vec3 hurtColor{0.8f, 0.05f, 0.05f};
    float hurt = 0.0f;
    float exposureScale = 1.0f;
    float outline = 0.6f;
    float separation = 0.0f;    // キャラクターを景色から浮かせる強さ（景色を沈め、輪郭と足元の輪を付ける）
};

/// @brief キャラクターの役。輪郭と足元の輪の色を決める
enum class FigureRole
{
    NONE = 0,
    HERO,
    PARTNER,
    ENEMY,
    LOST,   // 迷い子
    ITEM
};

/// @brief 役ごとの目印の色（輪郭・足元の輪・小さい地図でそろえる）
Vec3 roleColor(FigureRole _role);

/// @brief キャラクターの足元に置く、役の色の輪
struct GroundRing
{
    Vec3 pos;
    float radius = 6.5f;
    FigureRole role = FigureRole::NONE;
};

/// @brief モデル1体の描画要求
struct ModelInstance
{
    static constexpr int MAX_PARTS = 24;
    const VoxelModel* model = nullptr;
    std::array<Mat4, MAX_PARTS> pose; // 部位ごとの「部位ローカル（pivot原点・ワールド単位）→ ワールド」
    Vec3 tint{1.0f, 1.0f, 1.0f};
    float glow = 0.0f;
    Vec3 flashColor{1.0f, 1.0f, 1.0f};
    float flash = 0.0f;
    float dissolve = 0.0f;
    Vec3 xrayColor;             // 物に隠れたときに透かして見せる色
    float xray = 0.0f;          // 透かしの濃さ（0なら透かさない）
    bool castShadow = true;
    bool outline = true;
    FigureRole role = FigureRole::NONE;
};

/// @brief パーティクル・光の柱などに使う立方体
struct CubeInstance
{
    Vec3 pos;
    float size = 1.0f;
    Vec3 color{1.0f, 1.0f, 1.0f};
    float emissive = 0.0f;
    float rotY = 0.0f;
    float rotX = 0.0f;
    float stretch = 1.0f;
    float alpha = 1.0f;
};

enum class RenderStyle
{
    HD = 0,     // 高精細
    DOT = 1,    // 低解像度 + ディザ
    CRT = 2,    // ブラウン管
    CLASSIC = 3 // 従来の2D表示
};

/// @brief ボクセル世界を描く OpenGL 3.3 の遅延レンダラー
class Renderer3D
{
public:
    static Renderer3D& Instance();

    /// @brief 3D表示が使える状態か（OpenGLが無い環境やクラシック表示では false）
    static bool Active();

    /// @brief ウィンドウ作成前に呼び、GLコンテキストの条件を設定する
    static void SetWindowAttributes();

    bool init(SDL_Window* _window);
    void shutdown();
    bool isReady() const { return mReady; }

    // ---- 毎フレーム: beginFrame → 登録 → render ----
    void beginFrame(float _time, float _dt);
    void setWorld(const std::shared_ptr<VoxelWorld>& _world);
    void setView(const View3D& _view);
    const View3D& getView() const { return mView; }
    void drawModel(const ModelInstance& _instance) { mModels.push_back(_instance); }
    void addLight(const PointLight& _light);
    void addCube(const CubeInstance& _cube) { mCubes.push_back(_cube); }
    void addGlow(const CubeInstance& _cube) { mGlows.push_back(_cube); }
    void addRing(const GroundRing& _ring) { mRings.push_back(_ring); }
    /// @brief 灯守の輪に付ける、向きの印
    void setFacing(const Vec3& _pos, const Vec3& _dir) { mFacingPos = _pos; mFacingDir = _dir; }
    void render(UiCanvas* _ui);

    /// @brief 2D表示のタイルを、2D描画と共有するテクスチャへGPUで描く。使えない環境では false
    bool paintTiles(const DungeonPlan& _plan, const VoxelWorld& _world, SDL_Texture* _texture);

    /// @brief ワールド座標をUI座標へ投影する。カメラの後ろなら false
    bool project(const Vec3& _world, float& _x, float& _y) const;

    void cycleStyle();
    void setStyle(RenderStyle _style) { mStyle = _style; }
    RenderStyle getStyle() const { return mStyle; }
    const char* getStyleName() const;

    float getGpuMs() const { return mGpuMs; }
    float getRenderScale() const { return mScale; }
    void setFixedScale(float _scale) { mScale = _scale; mAdaptive = false; }

    /// @brief 次の render の結果を画像として保存する
    void requestScreenshot(const std::string& _path) { mShotPath = _path; }

private:
    Renderer3D();
    ~Renderer3D();
    Mat4 viewProjection() const;
    struct Impl;
    std::unique_ptr<Impl> mImpl;

    SDL_Window* mWindow = nullptr;
    bool mReady = false;
    bool mHasView = false;
    View3D mView;
    float mTime = 0.0f;
    float mDt = 0.0f;
    float mAspect = 1.5f;
    RenderStyle mStyle = RenderStyle::HD;
    float mScale = 1.0f;
    bool mAdaptive = true;
    float mGpuMs = 0.0f;
    std::string mShotPath;

    std::shared_ptr<VoxelWorld> mWorld;
    std::vector<ModelInstance> mModels;
    std::vector<PointLight> mLights;
    std::vector<CubeInstance> mCubes;
    std::vector<CubeInstance> mGlows;
    std::vector<GroundRing> mRings;
    Vec3 mFacingPos;
    Vec3 mFacingDir;
};
