#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "Render3D/Voxel.h"

/// @brief 部位の役割。役割ごとに手続きアニメーションを付ける
enum class PartRole
{
    BODY,
    HEAD,
    ARM_L,
    ARM_R,
    LEG_L,
    LEG_R,
    TAIL,
    CLOAK,
    TENTACLE,
    SPIN,
    ORBIT,
    FLAME
};

struct ModelVertex
{
    int16_t x, y, z;
    uint8_t normal;
    uint8_t mat;
    uint8_t ao;
    uint8_t corner;
    uint8_t pad[2];
};

struct ModelPart
{
    PartRole role = PartRole::BODY;
    Vec3 pivot;            // モデル座標での回転中心
    float phase = 0.0f;    // 触手などの位相差
    int firstQuad = 0;
    int quadCount = 0;
    // 影・破片用の表面ボクセル（部位ローカル座標・ワールド単位）
    struct Surface { Vec3 pos; Mat mat; Mat shared; }; // shared: 影や映り込みに使う、最初のページで最も近い色
    std::vector<Surface> surface;
};

/// @brief 部位に分かれたボクセルモデル
struct VoxelModel
{
    std::string name;
    float voxelSize = 0.5f;
    float height = 0.0f;
    int palettePage = 0;
    bool castsShadow = true;
    bool floats = false;
    std::vector<ModelPart> parts;
    std::vector<ModelVertex> vertices;
    unsigned int vao = 0;   // Renderer3D が最初の描画時に作る
    unsigned int vbo = 0;
};

/// @brief 関数で形を定義してボクセルモデルを組み立てるビルダー
class ModelBuilder
{
public:
    /// @param _voxelSize ワールド単位でのボクセルの大きさ
    explicit ModelBuilder(std::string _name, float _voxelSize = 0.5f);

    /// @brief 新しい部位を始める。以降の座標はモデル座標のまま指定する
    ModelBuilder& part(PartRole _role, Vec3 _pivot, float _phase = 0.0f);

    /// @brief 範囲内の各ボクセル中心で関数を評価する。0 は「変更しない」
    ModelBuilder& fill(Vec3 _min, Vec3 _max, const std::function<int(Vec3)>& _fn);
    ModelBuilder& ellipsoid(Vec3 _c, Vec3 _r, Mat _m);
    ModelBuilder& box(Vec3 _min, Vec3 _max, Mat _m);
    ModelBuilder& limb(Vec3 _a, Vec3 _b, float _ra, float _rb, Mat _m);
    /// @brief 既にあるボクセルだけを塗り替える
    ModelBuilder& paint(Vec3 _min, Vec3 _max, const std::function<int(Vec3, Mat)>& _fn);
    ModelBuilder& carve(Vec3 _c, Vec3 _r);

    std::shared_ptr<VoxelModel> build();

    VoxelModel& model() { return *mModel; }

private:
    static constexpr int SIZE = 112;
    void flushPart();
    int toIndex(float _v, float _origin) const;

    std::shared_ptr<VoxelModel> mModel;
    VoxelGrid mGrid;
    bool mHasPart = false;
    ModelPart mPart;
};

/// @brief 格子から面を抽出し、同じ素材・同じ明るさの面をまとめる
void meshModelGrid(const VoxelGrid& _grid, int _ox, int _oy, int _oz, std::vector<ModelVertex>& _out);
