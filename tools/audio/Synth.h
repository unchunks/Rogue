#pragma once

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

/// @brief 曲と効果音を作るための小さな音源。録音した音は使わず、すべて計算で作る
namespace synth
{
constexpr int RATE = 44100;
constexpr float PI_F = 3.14159265358979f;

using Mono = std::vector<float>;

/// @brief 毎回同じ音になるよう、種を決めて使う乱数
struct Rng
{
    uint32_t state = 1;
    explicit Rng(uint32_t _seed = 1) : state(_seed * 2654435761U + 12345U) {}
    float uni() { state ^= state << 13; state ^= state >> 17; state ^= state << 5; return static_cast<float>(state >> 8) / 16777216.0f; }
    float bi() { return uni() * 2.0f - 1.0f; }
    float range(float _a, float _b) { return _a + (_b - _a) * uni(); }
};

inline float midiToHz(float _midi) { return 440.0f * std::pow(2.0f, (_midi - 69.0f) / 12.0f); }
inline float cents(float _c) { return std::pow(2.0f, _c / 1200.0f); }
inline int samples(float _sec) { return static_cast<int>(_sec * RATE); }

struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    static Biquad lowpass(float _f, float _q = 0.707f);
    static Biquad highpass(float _f, float _q = 0.707f);
    static Biquad bandpass(float _f, float _q);
    static Biquad peak(float _f, float _q, float _db);
    static Biquad highShelf(float _f, float _db);
    float run(float _x) { const float y = b0 * _x + z1; z1 = b1 * _x - a1 * y + z2; z2 = b2 * _x - a2 * y; return y; }
    void apply(Mono& _m) { for (float& v : _m) { v = run(v); } }
};

/// @brief 途中で周波数を動かせるフィルター
struct Svf
{
    float ic1 = 0, ic2 = 0, low = 0, band = 0, high = 0;
    void run(float _x, float _f, float _q);
};

/// @brief 左右2つの音。at 秒の位置へ足し込む（足りなければ伸ばす）
struct Stereo
{
    Mono l, r;
    explicit Stereo(size_t _n = 0) : l(_n, 0.0f), r(_n, 0.0f) {}
    void ensure(size_t _n) { if (l.size() < _n) { l.resize(_n, 0.0f); r.resize(_n, 0.0f); } }
    void add(const Mono& _src, float _at, float _gain, float _pan = 0.0f);
    void add(const Stereo& _src, float _gain);
};

/// @brief 楽器。高さ・長さ・強さから1音を作る（最大の振れ幅が、およそ強さと同じになる）
using Voice = Mono (*)(float _freq, float _dur, float _vel, Rng& _rng);

// 弦をはじく
Mono koto(float, float, float, Rng&);
Mono harp(float, float, float, Rng&);
Mono lute(float, float, float, Rng&);
Mono pizzicato(float, float, float, Rng&);
// 鳴り物
Mono musicBox(float, float, float, Rng&);
Mono glass(float, float, float, Rng&);
Mono bell(float, float, float, Rng&);
Mono marimba(float, float, float, Rng&);
// 息と弓
Mono flute(float, float, float, Rng&);
Mono strings(float, float, float, Rng&);
Mono pad(float, float, float, Rng&);
Mono choir(float, float, float, Rng&);
Mono brass(float, float, float, Rng&);
// 低音と、昔のゲーム機のような音
Mono bass(float, float, float, Rng&);
Mono pulse(float, float, float, Rng&);
Mono pulseThin(float, float, float, Rng&);
Mono chipBass(float, float, float, Rng&);
// 打楽器（高さは皮の張り具合になる）
Mono taiko(float, float, float, Rng&);
Mono shime(float, float, float, Rng&);
Mono frameDrum(float, float, float, Rng&);
Mono rim(float, float, float, Rng&);
Mono shaker(float, float, float, Rng&);
Mono hat(float, float, float, Rng&);
Mono snare(float, float, float, Rng&);
Mono cymbal(float, float, float, Rng&);
Mono gong(float, float, float, Rng&);
Mono anvil(float, float, float, Rng&);
Mono tick(float, float, float, Rng&);

/// @brief 減っていく倍音を重ねて、鐘・板・皮などの響きを作る
struct Mode { float ratio, gain, t60; };
Mono modal(float _freq, const std::vector<Mode>& _modes, float _len, float _strike = 0.0f, Rng* _rng = nullptr);

enum class Shape { SINE, TRIANGLE, SAW, PULSE };
/// @brief 高さが f0 から f1 へ滑る音
Mono sweep(Shape _shape, float _f0, float _f1, float _dur, float _attack, float _curve, float _vibrato = 0.0f, float _vibratoHz = 6.0f);
/// @brief 帯域が f0 から f1 へ動く雑音
Mono noise(float _f0, float _f1, float _q, float _dur, float _attack, float _curve, Rng& _rng);

/// @brief 残響。広さ（響きの長さ）と、高い音の吸われ方を決める
Stereo reverb(const Stereo& _in, float _t60, float _damp, float _size, float _tail);
/// @brief 左右に跳ね返るこだま
Stereo echo(const Stereo& _in, float _time, float _feedback, float _tail);
/// @brief ゆっくり揺れる音を左右に重ねて広げる
Stereo widen(const Stereo& _in, float _amount);

/// @brief 聞こえる大きさ（LUFS）
float loudness(const Stereo& _s);
/// @brief 短い音の、いちばん大きく聞こえる瞬間の大きさ（dB）
float loudestMoment(const Stereo& _s);
float peak(const Stereo& _s);
void gain(Stereo& _s, float _db);
void filter(Stereo& _s, Biquad _f, bool _loop = false);
/// @brief 振れ幅が _ceiling を超えないように、なめらかに抑える
void limit(Stereo& _s, float _ceiling, bool _loop);
/// @brief ループの終わりからはみ出した余韻を、頭へ重ねてつなぐ
void foldTail(Stereo& _s, size_t _loopSamples);

bool writeOgg(const std::string& _path, const Stereo& _s, float _quality, const std::string& _title);
} // namespace synth
