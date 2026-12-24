#pragma once

#include <string>
#include <vector>

#include "GenerateDungeon/Enum.h"
#include "Render3D/Renderer3D.h"

/// @brief 場面全体に漂う粒子の種類
enum class Weather { NONE, SUNNY, DUST, SPORE, ASH, SNOW, STARS, PETALS, RAIN, SAND, NIGHT };

/// @brief パーティクルと一瞬の光で構成する3D演出
class Effects3D
{
public:
    struct Particle
    {
        Vec3 pos, vel;
        Vec3 color{1.0f, 1.0f, 1.0f};
        Vec3 colorEnd{-1.0f, 0.0f, 0.0f};   // x が負なら色は変わらない
        float size = 1.0f;
        float sizeEnd = 0.0f;
        float life = 1.0f;
        float delay = 0.0f;
        float gravity = 0.0f;
        float drag = 0.0f;
        float emissive = 0.0f;
        float spin = 0.0f;
        float angle = 0.0f;
        float tilt = 0.0f;
        float stretch = 1.0f;
        float alpha = 1.0f;
        float swirl = 0.0f;                 // center を中心に回る速さ
        float wobble = 0.0f;                // ひらひら揺れる強さ
        Vec3 center;
        float floorY = -1000.0f;            // これより下で跳ね返る
        bool glow = false;                  // 加算で光らせる
        float age = 0.0f;
    };

    void update(float _dt);
    void draw(Renderer3D& _renderer) const;
    void clear();

    /// @brief 松明の火の粉や滝のしぶきなど、世界に置かれた発生源を動かす
    void ambient(VoxelWorld& _world, const Vec3& _focus, float _radius, float _dt);
    void weather(Weather _kind, const Vec3& _focus, float _radius, float _dt);

    void add(const Particle& _p) { if (mParticles.size() < MAX_PARTICLES) mParticles.push_back(_p); }
    void light(const Vec3& _pos, const Vec3& _color, float _radius, float _life, float _delay = 0.0f);
    void shake(float _amount) { mShake = std::max(mShake, _amount); }
    float getShake() const { return mShake; }

    // ---- ゲームの出来事 ----
    void footstep(const Vec3& _pos, const Vec3& _color);
    void hit(const Vec3& _pos, const Vec3& _dir, const Vec3& _color, bool _critical);
    void shatter(const VoxelModel& _model, const Vec3& _pos, float _yaw);
    void heal(const Vec3& _pos);
    void levelUp(const Vec3& _pos);
    void pickup(const Vec3& _pos, const Vec3& _color);
    void rescue(const Vec3& _pos);
    void faint(const Vec3& _pos);
    void trap(TRAP_TYPE _type, const Vec3& _pos);
    void warp(const Vec3& _pos);
    void ability(const Vec3& _pos, const Vec3& _color);
    void confetti(const Vec3& _pos, float _spread);

    /// @brief 灯技の演出。_from は使い手の足元、_dir は向き、_tiles は届くマス数
    void skill(int _skillId, const Vec3& _from, const Vec3& _dir, int _tiles);
    void skillHit(int _skillId, const Vec3& _pos);

    /// @brief 階段などに立つ光の柱（毎フレーム呼ぶ）
    static void beam(Renderer3D& _renderer, const Vec3& _pos, const Vec3& _color, float _height, float _radius, float _time);

    static Vec3 skillColor(int _skillId);

private:
    static constexpr size_t MAX_PARTICLES = 6000;
    struct Flash { Vec3 pos, color; float radius, life, age; };

    float rnd();                             // 0〜1
    float rnd(float _a, float _b) { return _a + (_b - _a) * rnd(); }
    Vec3 rndDir();
    void ring(const Vec3& _pos, const Vec3& _color, float _speed, int _count, float _size, float _life, float _delay = 0.0f);
    void bolt(const Vec3& _a, const Vec3& _b, const Vec3& _color, float _width, float _delay);

    std::vector<Particle> mParticles;
    std::vector<Flash> mFlashes;
    float mShake = 0.0f;
    float mWeatherCarry = 0.0f;
    uint32_t mSeed = 0x9E3779B9U;
};
