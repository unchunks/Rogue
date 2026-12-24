// ヨモシビの効果音。灯は「高い鈴と火のはぜる音」、影は「低くこもった音」を基本にして、聞くだけで味方と敵が分かるようにする。
#include "Audio.h"

#include <algorithm>

using namespace synth;

namespace
{
/// @brief 音を重ねて1つの効果音を作る
struct Sfx
{
    Rng& rng;
    Stereo mix;
    explicit Sfx(Rng& _rng) : rng(_rng) {}

    /// @brief 楽器を1音鳴らす
    Sfx& play(float _at, Voice _voice, float _midi, float _dur, float _gain, float _pan = 0.0f)
    {
        mix.add(_voice(midiToHz(_midi), _dur, 0.9f, rng), _at, _gain, _pan);
        return *this;
    }
    /// @brief 続けて何音か鳴らす
    Sfx& run(float _at, float _step, Voice _voice, const std::vector<float>& _notes, float _dur, float _gain, float _spread = 0.0f)
    {
        for (size_t i = 0; i < _notes.size(); ++i)
        {
            const float pan = _notes.size() < 2 ? 0.0f : _spread * (2.0f * i / (_notes.size() - 1) - 1.0f);
            play(_at + i * _step, _voice, _notes[i], _dur, _gain, pan);
        }
        return *this;
    }
    /// @brief 高さの滑る音
    Sfx& tone(float _at, Shape _shape, float _f0, float _f1, float _dur, float _gain, float _attack = 0.004f, float _curve = 3.0f, float _pan = 0.0f, float _vib = 0.0f, float _vibHz = 6.0f)
    {
        mix.add(sweep(_shape, _f0, _f1, _dur, _attack, _curve, _vib, _vibHz), _at, _gain, _pan);
        return *this;
    }
    /// @brief 風・火・水しぶきなどの雑音
    Sfx& air(float _at, float _f0, float _f1, float _q, float _dur, float _gain, float _attack = 0.004f, float _curve = 3.0f, float _pan = 0.0f)
    {
        mix.add(noise(_f0, _f1, _q, _dur, _attack, _curve, rng), _at, _gain, _pan);
        return *this;
    }
    /// @brief 細かい粒を散らす（火の粉、砂、氷のかけら）
    Sfx& grains(float _at, float _len, int _count, float _lowHz, float _highHz, float _size, float _gain, bool _tonal = false)
    {
        for (int i = 0; i < _count; ++i)
        {
            const float at = _at + _len * rng.uni() * rng.uni(), f = _lowHz * std::pow(_highHz / _lowHz, rng.uni()), pan = rng.bi() * 0.8f, level = _gain * rng.range(0.25f, 1.0f);
            if (_tonal) { tone(at, Shape::SINE, f, f * 0.98f, _size * rng.range(0.6f, 1.6f), level, 0.001f, 5.0f, pan); }
            else { air(at, f, f * 0.7f, 1.6f, _size * rng.range(0.5f, 1.5f), level, 0.0006f, 5.0f, pan); }
        }
        return *this;
    }
    /// @brief 下腹に響く一撃
    Sfx& boom(float _at, float _hz, float _dur, float _gain)
    {
        tone(_at, Shape::SINE, _hz * 2.6f, _hz, _dur, _gain, 0.001f, 4.0f);
        return air(_at, 700.0f, 90.0f, 0.6f, _dur * 0.8f, _gain * 0.9f, 0.001f, 5.0f);
    }
    Sfx& room(float _amount, float _t60, float _damp = 0.35f)
    {
        const Stereo wet = reverb(mix, _t60, _damp, 1.0f, _t60 * 1.1f);
        mix.add(wet, _amount * 2.0f);
        return *this;
    }
    Sfx& soften(float _hz) { filter(mix, Biquad::lowpass(_hz)); return *this; }
    /// @brief 音の細かさを落として、昔のゲーム機のようなざらつきを足す
    Sfx& crush(int _hold, float _steps)
    {
        for (Mono* ch : {&mix.l, &mix.r})
        {
            float top = 1e-6f, held = 0.0f;
            for (float v : *ch) { top = std::max(top, std::fabs(v)); }
            for (size_t i = 0; i < ch->size(); ++i)
            {
                if (i % _hold == 0) { held = std::round((*ch)[i] / top * _steps) / _steps * top; }
                (*ch)[i] = held;
            }
        }
        return *this;
    }
    Stereo done() { return std::move(mix); }
};

using Make = std::function<void(Sfx&)>;

SoundEntry sound(const std::string& _file, float _level, Make _make)
{
    return {_file, [_make](Rng& _rng) { Sfx s(_rng); _make(s); return s.done(); }, _level};
}

constexpr Shape SINE = Shape::SINE, TRI = Shape::TRIANGLE, SAW = Shape::SAW, PULSE = Shape::PULSE;

void addInterface(std::vector<SoundEntry>& _out)
{
    _out.push_back(sound("ui_cursor", -23, [](Sfx& s) { s.play(0, marimba, 86, 0.1f, 0.5f).tone(0, PULSE, 1175, 1175, 0.028f, 0.10f, 0.001f, 3).room(0.05f, 0.4f); }));
    _out.push_back(sound("ui_confirm", -19, [](Sfx& s) { s.play(0, musicBox, 81, 0.2f, 0.5f).play(0.065f, musicBox, 86, 0.3f, 0.6f).tone(0, PULSE, 880, 880, 0.05f, 0.08f, 0.001f, 2).tone(0.065f, PULSE, 1175, 1175, 0.08f, 0.08f, 0.001f, 3).room(0.12f, 0.8f); }));
    _out.push_back(sound("ui_cancel", -21, [](Sfx& s) { s.play(0, marimba, 81, 0.1f, 0.5f).play(0.06f, marimba, 74, 0.1f, 0.6f).tone(0.06f, PULSE, 587, 550, 0.05f, 0.07f, 0.001f, 3).room(0.06f, 0.5f); }));
    _out.push_back(sound("ui_open", -21, [](Sfx& s) { s.air(0, 900, 3200, 1.0f, 0.16f, 0.35f, 0.05f, 2.5f).run(0.02f, 0.045f, koto, {74, 81, 86}, 0.3f, 0.45f, 0.4f).room(0.10f, 0.8f); }));
    _out.push_back(sound("ui_denied", -20, [](Sfx& s) { s.tone(0, PULSE, 196, 185, 0.09f, 0.4f, 0.002f, 1.5f).tone(0.11f, PULSE, 175, 160, 0.15f, 0.4f, 0.002f, 2.5f).soften(2600).room(0.05f, 0.4f); }));
    _out.push_back(sound("ui_set", -20, [](Sfx& s) { s.play(0, rim, 88, 0.05f, 0.5f).play(0.03f, musicBox, 88, 0.2f, 0.5f).play(0.03f, musicBox, 93, 0.2f, 0.3f).room(0.10f, 0.7f); }));
    _out.push_back(sound("ui_buy", -18, [](Sfx& s) { for (int i = 0; i < 4; ++i) { s.play(0.04f * i, anvil, 100.0f + 2 * (i % 3), 0.2f, 0.28f, -0.3f + 0.2f * i); } s.play(0.16f, musicBox, 91, 0.4f, 0.5f).play(0.22f, musicBox, 96, 0.4f, 0.5f).room(0.12f, 0.9f); }));
    _out.push_back(sound("ui_upgrade", -17, [](Sfx& s) { s.play(0, anvil, 78, 0.6f, 0.6f).grains(0, 0.18f, 14, 2500, 8000, 0.012f, 0.4f).play(0.20f, anvil, 81, 0.6f, 0.5f).grains(0.20f, 0.18f, 14, 2500, 8000, 0.012f, 0.4f).run(0.40f, 0.055f, musicBox, {74, 78, 81, 86}, 0.4f, 0.45f, 0.5f).room(0.16f, 1.3f); }));
    _out.push_back(sound("ui_start", -17, [](Sfx& s) { // 灯がともる
        s.air(0, 600, 2600, 0.7f, 0.5f, 0.5f, 0.03f, 4).grains(0.02f, 0.5f, 24, 1500, 6000, 0.012f, 0.4f).run(0.05f, 0.09f, koto, {62, 69, 74, 78, 81}, 0.9f, 0.4f, 0.5f).play(0.50f, bell, 86, 1.5f, 0.32f).play(0.50f, musicBox, 93, 1.0f, 0.3f).room(0.30f, 2.4f); }));
    _out.push_back(sound("ui_depart", -16, [](Sfx& s) { s.play(0, taiko, 40, 0.8f, 0.9f).play(0.22f, taiko, 43, 0.8f, 0.6f).play(0.33f, taiko, 38, 0.8f, 1.0f).run(0.33f, 0.05f, koto, {52, 59, 64, 71}, 0.8f, 0.4f, 0.5f).air(0.1f, 300, 2400, 0.8f, 0.8f, 0.35f, 0.4f, 1.5f).room(0.25f, 1.9f); }));
}

void addSteps(std::vector<SoundEntry>& _out)
{
    for (int k = 0; k < 2; ++k) // 右足と左足
    {
        const std::string n = std::to_string(k + 1);
        const float d = k == 0 ? 1.0f : 1.12f;
        _out.push_back(sound("step_grass_" + n, -33, [d](Sfx& s) { s.air(0, 2400 * d, 1300, 0.7f, 0.09f, 0.5f, 0.012f, 3).grains(0.01f, 0.07f, 7, 1800, 5200, 0.010f, 0.4f).tone(0, SINE, 130 * d, 80, 0.05f, 0.25f, 0.002f, 4); }));
        _out.push_back(sound("step_stone_" + n, -32, [d](Sfx& s) { s.play(0, rim, 67 * d, 0.05f, 0.35f).air(0, 1700 * d, 800, 1.0f, 0.05f, 0.5f, 0.001f, 5).tone(0, SINE, 190 * d, 110, 0.05f, 0.4f, 0.001f, 4).room(0.12f, 0.8f); }));
        _out.push_back(sound("step_snow_" + n, -32, [d](Sfx& s) { s.grains(0, 0.12f, 26, 2200 * d, 7000, 0.010f, 0.4f).air(0, 1500 * d, 2600, 1.4f, 0.11f, 0.35f, 0.02f, 3); }));
        _out.push_back(sound("step_sand_" + n, -33, [d](Sfx& s) { s.air(0, 3600 * d, 2100, 0.6f, 0.13f, 0.5f, 0.03f, 3).tone(0, SINE, 110 * d, 70, 0.05f, 0.25f, 0.002f, 4); }));
        _out.push_back(sound("step_soft_" + n, -31, [d](Sfx& s) { s.tone(0, SINE, 230 * d, 420 * d, 0.06f, 0.4f, 0.004f, 3).air(0, 700 * d, 1500, 1.2f, 0.09f, 0.4f, 0.006f, 4); }));
        _out.push_back(sound("step_metal_" + n, -33, [d](Sfx& s) { s.play(0, anvil, 72 * d, 0.2f, 0.18f).air(0, 1200 * d, 600, 1.0f, 0.04f, 0.5f, 0.001f, 5).tone(0, SINE, 170 * d, 100, 0.05f, 0.4f, 0.001f, 4).room(0.10f, 0.9f); }));
    }
    _out.push_back(sound("turn", -29, [](Sfx& s) { s.air(0, 1600, 2600, 1.1f, 0.07f, 0.5f, 0.02f, 3).play(0.02f, rim, 84, 0.04f, 0.18f); }));
}

void addCombat(std::vector<SoundEntry>& _out)
{
    _out.push_back(sound("swing", -26, [](Sfx& s) { s.air(0, 700, 2600, 1.4f, 0.12f, 0.6f, 0.05f, 2.5f); }));
    _out.push_back(sound("hit", -16, [](Sfx& s) { s.boom(0, 92, 0.18f, 0.8f).air(0, 2600, 900, 0.8f, 0.07f, 0.9f, 0.0008f, 5).tone(0, PULSE, 420, 130, 0.07f, 0.22f, 0.001f, 3).crush(2, 40).room(0.06f, 0.5f); }));
    _out.push_back(sound("hit_critical", -13, [](Sfx& s) { s.boom(0, 66, 0.36f, 1.0f).air(0, 4200, 700, 0.6f, 0.16f, 1.0f, 0.0008f, 4.5f).play(0.005f, anvil, 90, 0.5f, 0.35f).tone(0, SAW, 900, 110, 0.14f, 0.25f, 0.001f, 3).grains(0.02f, 0.25f, 16, 2500, 8000, 0.015f, 0.35f).room(0.14f, 1.1f); }));
    _out.push_back(sound("hurt", -16, [](Sfx& s) { s.boom(0, 78, 0.22f, 0.8f).air(0, 1500, 500, 0.8f, 0.10f, 0.8f, 0.001f, 4.5f).tone(0, PULSE, 330, 150, 0.16f, 0.26f, 0.002f, 2.5f).tone(0.01f, TRI, 247, 110, 0.18f, 0.35f, 0.002f, 2.5f).crush(3, 28).room(0.05f, 0.5f); }));
    _out.push_back(sound("enemy_down", -16, [](Sfx& s) { // 影がほどけて消える
        s.air(0, 1800, 260, 0.9f, 0.42f, 0.9f, 0.004f, 3).tone(0, SAW, 260, 52, 0.36f, 0.30f, 0.004f, 2.5f).grains(0.03f, 0.35f, 30, 500, 3600, 0.022f, 0.4f).tone(0.10f, SINE, 520, 1560, 0.34f, 0.12f, 0.05f, 3).crush(2, 36).room(0.16f, 1.1f); }));
    _out.push_back(sound("boss_down", -13, [](Sfx& s) {
        for (int i = 0; i < 5; ++i) { s.boom(0.17f * i, 70.0f - 6 * i, 0.5f, 0.7f).grains(0.17f * i, 0.4f, 16, 400, 4200, 0.03f, 0.4f); }
        s.tone(0, SAW, 190, 34, 1.5f, 0.35f, 0.01f, 1.8f, 0, 0.03f, 7).play(0.85f, gong, 43, 3.0f, 0.7f).run(1.15f, 0.08f, musicBox, {74, 78, 81, 86, 90}, 0.9f, 0.32f, 0.6f).room(0.32f, 2.8f); }));
    _out.push_back(sound("boss_appear", -14, [](Sfx& s) { s.play(0, gong, 38, 3.0f, 0.8f).tone(0.05f, SAW, 62, 98, 0.55f, 0.35f, 0.2f, 0.5f, -0.2f, 0.05f, 21).tone(0.60f, SAW, 98, 46, 0.9f, 0.40f, 0.02f, 1.8f, 0.2f, 0.07f, 24).air(0.05f, 160, 520, 1.2f, 1.4f, 0.7f, 0.4f, 1.8f).soften(2600).room(0.30f, 2.4f, 0.5f); }));
    _out.push_back(sound("boss_charge", -16, [](Sfx& s) { s.tone(0, SAW, 58, 175, 0.95f, 0.30f, 0.3f, 0.2f, 0, 0.04f, 15).tone(0, SINE, 220, 880, 0.95f, 0.18f, 0.4f, 0.2f, 0, 0.02f, 18).air(0, 220, 2200, 1.8f, 0.95f, 0.6f, 0.6f, 0.2f); for (int i = 0; i < 4; ++i) { s.play(0.24f * i, taiko, 34.0f + i, 0.6f, 0.4f + 0.12f * i); } s.room(0.16f, 1.2f); }));
    _out.push_back(sound("boss_slam", -12, [](Sfx& s) { s.boom(0, 42, 0.9f, 1.2f).boom(0.03f, 60, 0.5f, 0.7f).air(0, 3000, 120, 0.5f, 0.8f, 0.9f, 0.001f, 4).grains(0.05f, 0.7f, 40, 200, 2600, 0.05f, 0.45f).room(0.22f, 1.8f); }));
    _out.push_back(sound("nest", -14, [](Sfx& s) { for (int i = 0; i < 3; ++i) { s.tone(0.20f * i, PULSE, 311, 294, 0.15f, 0.32f, 0.003f, 1.2f, -0.3f).tone(0.20f * i, PULSE, 440, 415, 0.15f, 0.26f, 0.003f, 1.2f, 0.3f); } s.play(0, gong, 41, 2.0f, 0.6f).tone(0, SAW, 48, 70, 0.9f, 0.28f, 0.2f, 1).room(0.22f, 1.6f); }));
    _out.push_back(sound("faint", -17, [](Sfx& s) { s.tone(0, TRI, 587, 392, 0.16f, 0.4f, 0.004f, 1.5f).tone(0.15f, TRI, 440, 262, 0.20f, 0.4f, 0.004f, 1.5f).tone(0.34f, TRI, 294, 110, 0.42f, 0.45f, 0.004f, 2.2f, 0, 0.03f, 8).boom(0.62f, 60, 0.2f, 0.4f).room(0.14f, 1.1f); }));
    _out.push_back(sound("hero_down", -14, [](Sfx& s) { // 灯が消える
        s.boom(0, 48, 0.6f, 0.9f).tone(0.02f, TRI, 440, 73, 1.1f, 0.40f, 0.004f, 1.8f, 0, 0.02f, 7).air(0.30f, 2600, 200, 0.8f, 0.9f, 0.6f, 0.05f, 3).play(0.55f, bell, 47, 2.0f, 0.5f).room(0.30f, 2.6f); }));
}

void addEvents(std::vector<SoundEntry>& _out)
{
    _out.push_back(sound("heal", -18, [](Sfx& s) { s.run(0, 0.06f, musicBox, {81, 85, 88, 93}, 0.6f, 0.4f, 0.5f).tone(0, SINE, 440, 1320, 0.45f, 0.12f, 0.12f, 2).air(0, 2500, 6000, 1.4f, 0.4f, 0.10f, 0.15f, 2).room(0.25f, 1.6f); }));
    _out.push_back(sound("rescue", -15, [](Sfx& s) { // 灯のともる旋律のはじめの形
        s.run(0, 0.13f, musicBox, {74, 81, 83}, 0.8f, 0.45f, 0.3f).play(0.39f, musicBox, 86, 1.2f, 0.5f).run(0, 0.13f, koto, {62, 69, 71, 74}, 0.8f, 0.36f, -0.4f).play(0.39f, bell, 86, 1.6f, 0.2f).grains(0.40f, 0.6f, 14, 2600, 6500, 0.08f, 0.10f, true).room(0.30f, 2.0f); }));
    _out.push_back(sound("recruit", -15, [](Sfx& s) { s.run(0, 0.10f, koto, {67, 71, 74}, 0.5f, 0.42f, 0.3f).run(0.36f, 0.09f, musicBox, {79, 83, 86, 91}, 0.9f, 0.42f, 0.5f).play(0.66f, bell, 91, 1.4f, 0.16f).room(0.24f, 1.8f); }));
    _out.push_back(sound("pickup", -20, [](Sfx& s) { s.play(0, marimba, 79, 0.2f, 0.45f).play(0.055f, marimba, 86, 0.3f, 0.5f).tone(0.055f, PULSE, 1175, 1175, 0.06f, 0.07f, 0.001f, 3).room(0.12f, 0.9f); }));
    _out.push_back(sound("coin", -20, [](Sfx& s) { s.play(0, anvil, 95, 0.3f, 0.35f, -0.2f).play(0.05f, anvil, 100, 0.4f, 0.4f, 0.2f).tone(0.05f, PULSE, 1976, 1976, 0.12f, 0.08f, 0.001f, 3).room(0.10f, 0.8f); }));
    _out.push_back(sound("stairs", -17, [](Sfx& s) { for (int i = 0; i < 5; ++i) { const float at = 0.11f * i; s.boom(at, 95.0f - 8 * i, 0.12f, 0.4f).play(at, rim, 70.0f - 2 * i, 0.05f, 0.25f).play(at, harp, 81.0f - 2.4f * i, 0.4f, 0.22f, -0.4f + 0.2f * i); } s.air(0.05f, 1500, 200, 1.0f, 0.9f, 0.45f, 0.2f, 2.5f).room(0.30f, 1.9f); }));
    _out.push_back(sound("level_up", -15, [](Sfx& s) { s.run(0, 0.075f, koto, {62, 66, 69, 74}, 0.5f, 0.38f, 0.4f).run(0.30f, 0.075f, musicBox, {78, 81, 86, 90}, 0.9f, 0.42f, 0.5f).play(0.53f, brass, 74, 0.5f, 0.22f, -0.15f).play(0.53f, brass, 78, 0.5f, 0.20f, 0.15f).play(0.53f, bell, 86, 1.6f, 0.2f).room(0.22f, 1.8f); }));
    _out.push_back(sound("ability", -21, [](Sfx& s) { s.play(0, glass, 88, 0.6f, 0.4f).play(0.05f, glass, 95, 0.6f, 0.35f).tone(0, SINE, 660, 1980, 0.12f, 0.12f, 0.01f, 2).room(0.22f, 1.4f); }));
    _out.push_back(sound("warn", -16, [](Sfx& s) { for (int i = 0; i < 2; ++i) { s.play(0.30f * i, bell, 79, 1.0f, 0.42f).tone(0.30f * i, PULSE, 784, 784, 0.10f, 0.10f, 0.002f, 2); } s.room(0.16f, 1.3f); }));
    _out.push_back(sound("oil_low", -18, [](Sfx& s) { s.grains(0, 0.45f, 26, 900, 3800, 0.018f, 0.5f).tone(0, TRI, 392, 330, 0.16f, 0.28f, 0.004f, 2).tone(0.22f, TRI, 330, 262, 0.28f, 0.28f, 0.004f, 2.5f).room(0.14f, 1.0f); }));
    _out.push_back(sound("oil_out", -15, [](Sfx& s) { s.air(0, 2400, 180, 0.8f, 0.8f, 0.8f, 0.01f, 3.5f).tone(0.05f, SINE, 330, 82, 0.8f, 0.4f, 0.01f, 2.4f).play(0.18f, bell, 50, 2.0f, 0.4f).room(0.26f, 2.2f); }));
    _out.push_back(sound("revive", -14, [](Sfx& s) { s.air(0, 300, 3600, 0.7f, 0.9f, 0.7f, 0.5f, 1.2f).grains(0.2f, 0.7f, 26, 1400, 6000, 0.014f, 0.4f).run(0.35f, 0.08f, musicBox, {69, 74, 78, 81, 86}, 1.0f, 0.42f, 0.5f).play(0.72f, bell, 74, 2.0f, 0.36f).boom(0.70f, 72, 0.4f, 0.5f).room(0.30f, 2.4f); }));
    _out.push_back(sound("sleep_turn", -22, [](Sfx& s) { s.tone(0, SINE, 330, 262, 0.35f, 0.4f, 0.08f, 2, 0, 0.02f, 5).tone(0.30f, SINE, 294, 220, 0.4f, 0.3f, 0.08f, 2, 0, 0.02f, 5).room(0.2f, 1.2f); }));
}

void addTraps(std::vector<SoundEntry>& _out)
{
    const Make click = [](Sfx& s) { s.play(0, rim, 64, 0.05f, 0.5f).play(0, anvil, 76, 0.2f, 0.12f); };
    _out.push_back(sound("trap_poison", -16, [click](Sfx& s) { click(s); s.air(0.06f, 900, 2600, 0.7f, 0.7f, 0.6f, 0.06f, 2.5f).grains(0.10f, 0.5f, 18, 180, 620, 0.06f, 0.35f, true).tone(0.08f, TRI, 233, 175, 0.5f, 0.25f, 0.05f, 2, 0, 0.04f, 9).room(0.12f, 1.0f); }));
    _out.push_back(sound("trap_sleep", -18, [click](Sfx& s) { click(s); s.run(0.08f, 0.14f, musicBox, {88, 84, 81, 76}, 0.9f, 0.35f, 0.5f).air(0.06f, 3000, 900, 1.0f, 0.8f, 0.18f, 0.2f, 2).room(0.32f, 2.0f); }));
    _out.push_back(sound("trap_warp", -16, [click](Sfx& s) { click(s); s.air(0.05f, 400, 4200, 1.6f, 0.6f, 0.7f, 0.3f, 1).tone(0.05f, SINE, 220, 1760, 0.5f, 0.28f, 0.1f, 0.6f, 0, 0.06f, 13).tone(0.52f, SINE, 1760, 330, 0.35f, 0.25f, 0.01f, 2.5f, 0, 0.05f, 13).room(0.22f, 1.4f); }));
    _out.push_back(sound("trap_blast", -11, [click](Sfx& s) { click(s); s.boom(0.05f, 46, 0.9f, 1.2f).air(0.05f, 3800, 160, 0.5f, 0.7f, 1.0f, 0.001f, 4).grains(0.10f, 0.7f, 34, 500, 5200, 0.03f, 0.4f).room(0.20f, 1.7f); }));
    _out.push_back(sound("trap_shadow", -15, [click](Sfx& s) { click(s); s.tone(0.05f, SAW, 82, 123, 0.7f, 0.30f, 0.25f, 1, -0.4f, 0.06f, 11).tone(0.05f, SAW, 87, 117, 0.7f, 0.30f, 0.25f, 1, 0.4f, 0.06f, 9).air(0.05f, 300, 900, 1.8f, 0.8f, 0.5f, 0.3f, 1.5f).soften(2200).room(0.26f, 1.8f, 0.5f); }));
    _out.push_back(sound("trap_oil", -17, [click](Sfx& s) { click(s); for (int i = 0; i < 6; ++i) { const float f = 260.0f + 60.0f * s.rng.uni(); s.tone(0.06f + 0.09f * i, SINE, f, f * 1.8f, 0.08f, 0.45f, 0.004f, 2.5f, s.rng.bi() * 0.4f); } s.air(0.05f, 700, 300, 1.0f, 0.5f, 0.35f, 0.02f, 3).room(0.08f, 0.7f); }));
    _out.push_back(sound("trap_seal", -16, [click](Sfx& s) { click(s); s.play(0.05f, anvil, 62, 1.0f, 0.5f).play(0.16f, anvil, 58, 1.0f, 0.5f).tone(0.05f, PULSE, 880, 110, 0.35f, 0.2f, 0.002f, 2).crush(3, 24).room(0.18f, 1.2f); }));
    _out.push_back(sound("trap_web", -18, [click](Sfx& s) { click(s); for (int i = 0; i < 5; ++i) { s.air(0.05f + 0.05f * i, 1500, 3800, 2.0f, 0.08f, 0.5f, 0.02f, 2.5f, -0.4f + 0.2f * i); } s.play(0.30f, pizzicato, 50, 0.3f, 0.4f).tone(0.05f, SINE, 520, 190, 0.3f, 0.2f, 0.01f, 2).room(0.08f, 0.7f); }));
}

void addItems(std::vector<SoundEntry>& _out)
{
    _out.push_back(sound("item_drink", -19, [](Sfx& s) { for (int i = 0; i < 3; ++i) { s.tone(0.13f * i, SINE, 240.0f + 50 * i, 520.0f + 90 * i, 0.09f, 0.5f, 0.012f, 2); } s.play(0.40f, glass, 84, 0.5f, 0.25f).room(0.08f, 0.7f); }));
    _out.push_back(sound("item_eat", -20, [](Sfx& s) { for (int i = 0; i < 3; ++i) { s.grains(0.13f * i, 0.06f, 12, 900, 3800, 0.012f, 0.6f).tone(0.13f * i, SINE, 190, 120, 0.05f, 0.35f, 0.002f, 3); } s.play(0.40f, marimba, 84, 0.3f, 0.25f).room(0.06f, 0.6f); }));
    _out.push_back(sound("item_oil", -18, [](Sfx& s) { for (int i = 0; i < 5; ++i) { s.tone(0.075f * i, SINE, 300.0f + 45 * i, 560.0f + 60 * i, 0.07f, 0.42f, 0.005f, 2); } s.air(0.40f, 500, 2400, 0.7f, 0.45f, 0.6f, 0.03f, 3.5f).grains(0.42f, 0.4f, 16, 1500, 5000, 0.012f, 0.35f).play(0.44f, musicBox, 81, 0.6f, 0.3f).room(0.14f, 1.1f); }));
    _out.push_back(sound("item_firecracker", -13, [](Sfx& s) { for (int i = 0; i < 9; ++i) { const float at = 0.05f * i + 0.03f * s.rng.uni(); s.air(at, 4200, 900, 0.6f, 0.07f, 0.8f, 0.0006f, 5, s.rng.bi() * 0.5f).tone(at, SINE, 300, 90, 0.05f, 0.4f, 0.001f, 4); } s.boom(0.48f, 74, 0.35f, 0.9f).room(0.14f, 1.1f); }));
    _out.push_back(sound("item_candy", -18, [](Sfx& s) { s.run(0, 0.045f, pulseThin, {76, 79, 83, 88, 91}, 0.05f, 0.24f, 0.4f).run(0, 0.045f, musicBox, {76, 79, 83, 88, 91}, 0.4f, 0.30f, 0.4f).air(0.18f, 900, 5200, 1.0f, 0.35f, 0.4f, 0.12f, 2).room(0.12f, 0.9f); }));
    _out.push_back(sound("item_mirror", -16, [](Sfx& s) { s.run(0, 0.05f, glass, {95, 90, 86, 83}, 0.5f, 0.32f, 0.6f).tone(0.12f, SINE, 1760, 220, 0.30f, 0.24f, 0.02f, 1).tone(0.42f, SINE, 220, 1760, 0.30f, 0.24f, 0.02f, 2).air(0.12f, 3600, 900, 1.6f, 0.3f, 0.3f, 0.05f, 1).room(0.30f, 1.8f); }));
    _out.push_back(sound("item_music_box", -17, [](Sfx& s) { s.run(0, 0.15f, musicBox, {86, 81, 83, 78, 79, 74, 78, 81}, 0.9f, 0.42f, 0.3f); for (int i = 0; i < 16; ++i) { s.play(0.075f * i, tick, 92, 0.03f, 0.05f, 0.3f); } s.room(0.30f, 2.0f); }));
    _out.push_back(sound("item_thread", -17, [](Sfx& s) { s.run(0, 0.055f, harp, {62, 66, 69, 74, 78, 81, 86, 90, 93}, 0.8f, 0.30f, 0.6f).air(0.1f, 600, 4600, 1.2f, 0.8f, 0.30f, 0.4f, 1.5f).tone(0.2f, SINE, 440, 1760, 0.6f, 0.10f, 0.3f, 1).room(0.32f, 2.0f); }));
    _out.push_back(sound("item_bell", -16, [](Sfx& s) { for (int i = 0; i < 3; ++i) { s.play(0.24f * i, bell, 91, 1.4f, 0.42f, -0.2f + 0.2f * i).play(0.24f * i, glass, 98, 1.0f, 0.2f); } s.room(0.34f, 2.4f); }));
    _out.push_back(sound("item_dart", -18, [](Sfx& s) { s.play(0, pizzicato, 55, 0.2f, 0.4f).air(0.02f, 1400, 5400, 2.2f, 0.18f, 0.7f, 0.05f, 2).tone(0.02f, SINE, 900, 1500, 0.12f, 0.08f, 0.02f, 2); }));
    _out.push_back(sound("item_ice", -14, [](Sfx& s) { s.boom(0, 88, 0.25f, 0.6f).air(0, 6500, 1800, 0.6f, 0.28f, 0.7f, 0.001f, 4).run(0.01f, 0.03f, glass, {98, 94, 101, 91, 96, 89}, 0.4f, 0.24f, 0.7f).grains(0.03f, 0.5f, 26, 3000, 9000, 0.05f, 0.14f, true).room(0.22f, 1.5f, 0.15f); }));
    _out.push_back(sound("item_chart", -19, [](Sfx& s) { s.air(0, 1800, 4200, 0.8f, 0.10f, 0.45f, 0.03f, 2).air(0.12f, 2200, 3600, 0.8f, 0.12f, 0.4f, 0.03f, 2).run(0.22f, 0.07f, glass, {81, 86, 88, 93, 98}, 0.8f, 0.28f, 0.8f).room(0.30f, 2.0f); }));
    _out.push_back(sound("item_tea", -18, [](Sfx& s) { s.tone(0, SINE, 260, 540, 0.10f, 0.45f, 0.012f, 2).tone(0.14f, SINE, 300, 620, 0.10f, 0.45f, 0.012f, 2).play(0.30f, koto, 69, 0.6f, 0.35f).play(0.38f, koto, 74, 0.6f, 0.35f).play(0.46f, koto, 81, 0.8f, 0.4f).tone(0.30f, TRI, 147, 294, 0.4f, 0.22f, 0.05f, 2).room(0.16f, 1.2f); }));
    _out.push_back(sound("item_spring", -18, [](Sfx& s) { for (int i = 0; i < 9; ++i) { s.play(0.045f * i, tick, 80.0f + i, 0.03f, 0.32f).play(0.045f * i, rim, 90.0f + i, 0.03f, 0.12f); } s.play(0.44f, musicBox, 86, 0.6f, 0.4f).play(0.44f, musicBox, 93, 0.6f, 0.35f).tone(0.42f, TRI, 500, 1500, 0.12f, 0.2f, 0.01f, 2, 0, 0.08f, 30).room(0.14f, 1.1f); }));
    _out.push_back(sound("item_whistle", -17, [](Sfx& s) { s.play(0, flute, 86, 0.16f, 0.5f).play(0.20f, flute, 91, 0.55f, 0.55f).room(0.36f, 2.2f); }));
    _out.push_back(sound("item_drop", -24, [](Sfx& s) { s.boom(0, 120, 0.10f, 0.5f).play(0, rim, 62, 0.05f, 0.35f).room(0.06f, 0.5f); }));
}

void addSkills(std::vector<SoundEntry>& _out)
{
    // 音は命中の 0.3 秒前に鳴り始めるので、山がそのあたりに来るように作る
    _out.push_back(sound("skill_lantern_bash", -15, [](Sfx& s) { s.air(0, 500, 2400, 1.2f, 0.28f, 0.6f, 0.2f, 0.8f).boom(0.28f, 84, 0.25f, 0.9f).play(0.28f, anvil, 79, 0.6f, 0.4f).grains(0.29f, 0.3f, 18, 1800, 7000, 0.014f, 0.35f).room(0.12f, 1.0f); }));
    _out.push_back(sound("skill_spark_needle", -17, [](Sfx& s) { for (int i = 0; i < 5; ++i) { s.tone(0.055f * i, PULSE, 2600.0f - 180 * i, 900, 0.05f, 0.22f, 0.001f, 2.5f, -0.4f + 0.2f * i).air(0.055f * i, 6500, 3000, 1.2f, 0.05f, 0.5f, 0.001f, 4, -0.4f + 0.2f * i); } s.tone(0.28f, SAW, 1400, 180, 0.14f, 0.25f, 0.001f, 3, 0, 0.25f, 55).room(0.08f, 0.7f); }));
    _out.push_back(sound("skill_heaven_drum", -13, [](Sfx& s) { s.play(0, taiko, 45, 0.5f, 0.6f).play(0.13f, taiko, 48, 0.5f, 0.7f).play(0.27f, taiko, 38, 0.9f, 1.1f).air(0.27f, 5200, 300, 0.5f, 0.5f, 0.9f, 0.001f, 4).tone(0.27f, SAW, 1200, 60, 0.22f, 0.3f, 0.001f, 3, 0, 0.3f, 47).room(0.22f, 1.7f); }));
    _out.push_back(sound("skill_warm_light", -18, [](Sfx& s) { s.run(0, 0.08f, musicBox, {74, 78, 81, 86}, 0.9f, 0.36f, 0.4f).play(0, choir, 62, 0.5f, 0.16f).play(0, choir, 69, 0.5f, 0.14f).air(0, 500, 1600, 0.8f, 0.6f, 0.2f, 0.2f, 2).room(0.32f, 2.0f); }));
    _out.push_back(sound("skill_bell_hammer", -14, [](Sfx& s) { s.air(0, 350, 1300, 1.0f, 0.26f, 0.5f, 0.2f, 0.6f).boom(0.27f, 62, 0.35f, 0.9f).play(0.27f, bell, 50, 2.0f, 0.8f).room(0.24f, 2.2f); }));
    _out.push_back(sound("skill_dusk_breath", -16, [](Sfx& s) { s.air(0, 260, 900, 0.9f, 0.75f, 0.9f, 0.22f, 1.8f).tone(0.02f, SAW, 98, 65, 0.7f, 0.22f, 0.2f, 1.5f, 0, 0.05f, 12).air(0.1f, 1800, 600, 2.0f, 0.55f, 0.3f, 0.12f, 2).soften(3200).room(0.22f, 1.6f, 0.5f); }));
    _out.push_back(sound("skill_bonfire_wave", -14, [](Sfx& s) { s.air(0, 300, 1900, 0.6f, 0.75f, 1.0f, 0.18f, 2.2f).air(0.12f, 140, 420, 0.7f, 0.6f, 0.8f, 0.12f, 2).grains(0.05f, 0.7f, 44, 900, 5200, 0.018f, 0.5f).tone(0.05f, SINE, 70, 130, 0.5f, 0.4f, 0.15f, 1.5f).room(0.12f, 1.0f); }));
    _out.push_back(sound("skill_tide_spear", -15, [](Sfx& s) { s.air(0, 700, 3600, 1.3f, 0.30f, 0.7f, 0.2f, 0.6f).air(0.26f, 3400, 500, 0.6f, 0.55f, 0.9f, 0.004f, 3.2f).grains(0.28f, 0.5f, 24, 500, 1900, 0.05f, 0.28f, true).tone(0.22f, SINE, 260, 90, 0.3f, 0.35f, 0.01f, 2.5f).room(0.18f, 1.3f); }));
    _out.push_back(sound("skill_root_sip", -17, [](Sfx& s) { for (int i = 0; i < 4; ++i) { s.play(0.07f * i, pizzicato, 43.0f + 3 * i, 0.2f, 0.42f); } s.air(0.05f, 500, 1500, 1.6f, 0.25f, 0.4f, 0.1f, 1).tone(0.30f, SINE, 330, 880, 0.35f, 0.28f, 0.05f, 2, 0, 0.05f, 9).play(0.42f, musicBox, 81, 0.6f, 0.25f).room(0.14f, 1.1f); }));
    _out.push_back(sound("skill_lullaby_pollen", -18, [](Sfx& s) { s.run(0, 0.13f, musicBox, {86, 83, 79, 81, 76}, 0.9f, 0.34f, 0.5f).air(0, 4200, 2200, 1.0f, 0.8f, 0.16f, 0.2f, 2).grains(0.05f, 0.8f, 16, 2200, 5600, 0.09f, 0.07f, true).room(0.34f, 2.2f); }));
    _out.push_back(sound("skill_ink_bomb", -16, [](Sfx& s) { s.tone(0, SINE, 380, 760, 0.12f, 0.35f, 0.01f, 1.5f).air(0.02f, 600, 1500, 1.4f, 0.24f, 0.35f, 0.1f, 1).air(0.28f, 1500, 260, 0.7f, 0.34f, 0.9f, 0.002f, 3.5f).grains(0.29f, 0.35f, 16, 160, 700, 0.06f, 0.4f, true).room(0.08f, 0.7f); }));
    _out.push_back(sound("skill_moon_cut", -14, [](Sfx& s) { s.air(0.06f, 1200, 6800, 1.8f, 0.24f, 0.9f, 0.16f, 0.8f).tone(0.24f, SINE, 3520, 1760, 0.45f, 0.22f, 0.002f, 3).play(0.26f, glass, 98, 0.9f, 0.38f).play(0.26f, anvil, 93, 0.6f, 0.28f).air(0.26f, 7000, 2500, 0.7f, 0.12f, 0.7f, 0.001f, 4).room(0.22f, 1.6f, 0.2f); }));
    _out.push_back(sound("skill_feather_flurry", -16, [](Sfx& s) { for (int i = 0; i < 4; ++i) { s.air(0.02f + 0.085f * i, 1300.0f + 250 * i, 4600, 1.6f, 0.10f, 0.7f, 0.04f, 2.5f, i % 2 == 0 ? -0.4f : 0.4f).play(0.05f + 0.085f * i, rim, 76.0f + 2 * i, 0.05f, 0.25f); } s.room(0.10f, 0.8f); }));
    _out.push_back(sound("skill_earth_rumble", -13, [](Sfx& s) { s.tone(0, SINE, 46, 38, 1.0f, 0.7f, 0.1f, 1.8f, 0, 0.08f, 17).boom(0.26f, 44, 0.7f, 1.1f).air(0, 180, 90, 0.7f, 1.0f, 1.0f, 0.15f, 2).grains(0.25f, 0.7f, 40, 220, 2000, 0.05f, 0.45f).room(0.16f, 1.4f, 0.5f); }));
    _out.push_back(sound("skill_frost_ray", -15, [](Sfx& s) { s.tone(0, SINE, 1200, 3200, 0.5f, 0.20f, 0.08f, 1, -0.2f, 0.012f, 31).tone(0, SINE, 1800, 4700, 0.5f, 0.12f, 0.08f, 1, 0.2f, 0.012f, 27).air(0, 5200, 7600, 1.8f, 0.6f, 0.4f, 0.1f, 1.5f).run(0.28f, 0.035f, glass, {96, 101, 93, 98, 89}, 0.6f, 0.26f, 0.7f).grains(0.30f, 0.5f, 18, 3500, 9000, 0.05f, 0.12f, true).room(0.28f, 1.8f, 0.12f); }));
    _out.push_back(sound("skill_tailwind", -17, [](Sfx& s) { s.air(0, 500, 2800, 1.4f, 0.55f, 0.8f, 0.2f, 1.2f, -0.6f).air(0.12f, 700, 3600, 1.4f, 0.55f, 0.7f, 0.2f, 1.4f, 0.6f).run(0.10f, 0.05f, harp, {74, 78, 81, 85, 88}, 0.5f, 0.28f, 0.6f).room(0.20f, 1.4f); }));
    _out.push_back(sound("skill_self_burn", -12, [](Sfx& s) { s.air(0, 260, 2600, 0.7f, 0.30f, 0.8f, 0.24f, 0.3f).tone(0, SAW, 90, 260, 0.28f, 0.25f, 0.15f, 0.3f).boom(0.28f, 54, 0.6f, 1.2f).air(0.28f, 3600, 260, 0.5f, 0.7f, 1.0f, 0.001f, 3.5f).grains(0.30f, 0.7f, 40, 900, 6000, 0.018f, 0.5f).room(0.16f, 1.3f); }));
    _out.push_back(sound("skill_dawn_bell", -15, [](Sfx& s) { s.play(0, bell, 74, 2.2f, 0.7f).play(0.24f, bell, 81, 2.0f, 0.42f).run(0.30f, 0.07f, musicBox, {86, 90, 93, 98}, 0.9f, 0.24f, 0.5f).play(0.05f, choir, 66, 0.8f, 0.14f).room(0.36f, 2.8f); }));
    _out.push_back(sound("skill_stone_hail", -14, [](Sfx& s) { s.air(0, 1800, 500, 1.2f, 0.28f, 0.4f, 0.1f, 1); for (int i = 0; i < 4; ++i) { const float at = 0.22f + 0.075f * i; s.boom(at, 78.0f - 6 * i, 0.22f, 0.7f).play(at, rim, 58.0f - 2 * i, 0.06f, 0.5f, -0.3f + 0.2f * i).grains(at, 0.15f, 8, 500, 2600, 0.03f, 0.35f); } s.room(0.14f, 1.1f); }));
    _out.push_back(sound("skill_whirl_fan", -15, [](Sfx& s) { for (int i = 0; i < 3; ++i) { s.air(0.10f * i, 450.0f + 150 * i, 2600.0f + 500 * i, 1.7f, 0.30f, 0.8f, 0.14f, 1.4f, i == 0 ? -0.7f : i == 1 ? 0.7f : 0.0f); } s.play(0, shime, 72, 0.1f, 0.4f).room(0.14f, 1.1f); }));
    _out.push_back(sound("skill_mirror_shard", -14, [](Sfx& s) { s.tone(0, SINE, 2200, 4400, 0.24f, 0.16f, 0.12f, 0.5f).run(0.22f, 0.028f, glass, {103, 96, 100, 91, 98, 94, 88}, 0.6f, 0.30f, 0.8f).air(0.24f, 8000, 3200, 0.6f, 0.22f, 0.7f, 0.001f, 4).grains(0.26f, 0.5f, 22, 3200, 9500, 0.05f, 0.14f, true).room(0.24f, 1.6f, 0.12f); }));
    _out.push_back(sound("skill_starfall", -14, [](Sfx& s) { for (int i = 0; i < 6; ++i) { const float at = 0.06f * i, pan = -0.7f + 0.28f * i; s.tone(at, SINE, 3200.0f - 220 * i, 700, 0.22f, 0.20f, 0.004f, 1.8f, pan).play(at + 0.18f, musicBox, 98.0f - 3 * i, 0.6f, 0.26f, pan).air(at + 0.18f, 3000, 700, 0.8f, 0.10f, 0.5f, 0.001f, 4, pan); } s.boom(0.30f, 70, 0.3f, 0.5f).room(0.28f, 1.9f); }));
    _out.push_back(sound("skill_night_dew", -17, [](Sfx& s) { for (int i = 0; i < 9; ++i) { const float f = s.rng.range(600, 1500); s.tone(0.04f * i + 0.05f * s.rng.uni(), SINE, f, f * 1.7f, 0.06f, 0.36f, 0.002f, 3, s.rng.bi() * 0.8f); } s.tone(0.10f, TRI, 196, 147, 0.6f, 0.26f, 0.1f, 2, 0, 0.05f, 8).air(0.20f, 700, 1700, 0.9f, 0.6f, 0.3f, 0.1f, 2.5f).room(0.26f, 1.7f); }));
    _out.push_back(sound("skill_deep_breath", -17, [](Sfx& s) { s.air(0, 500, 1500, 0.9f, 0.42f, 0.7f, 0.3f, 0.3f).air(0.45f, 1300, 420, 0.9f, 0.6f, 0.5f, 0.06f, 2).run(0.42f, 0.07f, musicBox, {69, 74, 78, 81, 86}, 1.0f, 0.34f, 0.4f).play(0.40f, choir, 62, 0.6f, 0.14f).room(0.30f, 2.1f); }));
    _out.push_back(sound("skill_thorn_cage", -15, [](Sfx& s) { for (int i = 0; i < 6; ++i) { const float pan = -0.6f + 0.24f * i; s.play(0.05f * i, lute, 50.0f + 3 * (i % 3), 0.12f, 0.42f, pan).air(0.05f * i, 1200, 3800, 1.6f, 0.08f, 0.4f, 0.02f, 3, pan); } s.play(0.32f, rim, 60, 0.05f, 0.6f).boom(0.32f, 86, 0.2f, 0.6f).room(0.12f, 0.9f); }));
    _out.push_back(sound("skill_snow_lullaby", -17, [](Sfx& s) { s.run(0, 0.14f, glass, {90, 86, 83, 81, 78}, 1.0f, 0.32f, 0.5f).air(0, 1500, 3800, 1.6f, 1.0f, 0.22f, 0.35f, 1.5f).grains(0.1f, 0.8f, 18, 3500, 8000, 0.07f, 0.06f, true).room(0.38f, 2.6f, 0.15f); }));
    _out.push_back(sound("skill_sunset_feast", -14, [](Sfx& s) { s.air(0, 1600, 200, 1.0f, 0.34f, 0.7f, 0.22f, 0.4f).tone(0, SAW, 165, 55, 0.5f, 0.32f, 0.05f, 1.5f, 0, 0.05f, 19).boom(0.28f, 64, 0.3f, 0.8f).air(0.28f, 1100, 500, 1.4f, 0.10f, 0.8f, 0.001f, 4).tone(0.42f, SINE, 262, 784, 0.35f, 0.24f, 0.05f, 2, 0, 0.04f, 9).room(0.18f, 1.4f, 0.45f); }));
    _out.push_back(sound("skill_comet_thrust", -12, [](Sfx& s) { s.tone(0, SAW, 220, 1760, 0.28f, 0.24f, 0.15f, 0.2f).air(0, 500, 6200, 1.0f, 0.30f, 0.8f, 0.24f, 0.2f).boom(0.28f, 58, 0.5f, 1.1f).air(0.28f, 5200, 400, 0.5f, 0.5f, 0.9f, 0.001f, 3.5f).run(0.30f, 0.04f, musicBox, {98, 93, 90, 86}, 0.6f, 0.26f, 0.6f).room(0.20f, 1.6f); }));
    _out.push_back(sound("skill_fireworks", -13, [](Sfx& s) { for (int i = 0; i < 4; ++i) { const float at = 0.11f * i, pan = i % 2 == 0 ? -0.5f : 0.5f; s.tone(at, SINE, 900, 2600, 0.14f, 0.12f, 0.03f, 0.5f, pan, 0.03f, 25).boom(at + 0.13f, 82.0f - 5 * i, 0.3f, 0.7f).air(at + 0.13f, 4200, 700, 0.5f, 0.25f, 0.6f, 0.001f, 4, pan).grains(at + 0.16f, 0.45f, 14, 2600, 8000, 0.014f, 0.35f); } s.room(0.18f, 1.5f); }));
    _out.push_back(sound("skill_great_dawn", -11, [](Sfx& s) { s.air(0, 200, 5200, 0.6f, 0.34f, 0.8f, 0.28f, 0.1f).play(0, choir, 62, 1.2f, 0.26f, -0.3f).play(0, choir, 69, 1.2f, 0.24f, 0.3f).play(0.10f, choir, 78, 1.1f, 0.2f).boom(0.30f, 46, 0.9f, 1.2f).play(0.30f, bell, 74, 2.4f, 0.6f).play(0.30f, brass, 74, 0.7f, 0.24f, -0.2f).play(0.30f, brass, 81, 0.7f, 0.22f, 0.2f).run(0.34f, 0.05f, musicBox, {86, 90, 93, 98, 102}, 1.0f, 0.26f, 0.7f).air(0.30f, 6000, 700, 0.5f, 0.9f, 0.6f, 0.002f, 3).room(0.34f, 2.8f); }));
}
} // namespace

std::vector<SoundEntry> allSounds()
{
    std::vector<SoundEntry> out;
    addInterface(out);
    addSteps(out);
    addCombat(out);
    addEvents(out);
    addTraps(out);
    addItems(out);
    addSkills(out);
    return out;
}
