#include "Synth.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <deque>

#include <vorbis/vorbisenc.h>

namespace synth
{
// ---------------------------------------------------------------- フィルター

namespace
{
Biquad normalized(float _b0, float _b1, float _b2, float _a0, float _a1, float _a2)
{
    Biquad q;
    q.b0 = _b0 / _a0; q.b1 = _b1 / _a0; q.b2 = _b2 / _a0; q.a1 = _a1 / _a0; q.a2 = _a2 / _a0;
    return q;
}

float safeFreq(float _f) { return std::min(std::max(_f, 10.0f), RATE * 0.45f); }

float polyBlep(float _t, float _dt)
{
    if (_t < _dt) { const float x = _t / _dt; return x + x - x * x - 1.0f; }
    if (_t > 1.0f - _dt) { const float x = (_t - 1.0f) / _dt; return x * x + x + x + 1.0f; }
    return 0.0f;
}

float sawAt(float _phase, float _dt) { return 2.0f * _phase - 1.0f - polyBlep(_phase, _dt); }

float pulseAt(float _phase, float _dt, float _duty)
{
    float second = _phase + 1.0f - _duty;
    if (second >= 1.0f) { second -= 1.0f; }
    return (_phase < _duty ? 1.0f : -1.0f) + polyBlep(_phase, _dt) - polyBlep(second, _dt) - (2.0f * _duty - 1.0f);
}

float advance(float& _phase, float _dt)
{
    _phase += _dt;
    if (_phase >= 1.0f) { _phase -= 1.0f; }
    return _phase;
}

/// @brief 立ち上がり・保ち・消え際
float envelope(float _t, float _dur, float _attack, float _release)
{
    const float up = _attack <= 0.0f ? 1.0f : std::min(1.0f, _t / _attack);
    const float rise = up * up * (3.0f - 2.0f * up);
    if (_t <= _dur) { return rise; }
    const float down = 1.0f - std::min(1.0f, (_t - _dur) / _release);
    return rise * down * down;
}

Mono scaledToPeak(Mono _m, float _vel)
{
    float top = 1e-6f;
    for (float v : _m) { top = std::max(top, std::fabs(v)); }
    for (float& v : _m) { v *= _vel / top; }
    return _m;
}

struct PluckTone { float t60, bright, pick, release; };

/// @brief 弦をはじいた音（遅延の輪のなかを、雑音が回りながら丸くなっていく）
Mono pluck(float _freq, float _dur, float _vel, const PluckTone& _tone, Rng& _rng)
{
    const float period = RATE / _freq;
    const float damp = 0.5f - 0.42f * std::min(1.0f, _tone.bright * (0.55f + 0.45f * _vel));
    const float t60 = std::min(6.0f, std::max(0.25f, _tone.t60 * std::pow(220.0f / _freq, 0.45f)));
    const float loop = std::pow(10.0f, -3.0f / (_freq * t60));
    int n = static_cast<int>(period - damp - 0.1f);
    const float frac = period - damp - static_cast<float>(n);
    const float ap = (1.0f - frac) / (1.0f + frac);
    n = std::max(2, n);

    std::vector<float> line(n);
    float smooth = 0.0f;
    const float open = 0.25f + 0.75f * _tone.bright * (0.4f + 0.6f * _vel);
    for (float& v : line) { smooth += (_rng.bi() - smooth) * open; v = smooth; }
    const int shift = std::max(1, static_cast<int>(n * _tone.pick));
    std::vector<float> comb(n);
    float mean = 0.0f;
    for (int i = 0; i < n; ++i) { comb[i] = line[i] - 0.9f * line[(i + n - shift) % n]; mean += comb[i] / n; }
    for (int i = 0; i < n; ++i) { line[i] = comb[i] - mean; }

    Mono out(samples(std::min(_dur + 2.0f / _tone.release, t60 * 1.2f)));
    float last = 0.0f, apIn = 0.0f, apOut = 0.0f;
    int at = 0;
    for (size_t i = 0; i < out.size(); ++i)
    {
        const float x = line[at];
        const float filtered = loop * ((1.0f - damp) * x + damp * last);
        last = x;
        const float y = ap * filtered + apIn - ap * apOut;
        apIn = filtered; apOut = y;
        line[at] = y;
        at = (at + 1) % n;
        const float t = static_cast<float>(i) / RATE;
        out[i] = x * (t > _dur ? std::exp(-(t - _dur) * _tone.release) : 1.0f);
    }
    const size_t fade = std::min<size_t>(out.size(), 400), rise = std::min<size_t>(out.size(), 40);
    for (size_t i = 0; i < fade; ++i) { out[out.size() - 1 - i] *= static_cast<float>(i) / fade; }
    for (size_t i = 0; i < rise; ++i) { out[i] *= static_cast<float>(i) / rise; }
    return out;
}

Mono drumBody(float _freq, float _drop, float _dropTime, const std::vector<Mode>& _modes, float _len)
{
    Mono out(samples(_len));
    std::vector<float> phase(_modes.size(), 0.0f);
    for (size_t i = 0; i < out.size(); ++i)
    {
        const float t = static_cast<float>(i) / RATE, bend = 1.0f + _drop * std::exp(-t / _dropTime);
        for (size_t k = 0; k < _modes.size(); ++k)
        {
            phase[k] += _freq * _modes[k].ratio * bend / RATE;
            out[i] += _modes[k].gain * std::exp(-6.9f * t / _modes[k].t60) * std::sin(2.0f * PI_F * phase[k]);
        }
    }
    return out;
}

void mixInto(Mono& _dst, const Mono& _src, float _gain)
{
    if (_dst.size() < _src.size()) { _dst.resize(_src.size(), 0.0f); }
    for (size_t i = 0; i < _src.size(); ++i) { _dst[i] += _src[i] * _gain; }
}

/// @brief 少しずつずれたノコギリ波を重ねる（弦・合唱・管の素）
struct SawStack
{
    std::vector<float> phase, ratio, vibPhase, vibRate;
    SawStack(int _voices, float _spread, Rng& _rng)
    {
        for (int i = 0; i < _voices; ++i)
        {
            const float place = _voices == 1 ? 0.0f : 2.0f * i / (_voices - 1) - 1.0f;
            phase.push_back(_rng.uni());
            ratio.push_back(cents(place * _spread + _rng.bi() * _spread * 0.25f));
            vibPhase.push_back(_rng.uni());
            vibRate.push_back(_rng.range(4.6f, 5.8f));
        }
    }
    float run(float _freq, float _vibCents)
    {
        float sum = 0.0f;
        for (size_t k = 0; k < phase.size(); ++k)
        {
            advance(vibPhase[k], vibRate[k] / RATE);
            const float dt = _freq * ratio[k] * (1.0f + 0.000578f * _vibCents * std::sin(2.0f * PI_F * vibPhase[k])) / RATE;
            sum += sawAt(advance(phase[k], dt), dt);
        }
        return sum / static_cast<float>(phase.size());
    }
};
} // namespace

Biquad Biquad::lowpass(float _f, float _q)
{
    const float w = 2.0f * PI_F * safeFreq(_f) / RATE, c = std::cos(w), a = std::sin(w) / (2.0f * _q);
    return normalized((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + a, -2 * c, 1 - a);
}

Biquad Biquad::highpass(float _f, float _q)
{
    const float w = 2.0f * PI_F * safeFreq(_f) / RATE, c = std::cos(w), a = std::sin(w) / (2.0f * _q);
    return normalized((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + a, -2 * c, 1 - a);
}

Biquad Biquad::bandpass(float _f, float _q)
{
    const float w = 2.0f * PI_F * safeFreq(_f) / RATE, c = std::cos(w), a = std::sin(w) / (2.0f * _q);
    return normalized(a, 0, -a, 1 + a, -2 * c, 1 - a);
}

Biquad Biquad::peak(float _f, float _q, float _db)
{
    const float w = 2.0f * PI_F * safeFreq(_f) / RATE, c = std::cos(w), a = std::sin(w) / (2.0f * _q), g = std::pow(10.0f, _db / 40.0f);
    return normalized(1 + a * g, -2 * c, 1 - a * g, 1 + a / g, -2 * c, 1 - a / g);
}

Biquad Biquad::highShelf(float _f, float _db)
{
    const float w = 2.0f * PI_F * safeFreq(_f) / RATE, c = std::cos(w), g = std::pow(10.0f, _db / 40.0f);
    const float a = std::sin(w) / 2.0f * std::sqrt(2.0f), s = 2.0f * std::sqrt(g) * a;
    return normalized(g * ((g + 1) + (g - 1) * c + s), -2 * g * ((g - 1) + (g + 1) * c), g * ((g + 1) + (g - 1) * c - s),
        (g + 1) - (g - 1) * c + s, 2 * ((g - 1) - (g + 1) * c), (g + 1) - (g - 1) * c - s);
}

void Svf::run(float _x, float _f, float _q)
{
    const float g = std::tan(PI_F * safeFreq(_f) / RATE), k = 1.0f / _q, a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
    const float v3 = _x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
    ic1 = 2.0f * v1 - ic1; ic2 = 2.0f * v2 - ic2;
    low = v2; band = v1; high = _x - k * v1 - v2;
}

void Stereo::add(const Mono& _src, float _at, float _gain, float _pan)
{
    const size_t start = static_cast<size_t>(std::max(0, samples(_at)));
    ensure(start + _src.size());
    const float angle = (std::min(1.0f, std::max(-1.0f, _pan)) + 1.0f) * PI_F * 0.25f;
    const float gl = _gain * std::cos(angle) * 1.4142f, gr = _gain * std::sin(angle) * 1.4142f;
    for (size_t i = 0; i < _src.size(); ++i) { l[start + i] += _src[i] * gl; r[start + i] += _src[i] * gr; }
}

void Stereo::add(const Stereo& _src, float _gain)
{
    ensure(_src.l.size());
    for (size_t i = 0; i < _src.l.size(); ++i) { l[i] += _src.l[i] * _gain; r[i] += _src.r[i] * _gain; }
}

// ---------------------------------------------------------------- 弦をはじく

Mono koto(float _freq, float _dur, float _vel, Rng& _rng)
{
    Mono m = pluck(_freq, _dur, _vel, {3.4f, 0.95f, 0.11f, 2.6f}, _rng);
    Biquad::peak(430.0f, 1.2f, 3.0f).apply(m);
    Biquad::peak(2600.0f, 0.9f, 3.5f).apply(m);
    return scaledToPeak(std::move(m), _vel);
}

Mono harp(float _freq, float _dur, float _vel, Rng& _rng)
{
    Mono m = pluck(_freq, _dur, _vel, {3.8f, 0.55f, 0.32f, 1.8f}, _rng);
    return scaledToPeak(std::move(m), _vel);
}

Mono lute(float _freq, float _dur, float _vel, Rng& _rng)
{
    Mono m = pluck(_freq, _dur, _vel, {1.3f, 0.85f, 0.18f, 5.0f}, _rng);
    Biquad::peak(700.0f, 1.0f, 4.5f).apply(m);
    Mono slap = noise(1800.0f, 900.0f, 1.2f, 0.03f, 0.001f, 6.0f, _rng);
    m = scaledToPeak(std::move(m), _vel);
    mixInto(m, slap, 0.28f * _vel);
    return m;
}

Mono pizzicato(float _freq, float _dur, float _vel, Rng& _rng)
{
    Mono m = pluck(_freq, std::min(_dur, 0.35f), _vel, {0.8f, 0.32f, 0.25f, 7.0f}, _rng);
    m = scaledToPeak(std::move(m), _vel);
    mixInto(m, drumBody(_freq, 0.0f, 0.02f, {{1.0f, 1.0f, 0.35f}}, 0.35f), 0.4f * _vel);
    return m;
}

// ---------------------------------------------------------------- 鳴り物

Mono modal(float _freq, const std::vector<Mode>& _modes, float _len, float _strike, Rng* _rng)
{
    Mono out(samples(_len));
    for (const Mode& mode : _modes)
    {
        const float f = _freq * mode.ratio;
        if (f > RATE * 0.44f) { continue; }
        const float w = 2.0f * PI_F * f / RATE, r = std::pow(10.0f, -3.0f / (mode.t60 * RATE)), c = 2.0f * r * std::cos(w), d = r * r;
        float y1 = 0.0f, y2 = -mode.gain * std::sin(w) / r; // 正弦波を1つずつ減らしながら回す
        for (float& v : out)
        {
            const float y = c * y1 - d * y2;
            y2 = y1; y1 = y;
            v += y;
        }
    }
    for (size_t i = 0; i < std::min<size_t>(out.size(), 24); ++i) { out[i] *= static_cast<float>(i) / 24.0f; }
    if (_strike > 0.0f && _rng != nullptr)
    {
        mixInto(out, noise(5200.0f, 3000.0f, 0.8f, 0.018f, 0.0005f, 5.0f, *_rng), _strike);
    }
    const size_t fade = std::min<size_t>(out.size(), 900);
    for (size_t i = 0; i < fade; ++i) { out[out.size() - 1 - i] *= static_cast<float>(i) / fade; }
    return out;
}

Mono musicBox(float _freq, float, float _vel, Rng& _rng)
{
    const float t = std::min(3.0f, 2.3f * std::pow(523.0f / _freq, 0.5f));
    return scaledToPeak(modal(_freq, {{1.0f, 1.0f, t}, {2.003f, 0.16f, t * 0.6f}, {3.01f, 0.10f, t * 0.4f}, {6.27f, 0.20f * _vel, t * 0.16f}, {11.2f, 0.06f * _vel, t * 0.07f}}, t * 0.85f, 0.10f * _vel, &_rng), _vel);
}

Mono glass(float _freq, float, float _vel, Rng& _rng)
{
    const float t = std::min(3.6f, 2.8f * std::pow(660.0f / _freq, 0.4f));
    return scaledToPeak(modal(_freq, {{1.0f, 1.0f, t}, {1.0035f, 0.55f, t * 0.9f}, {2.32f, 0.26f, t * 0.55f}, {4.25f, 0.14f * _vel, t * 0.28f}, {6.63f, 0.07f * _vel, t * 0.15f}}, t * 0.85f, 0.05f * _vel, &_rng), _vel);
}

Mono bell(float _freq, float, float _vel, Rng& _rng)
{
    const float t = std::min(7.0f, 5.5f * std::pow(261.0f / _freq, 0.5f));
    return scaledToPeak(modal(_freq, {{0.5f, 0.55f, t}, {1.0f, 0.9f, t * 0.8f}, {1.183f, 0.55f, t * 0.6f}, {1.506f, 0.35f, t * 0.5f}, {2.0f, 0.8f, t * 0.45f}, {2.514f, 0.28f, t * 0.3f}, {2.662f, 0.24f, t * 0.28f}, {3.011f, 0.22f, t * 0.22f}, {4.166f, 0.18f * _vel, t * 0.14f}, {5.433f, 0.12f * _vel, t * 0.1f}}, t * 0.8f, 0.12f * _vel, &_rng), _vel);
}

Mono marimba(float _freq, float, float _vel, Rng& _rng)
{
    const float t = std::min(1.4f, 0.62f * std::pow(330.0f / _freq, 0.6f));
    return scaledToPeak(modal(_freq, {{1.0f, 1.0f, t}, {3.93f, 0.30f * _vel, t * 0.28f}, {9.24f, 0.12f * _vel, t * 0.1f}}, t, 0.10f * _vel, &_rng), _vel);
}

// ---------------------------------------------------------------- 息と弓

Mono flute(float _freq, float _dur, float _vel, Rng& _rng)
{
    const float attack = std::min(0.07f, _dur * 0.4f), release = 0.14f;
    Mono out(samples(_dur + release));
    Svf breath, chiff;
    float phase = _rng.uni(), vib = _rng.uni();
    const float amps[] = {1.0f, 0.38f, 0.21f, 0.08f, 0.045f, 0.02f};
    for (size_t i = 0; i < out.size(); ++i)
    {
        const float t = static_cast<float>(i) / RATE, env = envelope(t, _dur, attack, release);
        const float vibDepth = 13.0f * std::min(1.0f, std::max(0.0f, (t - 0.22f) / 0.5f));
        const float scoop = -38.0f * std::exp(-t / 0.035f);
        advance(vib, 5.1f / RATE);
        const float f = _freq * (1.0f + 0.000578f * (scoop + vibDepth * std::sin(2.0f * PI_F * vib)));
        advance(phase, f / RATE);
        float v = 0.0f;
        for (int k = 0; k < 6; ++k)
        {
            if (f * (k + 1) < RATE * 0.42f) { v += amps[k] * std::pow(env, 1.0f + k * 0.5f) * std::sin(2.0f * PI_F * phase * (k + 1)); }
        }
        const float n = _rng.bi();
        breath.run(n, f * 2.0f, 3.0f);
        chiff.run(n, std::min(9000.0f, f * 4.5f), 1.0f);
        out[i] = v * (1.0f + 0.05f * std::sin(2.0f * PI_F * vib)) + env * (0.20f * breath.band + 0.05f * chiff.band) + 0.45f * chiff.band * std::exp(-t / 0.022f) * std::min(1.0f, t / 0.006f);
    }
    return scaledToPeak(std::move(out), _vel);
}

Mono strings(float _freq, float _dur, float _vel, Rng& _rng)
{
    const float attack = std::min(0.11f, _dur * 0.3f), release = std::min(0.32f, 0.10f + _dur * 0.5f);
    Mono out(samples(_dur + release));
    SawStack saws(5, 9.0f, _rng);
    Svf lp;
    for (size_t i = 0; i < out.size(); ++i)
    {
        const float t = static_cast<float>(i) / RATE, env = envelope(t, _dur, attack, release);
        lp.run(saws.run(_freq, 9.0f), std::min(8500.0f, 500.0f + _freq * (2.2f + 3.2f * _vel) * (0.5f + 0.5f * env)), 0.75f);
        out[i] = lp.low * env;
    }
    Biquad::highpass(_freq * 0.6f).apply(out);
    return scaledToPeak(std::move(out), _vel);
}

Mono pad(float _freq, float _dur, float _vel, Rng& _rng)
{
    const float attack = std::min(0.7f, _dur * 0.4f), release = 1.1f;
    Mono out(samples(_dur + release));
    SawStack saws(5, 13.0f, _rng);
    Svf lp;
    const float slow = _rng.uni();
    for (size_t i = 0; i < out.size(); ++i)
    {
        const float t = static_cast<float>(i) / RATE, env = envelope(t, _dur, attack, release);
        lp.run(saws.run(_freq, 4.0f), 320.0f + _freq * (1.5f + 0.5f * std::sin(2.0f * PI_F * (slow + t * 0.13f))), 0.6f);
        out[i] = lp.low * env;
    }
    return scaledToPeak(std::move(out), _vel);
}

Mono choir(float _freq, float _dur, float _vel, Rng& _rng)
{
    const float attack = std::min(0.32f, _dur * 0.4f), release = 0.7f;
    Mono out(samples(_dur + release));
    SawStack saws(6, 15.0f, _rng);
    // 「あ」と「お」の間の口の形
    Biquad f1 = Biquad::bandpass(560.0f, 5.0f), f2 = Biquad::bandpass(980.0f, 7.0f), f3 = Biquad::bandpass(2500.0f, 9.0f), body = Biquad::lowpass(420.0f);
    for (size_t i = 0; i < out.size(); ++i)
    {
        const float t = static_cast<float>(i) / RATE, env = envelope(t, _dur, attack, release);
        const float x = saws.run(_freq, 17.0f) + _rng.bi() * 0.05f;
        out[i] = env * (1.0f * f1.run(x) + 0.62f * f2.run(x) + 0.22f * f3.run(x) + 0.35f * body.run(x));
    }
    return scaledToPeak(std::move(out), _vel);
}

Mono brass(float _freq, float _dur, float _vel, Rng& _rng)
{
    const float attack = std::min(0.05f, _dur * 0.3f), release = 0.16f;
    Mono out(samples(_dur + release));
    SawStack saws(4, 6.0f, _rng);
    Svf lp;
    for (size_t i = 0; i < out.size(); ++i)
    {
        const float t = static_cast<float>(i) / RATE, env = envelope(t, _dur, attack, release);
        const float open = env * (0.62f + 0.38f * std::exp(-t / 0.13f));
        const float f = _freq * cents(-22.0f * std::exp(-t / 0.03f));
        lp.run(saws.run(f, t > 0.3f ? 8.0f : 0.0f), std::min(9000.0f, _freq * (1.2f + 7.0f * _vel * open) + 150.0f), 0.85f);
        out[i] = std::tanh(lp.low * 1.6f) * env;
    }
    return scaledToPeak(std::move(out), _vel);
}

// ---------------------------------------------------------------- 低音と電子音

Mono bass(float _freq, float _dur, float _vel, Rng&)
{
    const float release = 0.10f;
    Mono out(samples(_dur + release));
    float phase = 0.0f;
    for (size_t i = 0; i < out.size(); ++i)
    {
        const float t = static_cast<float>(i) / RATE;
        advance(phase, _freq * (1.0f + 0.03f * std::exp(-t / 0.012f)) / RATE);
        const float p = 2.0f * PI_F * phase, tone = std::exp(-t * 2.4f);
        // 小さなスピーカーでも低音の動きが分かるように、倍音を多めに残す
        const float v = std::sin(p) + (0.34f + 0.34f * tone) * std::sin(2.0f * p) + (0.12f + 0.22f * tone) * std::sin(3.0f * p) + (0.04f + 0.10f * tone) * std::sin(5.0f * p);
        out[i] = std::tanh(v * 1.25f) * envelope(t, _dur, 0.006f, release) * (0.45f + 0.55f * std::exp(-t * 1.5f));
    }
    return scaledToPeak(std::move(out), _vel);
}

namespace
{
Mono chip(float _freq, float _dur, float _vel, float _duty)
{
    const float release = 0.05f;
    Mono out(samples(_dur + release));
    float phase = 0.0f;
    Biquad lp = Biquad::lowpass(7200.0f);
    for (size_t i = 0; i < out.size(); ++i)
    {
        const float t = static_cast<float>(i) / RATE;
        const float vib = t > 0.18f ? 0.0045f * std::sin(2.0f * PI_F * 6.0f * t) : 0.0f, dt = _freq * (1.0f + vib) / RATE;
        // 音量が16段階で下がっていくのは、昔の音源の名残り
        const float level = std::ceil((0.45f + 0.55f * std::exp(-t * 4.5f)) * envelope(t, _dur, 0.002f, release) * 15.0f) / 15.0f;
        out[i] = lp.run(pulseAt(advance(phase, dt), dt, _duty) * level);
    }
    return scaledToPeak(std::move(out), _vel);
}
} // namespace

Mono pulse(float _freq, float _dur, float _vel, Rng&) { return chip(_freq, _dur, _vel, 0.5f); }
Mono pulseThin(float _freq, float _dur, float _vel, Rng&) { return chip(_freq, _dur, _vel, 0.25f); }

Mono chipBass(float _freq, float _dur, float _vel, Rng&)
{
    const float release = 0.03f;
    Mono out(samples(_dur + release));
    float phase = 0.0f;
    Biquad lp = Biquad::lowpass(3600.0f);
    for (size_t i = 0; i < out.size(); ++i)
    {
        const float t = static_cast<float>(i) / RATE, p = advance(phase, _freq / RATE);
        const float tri = p < 0.5f ? 4.0f * p - 1.0f : 3.0f - 4.0f * p;
        out[i] = lp.run(std::round(tri * 7.5f) / 7.5f) * envelope(t, _dur, 0.003f, release);
    }
    return scaledToPeak(std::move(out), _vel);
}

// ---------------------------------------------------------------- 打楽器

Mono taiko(float _freq, float, float _vel, Rng& _rng)
{
    Mono m = drumBody(_freq, 0.9f, 0.028f, {{1.0f, 1.0f, 1.05f}, {1.59f, 0.42f, 0.5f}, {2.14f, 0.24f, 0.34f}, {2.65f, 0.16f, 0.22f}, {3.6f, 0.08f, 0.14f}}, 1.2f);
    mixInto(m, noise(1500.0f, 260.0f, 0.7f, 0.07f, 0.001f, 5.0f, _rng), 0.75f * _vel);
    for (float& v : m) { v = std::tanh(v * (0.9f + 0.6f * _vel)); }
    return scaledToPeak(std::move(m), _vel);
}

Mono shime(float _freq, float, float _vel, Rng& _rng)
{
    Mono m = drumBody(_freq, 0.22f, 0.012f, {{1.0f, 1.0f, 0.16f}, {1.62f, 0.6f, 0.12f}, {2.3f, 0.4f, 0.09f}, {3.1f, 0.2f, 0.06f}}, 0.2f);
    mixInto(m, noise(3800.0f, 2200.0f, 0.9f, 0.05f, 0.0008f, 5.0f, _rng), 0.9f);
    return scaledToPeak(std::move(m), _vel);
}

Mono frameDrum(float _freq, float, float _vel, Rng& _rng)
{
    Mono m = drumBody(_freq, 0.35f, 0.02f, {{1.0f, 1.0f, 0.55f}, {1.7f, 0.3f, 0.25f}, {2.5f, 0.14f, 0.12f}}, 0.6f);
    mixInto(m, noise(900.0f, 300.0f, 0.8f, 0.04f, 0.001f, 5.0f, _rng), 0.35f);
    return scaledToPeak(std::move(m), _vel);
}

Mono rim(float _freq, float, float _vel, Rng& _rng)
{
    return scaledToPeak(modal(_freq, {{1.0f, 1.0f, 0.09f}, {2.41f, 0.5f, 0.05f}, {4.1f, 0.25f, 0.03f}}, 0.12f, 0.3f, &_rng), _vel);
}

Mono shaker(float, float, float _vel, Rng& _rng)
{
    return scaledToPeak(noise(7200.0f, 8600.0f, 1.3f, 0.075f, 0.022f, 3.2f, _rng), _vel);
}

Mono hat(float, float _dur, float _vel, Rng& _rng)
{
    Mono m = noise(9500.0f, 9000.0f, 0.7f, std::min(0.3f, std::max(0.05f, _dur)), 0.0008f, 5.5f, _rng);
    Biquad::highpass(6800.0f).apply(m);
    return scaledToPeak(std::move(m), _vel);
}

Mono snare(float _freq, float, float _vel, Rng& _rng)
{
    Mono m = drumBody(_freq, 0.3f, 0.015f, {{1.0f, 0.8f, 0.17f}, {1.7f, 0.4f, 0.1f}}, 0.28f);
    Mono n = noise(3300.0f, 2600.0f, 0.5f, 0.24f, 0.0008f, 5.0f, _rng);
    mixInto(m, n, 0.95f);
    return scaledToPeak(std::move(m), _vel);
}

Mono cymbal(float, float _dur, float _vel, Rng& _rng)
{
    const float len = std::max(1.2f, std::min(3.0f, _dur));
    Mono m = noise(7000.0f, 5200.0f, 0.4f, len, 0.002f, 4.2f, _rng);
    Mono ring = modal(1.0f, {{3170, 0.05f, len * 0.6f}, {4238, 0.05f, len * 0.5f}, {5413, 0.05f, len * 0.5f}, {6790, 0.04f, len * 0.4f}, {8221, 0.04f, len * 0.3f}}, len);
    mixInto(m, ring, 1.0f);
    Biquad::highpass(2500.0f).apply(m);
    return scaledToPeak(std::move(m), _vel);
}

Mono gong(float _freq, float, float _vel, Rng& _rng)
{
    std::vector<Mode> modes;
    for (int i = 0; i < 26; ++i)
    {
        const float ratio = 1.0f + 0.37f * i + 0.21f * _rng.uni();
        modes.push_back({ratio, (0.35f + 0.65f * _rng.uni()) / (1.0f + 0.18f * i), 5.0f / (1.0f + 0.16f * i)});
    }
    Mono m = modal(_freq, modes, 4.6f);
    for (size_t i = 0; i < m.size(); ++i) { m[i] *= std::min(1.0f, 0.25f + static_cast<float>(i) / (RATE * 0.09f)); }
    return scaledToPeak(std::move(m), _vel);
}

Mono anvil(float _freq, float, float _vel, Rng& _rng)
{
    return scaledToPeak(modal(_freq, {{1.0f, 1.0f, 0.9f}, {1.47f, 0.7f, 0.7f}, {2.09f, 0.8f, 0.5f}, {2.56f, 0.4f, 0.4f}, {3.39f, 0.5f, 0.3f}, {4.7f, 0.3f, 0.2f}}, 1.0f, 0.5f, &_rng), _vel);
}

Mono tick(float _freq, float, float _vel, Rng& _rng)
{
    return scaledToPeak(modal(_freq, {{1.0f, 1.0f, 0.035f}, {1.83f, 0.7f, 0.028f}, {3.2f, 0.4f, 0.018f}}, 0.06f, 0.5f, &_rng), _vel);
}

// ---------------------------------------------------------------- 効果音の素

Mono sweep(Shape _shape, float _f0, float _f1, float _dur, float _attack, float _curve, float _vibrato, float _vibratoHz)
{
    Mono out(samples(_dur));
    float phase = 0.0f;
    for (size_t i = 0; i < out.size(); ++i)
    {
        const float t = static_cast<float>(i) / RATE, x = t / _dur;
        const float f = _f0 * std::pow(_f1 / _f0, x) * (1.0f + _vibrato * std::sin(2.0f * PI_F * _vibratoHz * t)), dt = f / RATE;
        const float p = advance(phase, dt);
        float v = 0.0f;
        switch (_shape)
        {
        case Shape::SINE: v = std::sin(2.0f * PI_F * p); break;
        case Shape::TRIANGLE: v = p < 0.5f ? 4.0f * p - 1.0f : 3.0f - 4.0f * p; break;
        case Shape::SAW: v = sawAt(p, dt); break;
        case Shape::PULSE: v = pulseAt(p, dt, 0.25f); break;
        }
        out[i] = v * std::min(1.0f, t / std::max(0.0005f, _attack)) * std::exp(-_curve * x) * std::min(1.0f, (1.0f - x) * 12.0f);
    }
    return out;
}

Mono noise(float _f0, float _f1, float _q, float _dur, float _attack, float _curve, Rng& _rng)
{
    Mono out(samples(_dur));
    Svf bp;
    for (size_t i = 0; i < out.size(); ++i)
    {
        const float t = static_cast<float>(i) / RATE, x = t / _dur;
        bp.run(_rng.bi(), _f0 * std::pow(_f1 / _f0, x), _q);
        out[i] = bp.band * (0.8f + 0.5f / _q) * std::min(1.0f, t / std::max(0.0005f, _attack)) * std::exp(-_curve * x) * std::min(1.0f, (1.0f - x) * 12.0f);
    }
    return out;
}

// ---------------------------------------------------------------- 空間

Stereo reverb(const Stereo& _in, float _t60, float _damp, float _size, float _tail)
{
    constexpr int LINES = 8;
    const float base[LINES] = {0.0297f, 0.0371f, 0.0411f, 0.0437f, 0.0533f, 0.0599f, 0.0673f, 0.0731f};
    std::array<std::vector<float>, LINES> line;
    std::array<int, LINES> at{};
    std::array<float, LINES> feed{}, state{};
    for (int k = 0; k < LINES; ++k)
    {
        line[k].assign(samples(base[k] * _size), 0.0f);
        feed[k] = std::pow(10.0f, -3.0f * base[k] * _size / _t60);
    }
    struct AllPass { std::vector<float> buf; int at = 0; float run(float _x) { const float d = buf[at], y = d - 0.6f * _x; buf[at] = _x + 0.6f * y; at = (at + 1) % static_cast<int>(buf.size()); return y; } };
    std::array<std::array<AllPass, 4>, 2> diffuse;
    const float ap[2][4] = {{0.0047f, 0.0036f, 0.0127f, 0.0093f}, {0.0051f, 0.0039f, 0.0117f, 0.0101f}};
    for (int c = 0; c < 2; ++c) { for (int k = 0; k < 4; ++k) { diffuse[c][k].buf.assign(samples(ap[c][k]), 0.0f); } }

    const size_t pre = samples(0.016f), n = _in.l.size();
    Stereo out(n + samples(_tail));
    Biquad hpL = Biquad::highpass(170.0f), hpR = hpL;
    for (size_t i = 0; i < out.l.size(); ++i)
    {
        float in[2] = {0.0f, 0.0f};
        if (i >= pre && i - pre < n) { in[0] = hpL.run(_in.l[i - pre]); in[1] = hpR.run(_in.r[i - pre]); }
        for (int c = 0; c < 2; ++c) { for (AllPass& a : diffuse[c]) { in[c] = a.run(in[c]); } }
        float taps[LINES], sum = 0.0f;
        for (int k = 0; k < LINES; ++k)
        {
            state[k] += (line[k][at[k]] - state[k]) * (1.0f - _damp);
            taps[k] = state[k] * feed[k];
            sum += taps[k];
        }
        for (int k = 0; k < LINES; ++k)
        {
            line[k][at[k]] = taps[k] - sum * (2.0f / LINES) + in[k & 1] * 0.5f;
            at[k] = (at[k] + 1) % static_cast<int>(line[k].size());
        }
        out.l[i] = 0.5f * (taps[0] - taps[2] + taps[4] - taps[6] + 0.4f * taps[1]);
        out.r[i] = 0.5f * (taps[1] - taps[3] + taps[5] - taps[7] + 0.4f * taps[0]);
    }
    return out;
}

Stereo echo(const Stereo& _in, float _time, float _feedback, float _tail)
{
    const size_t n = _in.l.size(), d = samples(_time);
    Stereo out(n + samples(_tail));
    Biquad lpL = Biquad::lowpass(3600.0f), lpR = lpL;
    for (size_t i = d; i < out.l.size(); ++i)
    {
        const float dry = i - d < n ? 0.5f * (_in.l[i - d] + _in.r[i - d]) : 0.0f;
        out.l[i] = lpL.run(dry + _feedback * out.r[i - d]);
        out.r[i] = lpR.run(_feedback * out.l[i - d]);
    }
    return out;
}

Stereo widen(const Stereo& _in, float _amount)
{
    Stereo out = _in;
    const auto read = [](const Mono& _m, float _pos) {
        if (_pos < 0.0f) { return 0.0f; }
        const size_t i = static_cast<size_t>(_pos);
        const float f = _pos - static_cast<float>(i);
        return i + 1 < _m.size() ? _m[i] * (1.0f - f) + _m[i + 1] * f : 0.0f;
    };
    for (size_t i = 0; i < out.l.size(); ++i)
    {
        const float t = static_cast<float>(i) / RATE;
        const float dl = (0.0125f + 0.0021f * std::sin(2.0f * PI_F * 0.43f * t)) * RATE, dr = (0.0147f + 0.0021f * std::sin(2.0f * PI_F * 0.37f * t + 1.7f)) * RATE;
        out.l[i] = _in.l[i] + _amount * read(_in.r, static_cast<float>(i) - dl);
        out.r[i] = _in.r[i] + _amount * read(_in.l, static_cast<float>(i) - dr);
    }
    return out;
}

// ---------------------------------------------------------------- 仕上げ

namespace
{
/// @brief 耳の感じ方に合わせた重み（K特性）をかけた2乗値
std::vector<double> weightedPower(const Stereo& _s)
{
    std::vector<double> p(_s.l.size(), 0.0);
    for (const Mono* ch : {&_s.l, &_s.r})
    {
        Biquad shelf = Biquad::highShelf(1681.0f, 4.0f), hp = Biquad::highpass(38.0f, 0.5f);
        for (size_t i = 0; i < ch->size(); ++i) { const double v = hp.run(shelf.run((*ch)[i])); p[i] += v * v; }
    }
    return p;
}
} // namespace

float loudness(const Stereo& _s)
{
    const std::vector<double> p = weightedPower(_s);
    const size_t block = samples(0.4f), hop = samples(0.1f);
    std::vector<double> blocks;
    for (size_t at = 0; at + block <= p.size(); at += hop)
    {
        double sum = 0.0;
        for (size_t i = at; i < at + block; ++i) { sum += p[i]; }
        blocks.push_back(sum / block);
    }
    const auto toDb = [](double _v) { return -0.691 + 10.0 * std::log10(_v + 1e-12); };
    double gate = -70.0;
    for (int pass = 0; pass < 2; ++pass)
    {
        double sum = 0.0;
        int count = 0;
        for (double b : blocks) { if (toDb(b) > gate) { sum += b; ++count; } }
        if (count == 0) { return -70.0f; }
        if (pass == 1) { return static_cast<float>(toDb(sum / count)); }
        gate = toDb(sum / count) - 10.0;
    }
    return -70.0f;
}

float loudestMoment(const Stereo& _s)
{
    const std::vector<double> p = weightedPower(_s);
    const size_t block = std::min<size_t>(samples(0.09f), std::max<size_t>(1, p.size()));
    double sum = 0.0, best = 1e-12;
    for (size_t i = 0; i < p.size(); ++i)
    {
        sum += p[i];
        if (i >= block) { sum -= p[i - block]; }
        best = std::max(best, sum / static_cast<double>(samples(0.09f)));
    }
    return static_cast<float>(10.0 * std::log10(best));
}

float peak(const Stereo& _s)
{
    float top = 0.0f;
    for (size_t i = 0; i < _s.l.size(); ++i) { top = std::max(top, std::max(std::fabs(_s.l[i]), std::fabs(_s.r[i]))); }
    return top;
}

void gain(Stereo& _s, float _db)
{
    const float g = std::pow(10.0f, _db / 20.0f);
    for (float& v : _s.l) { v *= g; }
    for (float& v : _s.r) { v *= g; }
}

void filter(Stereo& _s, Biquad _f, bool _loop)
{
    for (Mono* ch : {&_s.l, &_s.r})
    {
        Biquad f = _f;
        if (_loop) { for (float v : *ch) { f.run(v); } } // 1周ぶん回してから使い、つなぎ目の段差をなくす
        f.apply(*ch);
    }
}

void limit(Stereo& _s, float _ceiling, bool _loop)
{
    const int n = static_cast<int>(_s.l.size()), w = samples(0.004f);
    if (n <= 2 * w) { return; }
    std::vector<float> need(n), held(n);
    for (int i = 0; i < n; ++i) { need[i] = std::min(1.0f, _ceiling / std::max(1e-6f, std::max(std::fabs(_s.l[i]), std::fabs(_s.r[i])))); }
    const auto idx = [&](int i) { return _loop ? (i % n + n) % n : std::min(n - 1, std::max(0, i)); };
    std::deque<int> low;
    for (int i = -w; i < n + w; ++i) // 前後 w のなかの最小値
    {
        while (!low.empty() && need[idx(low.back())] >= need[idx(i)]) { low.pop_back(); }
        low.push_back(i);
        while (low.front() < i - 2 * w) { low.pop_front(); }
        const int center = i - w;
        if (center >= 0 && center < n) { held[center] = need[idx(low.front())]; }
    }
    double sum = 0.0;
    for (int i = -w; i <= w; ++i) { sum += held[idx(i)]; }
    for (int i = 0; i < n; ++i)
    {
        const float g = static_cast<float>(sum / (2 * w + 1));
        _s.l[i] *= g; _s.r[i] *= g;
        sum += held[idx(i + w + 1)] - held[idx(i - w)];
    }
}

void foldTail(Stereo& _s, size_t _loopSamples)
{
    for (Mono* ch : {&_s.l, &_s.r})
    {
        for (size_t i = _loopSamples; i < ch->size(); ++i) { (*ch)[i % _loopSamples] += (*ch)[i]; }
        ch->resize(_loopSamples, 0.0f);
    }
}

bool writeOgg(const std::string& _path, const Stereo& _s, float _quality, const std::string& _title)
{
    FILE* file = std::fopen(_path.c_str(), "wb");
    if (file == nullptr) { return false; }
    vorbis_info info;
    vorbis_info_init(&info);
    if (vorbis_encode_init_vbr(&info, 2, RATE, _quality) != 0) { std::fclose(file); return false; }
    vorbis_comment comment;
    vorbis_comment_init(&comment);
    vorbis_comment_add_tag(&comment, "TITLE", _title.c_str());
    vorbis_comment_add_tag(&comment, "ALBUM", "ヨモシビ");
    vorbis_dsp_state dsp;
    vorbis_block block;
    vorbis_analysis_init(&dsp, &info);
    vorbis_block_init(&dsp, &block);
    ogg_stream_state stream;
    ogg_stream_init(&stream, 1);

    ogg_page page;
    ogg_packet packet, head, tags, code;
    const auto put = [&]() { std::fwrite(page.header, 1, page.header_len, file); std::fwrite(page.body, 1, page.body_len, file); };
    vorbis_analysis_headerout(&dsp, &comment, &head, &tags, &code);
    ogg_stream_packetin(&stream, &head);
    ogg_stream_packetin(&stream, &tags);
    ogg_stream_packetin(&stream, &code);
    while (ogg_stream_flush(&stream, &page) != 0) { put(); }

    const size_t total = _s.l.size();
    for (size_t at = 0;;)
    {
        const size_t count = std::min<size_t>(1024, total - at);
        if (count > 0)
        {
            float** buffer = vorbis_analysis_buffer(&dsp, static_cast<int>(count));
            for (size_t i = 0; i < count; ++i) { buffer[0][i] = _s.l[at + i]; buffer[1][i] = _s.r[at + i]; }
        }
        vorbis_analysis_wrote(&dsp, static_cast<int>(count));
        while (vorbis_analysis_blockout(&dsp, &block) == 1)
        {
            vorbis_analysis(&block, nullptr);
            vorbis_bitrate_addblock(&block);
            while (vorbis_bitrate_flushpacket(&dsp, &packet) != 0)
            {
                ogg_stream_packetin(&stream, &packet);
                while (ogg_stream_pageout(&stream, &page) != 0) { put(); }
            }
        }
        if (count == 0) { break; }
        at += count;
    }
    while (ogg_stream_flush(&stream, &page) != 0) { put(); }

    ogg_stream_clear(&stream);
    vorbis_block_clear(&block);
    vorbis_dsp_clear(&dsp);
    vorbis_comment_clear(&comment);
    vorbis_info_clear(&info);
    return std::fclose(file) == 0;
}
} // namespace synth
