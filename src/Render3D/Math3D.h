#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

// ボクセル描画用の小さな数学ライブラリ（列優先行列・右手系・Y上）
constexpr float PI_F = 3.14159265358979f;

struct Vec3
{
    float x = 0.0f, y = 0.0f, z = 0.0f;

    constexpr Vec3() = default;
    constexpr Vec3(float _x, float _y, float _z) : x(_x), y(_y), z(_z) {}

    constexpr Vec3 operator+(const Vec3& _o) const { return {x + _o.x, y + _o.y, z + _o.z}; }
    constexpr Vec3 operator-(const Vec3& _o) const { return {x - _o.x, y - _o.y, z - _o.z}; }
    constexpr Vec3 operator*(const Vec3& _o) const { return {x * _o.x, y * _o.y, z * _o.z}; }
    constexpr Vec3 operator*(float _s) const { return {x * _s, y * _s, z * _s}; }
    constexpr Vec3 operator/(float _s) const { return {x / _s, y / _s, z / _s}; }
    constexpr Vec3 operator-() const { return {-x, -y, -z}; }
    Vec3& operator+=(const Vec3& _o) { x += _o.x; y += _o.y; z += _o.z; return *this; }
    Vec3& operator*=(float _s) { x *= _s; y *= _s; z *= _s; return *this; }
};

inline float dot(const Vec3& _a, const Vec3& _b) { return _a.x * _b.x + _a.y * _b.y + _a.z * _b.z; }
inline Vec3 cross(const Vec3& _a, const Vec3& _b)
{
    return {_a.y * _b.z - _a.z * _b.y, _a.z * _b.x - _a.x * _b.z, _a.x * _b.y - _a.y * _b.x};
}
inline float length(const Vec3& _v) { return std::sqrt(dot(_v, _v)); }
inline Vec3 normalize(const Vec3& _v)
{
    const float len = length(_v);
    return (len > 1e-6f) ? _v / len : Vec3(0.0f, 1.0f, 0.0f);
}
inline float lerp(float _a, float _b, float _t) { return _a + (_b - _a) * _t; }
inline Vec3 lerp(const Vec3& _a, const Vec3& _b, float _t) { return _a + (_b - _a) * _t; }
inline float clamp01(float _v) { return std::clamp(_v, 0.0f, 1.0f); }
inline float smoothstepf(float _a, float _b, float _v)
{
    const float t = clamp01((_v - _a) / (_b - _a));
    return t * t * (3.0f - 2.0f * t);
}
/// @brief フレームレートに依存しない指数補間の係数
inline float damp(float _rate, float _dt) { return 1.0f - std::exp(-_rate * _dt); }

struct Mat4
{
    float m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};

    static Mat4 identity() { return Mat4(); }

    Mat4 operator*(const Mat4& _o) const
    {
        Mat4 r;
        for (int c = 0; c < 4; ++c)
        {
            for (int i = 0; i < 4; ++i)
            {
                r.m[c * 4 + i] = m[i] * _o.m[c * 4] + m[4 + i] * _o.m[c * 4 + 1] +
                                 m[8 + i] * _o.m[c * 4 + 2] + m[12 + i] * _o.m[c * 4 + 3];
            }
        }
        return r;
    }

    Vec3 point(const Vec3& _p) const
    {
        return {m[0] * _p.x + m[4] * _p.y + m[8] * _p.z + m[12],
                m[1] * _p.x + m[5] * _p.y + m[9] * _p.z + m[13],
                m[2] * _p.x + m[6] * _p.y + m[10] * _p.z + m[14]};
    }
    float w(const Vec3& _p) const { return m[3] * _p.x + m[7] * _p.y + m[11] * _p.z + m[15]; }

    static Mat4 translate(const Vec3& _t)
    {
        Mat4 r;
        r.m[12] = _t.x; r.m[13] = _t.y; r.m[14] = _t.z;
        return r;
    }
    static Mat4 scale(const Vec3& _s)
    {
        Mat4 r;
        r.m[0] = _s.x; r.m[5] = _s.y; r.m[10] = _s.z;
        return r;
    }
    static Mat4 rotX(float _a)
    {
        Mat4 r;
        r.m[5] = std::cos(_a); r.m[6] = std::sin(_a); r.m[9] = -std::sin(_a); r.m[10] = std::cos(_a);
        return r;
    }
    static Mat4 rotY(float _a)
    {
        Mat4 r;
        r.m[0] = std::cos(_a); r.m[2] = -std::sin(_a); r.m[8] = std::sin(_a); r.m[10] = std::cos(_a);
        return r;
    }
    static Mat4 rotZ(float _a)
    {
        Mat4 r;
        r.m[0] = std::cos(_a); r.m[1] = std::sin(_a); r.m[4] = -std::sin(_a); r.m[5] = std::cos(_a);
        return r;
    }
    static Mat4 perspective(float _fovY, float _aspect, float _near, float _far)
    {
        Mat4 r;
        const float f = 1.0f / std::tan(_fovY * 0.5f);
        r.m[0] = f / _aspect;
        r.m[5] = f;
        r.m[10] = (_far + _near) / (_near - _far);
        r.m[11] = -1.0f;
        r.m[14] = 2.0f * _far * _near / (_near - _far);
        r.m[15] = 0.0f;
        return r;
    }
    static Mat4 lookAt(const Vec3& _eye, const Vec3& _target, const Vec3& _up)
    {
        const Vec3 f = normalize(_target - _eye);
        const Vec3 s = normalize(cross(f, _up));
        const Vec3 u = cross(s, f);
        Mat4 r;
        r.m[0] = s.x; r.m[4] = s.y; r.m[8] = s.z;
        r.m[1] = u.x; r.m[5] = u.y; r.m[9] = u.z;
        r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z;
        r.m[12] = -dot(s, _eye); r.m[13] = -dot(u, _eye); r.m[14] = dot(f, _eye);
        return r;
    }

    Mat4 inverse() const
    {
        float inv[16];
        inv[0] = m[5] * m[10] * m[15] - m[5] * m[11] * m[14] - m[9] * m[6] * m[15] + m[9] * m[7] * m[14] + m[13] * m[6] * m[11] - m[13] * m[7] * m[10];
        inv[4] = -m[4] * m[10] * m[15] + m[4] * m[11] * m[14] + m[8] * m[6] * m[15] - m[8] * m[7] * m[14] - m[12] * m[6] * m[11] + m[12] * m[7] * m[10];
        inv[8] = m[4] * m[9] * m[15] - m[4] * m[11] * m[13] - m[8] * m[5] * m[15] + m[8] * m[7] * m[13] + m[12] * m[5] * m[11] - m[12] * m[7] * m[9];
        inv[12] = -m[4] * m[9] * m[14] + m[4] * m[10] * m[13] + m[8] * m[5] * m[14] - m[8] * m[6] * m[13] - m[12] * m[5] * m[10] + m[12] * m[6] * m[9];
        inv[1] = -m[1] * m[10] * m[15] + m[1] * m[11] * m[14] + m[9] * m[2] * m[15] - m[9] * m[3] * m[14] - m[13] * m[2] * m[11] + m[13] * m[3] * m[10];
        inv[5] = m[0] * m[10] * m[15] - m[0] * m[11] * m[14] - m[8] * m[2] * m[15] + m[8] * m[3] * m[14] + m[12] * m[2] * m[11] - m[12] * m[3] * m[10];
        inv[9] = -m[0] * m[9] * m[15] + m[0] * m[11] * m[13] + m[8] * m[1] * m[15] - m[8] * m[3] * m[13] - m[12] * m[1] * m[11] + m[12] * m[3] * m[9];
        inv[13] = m[0] * m[9] * m[14] - m[0] * m[10] * m[13] - m[8] * m[1] * m[14] + m[8] * m[2] * m[13] + m[12] * m[1] * m[10] - m[12] * m[2] * m[9];
        inv[2] = m[1] * m[6] * m[15] - m[1] * m[7] * m[14] - m[5] * m[2] * m[15] + m[5] * m[3] * m[14] + m[13] * m[2] * m[7] - m[13] * m[3] * m[6];
        inv[6] = -m[0] * m[6] * m[15] + m[0] * m[7] * m[14] + m[4] * m[2] * m[15] - m[4] * m[3] * m[14] - m[12] * m[2] * m[7] + m[12] * m[3] * m[6];
        inv[10] = m[0] * m[5] * m[15] - m[0] * m[7] * m[13] - m[4] * m[1] * m[15] + m[4] * m[3] * m[13] + m[12] * m[1] * m[7] - m[12] * m[3] * m[5];
        inv[14] = -m[0] * m[5] * m[14] + m[0] * m[6] * m[13] + m[4] * m[1] * m[14] - m[4] * m[2] * m[13] - m[12] * m[1] * m[6] + m[12] * m[2] * m[5];
        inv[3] = -m[1] * m[6] * m[11] + m[1] * m[7] * m[10] + m[5] * m[2] * m[11] - m[5] * m[3] * m[10] - m[9] * m[2] * m[7] + m[9] * m[3] * m[6];
        inv[7] = m[0] * m[6] * m[11] - m[0] * m[7] * m[10] - m[4] * m[2] * m[11] + m[4] * m[3] * m[10] + m[8] * m[2] * m[7] - m[8] * m[3] * m[6];
        inv[11] = -m[0] * m[5] * m[11] + m[0] * m[7] * m[9] + m[4] * m[1] * m[11] - m[4] * m[3] * m[9] - m[8] * m[1] * m[7] + m[8] * m[3] * m[5];
        inv[15] = m[0] * m[5] * m[10] - m[0] * m[6] * m[9] - m[4] * m[1] * m[10] + m[4] * m[2] * m[9] + m[8] * m[1] * m[6] - m[8] * m[2] * m[5];
        float det = m[0] * inv[0] + m[1] * inv[4] + m[2] * inv[8] + m[3] * inv[12];
        det = (std::fabs(det) > 1e-12f) ? 1.0f / det : 0.0f;
        Mat4 r;
        for (int i = 0; i < 16; ++i)
        {
            r.m[i] = inv[i] * det;
        }
        return r;
    }
};

// ---- 決定的な乱数・ノイズ（マップ装飾の生成に使う） ----
inline uint32_t hashU(uint32_t _x)
{
    _x ^= _x >> 16; _x *= 0x7feb352dU; _x ^= _x >> 15; _x *= 0x846ca68bU; _x ^= _x >> 16;
    return _x;
}
inline uint32_t hash3(int _x, int _y, int _z, uint32_t _seed = 0)
{
    return hashU(static_cast<uint32_t>(_x) * 73856093U ^ hashU(static_cast<uint32_t>(_y) * 19349663U ^ hashU(static_cast<uint32_t>(_z) * 83492791U ^ _seed)));
}
inline float rand01(int _x, int _y, int _z, uint32_t _seed = 0)
{
    return static_cast<float>(hash3(_x, _y, _z, _seed) & 0xFFFFFFU) / 16777216.0f;
}
/// @brief 3次元バリューノイズ（0〜1）
inline float valueNoise(float _x, float _y, float _z, uint32_t _seed = 0)
{
    const int xi = static_cast<int>(std::floor(_x));
    const int yi = static_cast<int>(std::floor(_y));
    const int zi = static_cast<int>(std::floor(_z));
    const auto fade = [](float t) { return t * t * (3.0f - 2.0f * t); };
    const float fx = fade(_x - xi), fy = fade(_y - yi), fz = fade(_z - zi);
    const auto r = [&](int dx, int dy, int dz) { return rand01(xi + dx, yi + dy, zi + dz, _seed); };
    const float a = lerp(lerp(r(0, 0, 0), r(1, 0, 0), fx), lerp(r(0, 1, 0), r(1, 1, 0), fx), fy);
    const float b = lerp(lerp(r(0, 0, 1), r(1, 0, 1), fx), lerp(r(0, 1, 1), r(1, 1, 1), fx), fy);
    return lerp(a, b, fz);
}
inline float fbm2(float _x, float _z, uint32_t _seed = 0)
{
    return valueNoise(_x, 0.5f, _z, _seed) * 0.57f + valueNoise(_x * 2.1f, 3.5f, _z * 2.1f, _seed) * 0.29f +
           valueNoise(_x * 4.3f, 7.5f, _z * 4.3f, _seed) * 0.14f;
}
