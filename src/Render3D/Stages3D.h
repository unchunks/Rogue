#pragma once

#include <memory>
#include <string>
#include <vector>

#include "GenerateDungeon/Enum.h"
#include "Render3D/Effects3D.h"
#include "Render3D/Renderer3D.h"

/// @brief タイトル・基地・出撃前・結果画面の3D背景を受け持つ
class Stages3D
{
public:
    static Stages3D& Instance();

    /// @brief 画面に入ったときに呼ぶ
    void enter(SCENE _scene);
    /// @brief 毎フレーム、世界・カメラ・登場人物を描画に登録する
    void frame(SCENE _scene, float _time, float _dt);

    /// @brief 出撃前の画面で選んでいるダンジョン（0:区域分割 1:RRA）
    void setSelection(int _index) { mSelection = _index; }
    /// @brief 画面を離れる演出の進み具合（0〜1）
    void setLeaving(float _t) { mLeaving = _t; }

    void release();

private:
    struct Letter
    {
        std::shared_ptr<VoxelModel> model;
        float x = 0.0f;
    };

    void title(float _dt);
    void home(SCENE _scene, float _dt);
    void depart(float _dt);
    void buildLogo();
    void buildMiniatures();
    void placeActor(const VoxelModel& _model, const Vec3& _pos, float _yaw, float _seed, float _scale = 1.0f, float _cheer = 0.0f, float _sleep = 0.0f);
    float groundHeight(float _x, float _z) const;

    std::shared_ptr<VoxelWorld> mTitle, mHome, mDepart;
    VoxelWorld* mCurrent = nullptr;
    std::vector<Letter> mLogo;
    std::shared_ptr<VoxelModel> mMini[2];
    Effects3D mFx;
    float mTime = 0.0f;
    float mEntered = 0.0f;
    float mLeaving = 0.0f;
    float mSelectBlend = 0.0f;
    int mSelection = 0;
};
