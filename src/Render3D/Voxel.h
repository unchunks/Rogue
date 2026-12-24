#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "Render3D/Math3D.h"

/// @brief ボクセル素材。色は sRGB の 0xRRGGBB で指定する
struct VoxelMaterial
{
    uint32_t rgb = 0xFFFFFF;
    float emissive = 0.0f;   // 自己発光の強さ
    float gloss = 0.05f;     // 鏡面反射の鋭さ（0:つや消し 1:鏡面）
    float reflect = 0.0f;    // レイトレース反射の強さ
    float grain = 0.10f;     // ボクセルごとの色むら
    int kind = 0;            // シェーダー側の特殊表現（MaterialKind）
};

enum MaterialKind
{
    MAT_PLAIN = 0,
    MAT_LAVA = 1,     // 流れる溶岩
    MAT_CRYSTAL = 2,  // 脈打つ結晶
    MAT_PORTAL = 3,   // 渦巻く光の門
    MAT_LEAF = 4,     // 光が透ける葉
    MAT_RUNE = 5,     // 明滅する文様
    MAT_FALL = 6      // 流れ落ちる水
};

using Mat = uint8_t;

/// @brief 世界とモデルが共有する256色のパレット。
/// 1〜127 は世界（テーマごとに作り直す）、128〜249 はモデル（起動中ずっと共有）、250〜255 は光を遮らない素材。
/// モデルの色は数が多いので、組ごとにページを分けて持つ
class Palette
{
public:
    static constexpr int WORLD_FIRST = 1;
    static constexpr int WORLD_LAST = 127;
    static constexpr int MODEL_FIRST = 128;
    static constexpr int MODEL_LAST = 249;
    static constexpr int CLEAR_FIRST = 250;

    static constexpr int MODEL_PAGES = 4;

    static Palette& Models(int _page = 0);
    /// @brief いま作っているモデルの色を足すページ
    static int& CurrentPage();
    /// @brief 全ページの色数（増えたら描画側へ送り直す）
    static int ModelCount();

    Mat add(const VoxelMaterial& _mat);
    Mat addClear(const VoxelMaterial& _mat);
    const VoxelMaterial& get(int _index) const { return mMats[_index]; }
    int count() const { return mNext - mFirst; }
    /// @brief 登録済みの中で最も近い色を返す
    Mat nearest(const VoxelMaterial& _mat) const;

    explicit Palette(int _first = WORLD_FIRST, int _last = WORLD_LAST) : mFirst(_first), mLast(_last), mNext(_first) {}

private:
    std::array<VoxelMaterial, 256> mMats{};
    int mFirst;
    int mLast;
    int mNext;
    int mNextClear = CLEAR_FIRST;
};

/// @brief このスコープで作るモデルの色を、指定したページに置く
struct PalettePage
{
    explicit PalettePage(int _page) : previous(Palette::CurrentPage()) { Palette::CurrentPage() = _page; }
    ~PalettePage() { Palette::CurrentPage() = previous; }
    PalettePage(const PalettePage&) = delete;
    PalettePage& operator=(const PalettePage&) = delete;
    int previous;
};

/// @brief 色を直接書いてモデル用素材を得る
Mat modelMat(uint32_t _rgb, float _emissive = 0.0f, float _gloss = 0.1f, int _kind = MAT_PLAIN);

Vec3 srgbToLinear(uint32_t _rgb);

/// @brief 密なボクセル格子。x:東 y:上 z:南（画面手前）
class VoxelGrid
{
public:
    VoxelGrid() = default;
    VoxelGrid(int _w, int _h, int _d) : mW(_w), mH(_h), mD(_d), mData(static_cast<size_t>(_w) * _h * _d, 0) {}

    int w() const { return mW; }
    int h() const { return mH; }
    int d() const { return mD; }

    bool inside(int _x, int _y, int _z) const
    {
        return _x >= 0 && _y >= 0 && _z >= 0 && _x < mW && _y < mH && _z < mD;
    }
    size_t index(int _x, int _y, int _z) const
    {
        return static_cast<size_t>(_y) * mW * mD + static_cast<size_t>(_z) * mW + _x;
    }
    Mat get(int _x, int _y, int _z) const { return inside(_x, _y, _z) ? mData[index(_x, _y, _z)] : 0; }
    Mat raw(int _x, int _y, int _z) const { return mData[index(_x, _y, _z)]; }
    void set(int _x, int _y, int _z, Mat _m)
    {
        if (inside(_x, _y, _z))
        {
            mData[index(_x, _y, _z)] = _m;
        }
    }
    /// @brief 空いている場所にだけ置く
    void setIfEmpty(int _x, int _y, int _z, Mat _m)
    {
        if (inside(_x, _y, _z) && mData[index(_x, _y, _z)] == 0)
        {
            mData[index(_x, _y, _z)] = _m;
        }
    }
    std::vector<Mat>& data() { return mData; }
    const std::vector<Mat>& data() const { return mData; }

    // ---- 造形ヘルパー ----
    void box(int _x0, int _y0, int _z0, int _x1, int _y1, int _z1, Mat _m);
    void ellipsoid(Vec3 _c, Vec3 _r, Mat _m, float _rough = 0.0f, uint32_t _seed = 0);
    /// @brief 太さが変わる線分（枝・根・鎖など）
    void limb(Vec3 _a, Vec3 _b, float _ra, float _rb, const std::function<Mat(int, int, int)>& _mat);

private:
    int mW = 0;
    int mH = 0;
    int mD = 0;
    std::vector<Mat> mData;
};

struct PointLight
{
    Vec3 pos;
    Vec3 color;            // 線形RGB × 強さ
    float radius = 70.0f;
    float flicker = 0.0f;  // 0:一定 1:炎のゆらぎ
};

/// @brief 常設のパーティクル発生源
struct AmbientEmitter
{
    enum Kind { FLAME, EMBER, MOTE, DRIP, LEAF, MIST, SPLASH, STAR, SMOKE, SNOW };
    Kind kind = FLAME;
    Vec3 pos;
    Vec3 extent;           // 発生範囲（半径）
    Vec3 color{1.0f, 1.0f, 1.0f};
    float rate = 6.0f;     // 1秒あたりの個数
    float carry = 0.0f;
};

/// @brief 空・霧・色調などシーン全体の光の設定
struct Atmosphere
{
    Vec3 sunDir{0.4f, 0.8f, 0.3f};
    Vec3 sunColor{0.0f, 0.0f, 0.0f};
    Vec3 skyTop{0.05f, 0.07f, 0.12f};
    Vec3 skyBottom{0.02f, 0.03f, 0.05f};
    Vec3 ambient{0.10f, 0.12f, 0.18f};
    Vec3 fogColor{0.05f, 0.07f, 0.10f};
    float fogDensity = 0.0016f;     // 体積フォグの濃さ
    float fogHeight = 26.0f;        // この高さから上で薄くなる
    float distanceFog = 0.0f;       // 遠景のかすみ
    float shafts = 1.0f;            // 光の筋の強さ
    float exposure = 1.0f;
    float saturation = 1.08f;
    float contrast = 1.05f;
    Vec3 tint{1.0f, 1.0f, 1.0f};
    float bloom = 1.0f;
    float lamp = 1.0f;              // 置いてある灯りの強さ（昼は弱める）
    int skyKind = 0;                // 0:無地 1:昼 2:夕暮れ 3:星空
};

/// @brief 1つのシーンを構成する静的なボクセル世界
struct VoxelWorld
{
    VoxelGrid grid;
    Palette palette;
    Atmosphere atmosphere;
    std::vector<PointLight> lights;
    std::vector<AmbientEmitter> emitters;
    std::vector<uint8_t> water;     // 水面のある (x,z) 列。空なら水なし
    float waterLevel = -1.0f;
    Vec3 waterTint{0.10f, 0.42f, 0.50f};
    uint64_t revision = 0;          // GPU側の更新判定

    void touch();
};
