#include "Score.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <sstream>

using namespace synth;

namespace
{
int pitchClass(const std::string& _text, size_t& _at)
{
    static const int steps[] = {9, 11, 0, 2, 4, 5, 7}; // A B C D E F G
    int pc = steps[_text[_at++] - 'A'];
    while (_at < _text.size() && (_text[_at] == '#' || _text[_at] == 'b')) { pc += _text[_at++] == '#' ? 1 : -1; }
    return (pc + 12) % 12;
}

std::vector<int> chordTones(const std::string& _quality, bool& _known)
{
    static const std::vector<std::pair<std::string, std::vector<int>>> table = {
        {"", {0, 4, 7}}, {"m", {0, 3, 7}}, {"7", {0, 4, 7, 10}}, {"m7", {0, 3, 7, 10}}, {"maj7", {0, 4, 7, 11}}, {"6", {0, 4, 7, 9}}, {"m6", {0, 3, 7, 9}},
        {"add9", {0, 4, 7, 14}}, {"madd9", {0, 3, 7, 14}}, {"9", {0, 4, 10, 14}}, {"m9", {0, 3, 10, 14}}, {"maj9", {0, 4, 11, 14}}, {"sus4", {0, 5, 7}}, {"sus2", {0, 2, 7}},
        {"7sus4", {0, 5, 7, 10}}, {"m7b5", {0, 3, 6, 10}}, {"dim", {0, 3, 6}}, {"aug", {0, 4, 8}}, {"5", {0, 7}},
    };
    for (const auto& entry : table) { if (entry.first == _quality) { _known = true; return entry.second; } }
    _known = false;
    return {0, 4, 7};
}

/// @brief 楽器ごとの音量の補正。長くのびる音は大きく、すぐ消える音は小さく聞こえるので、その差をならす
float voiceTrim(Voice _voice)
{
    static const std::vector<std::pair<Voice, float>> table = {
        {flute, -5.0f}, {koto, 3.0f}, {lute, 3.0f}, {harp, 4.0f}, {marimba, 3.0f}, {musicBox, 2.0f}, {glass, 3.0f}, {bell, 5.0f}, {strings, 3.0f}, {pulseThin, 2.0f},
        {frameDrum, 6.0f}, {shime, 9.0f}, {rim, 9.0f}, {shaker, 8.0f}, {hat, 9.0f}, {snare, 10.0f}, {tick, 9.0f}, {anvil, 6.0f}, {cymbal, 4.0f}, {bass, -3.0f}, {pizzicato, 2.0f}, {taiko, -1.0f}, {nullptr, 7.0f},
    };
    for (const auto& entry : table) { if (entry.first == _voice) { return std::pow(10.0f, entry.second / 20.0f); } }
    return 1.0f;
}
} // namespace

Song::Song(std::string _title, float _bpm, int _beatsPerBar, int _bars, uint32_t _seed)
    : mTitle(std::move(_title)), mBpm(_bpm), mBeatsPerBar(_beatsPerBar), mBars(_bars), mRng(_seed)
{
}

void Song::chords(const std::string& _text)
{
    std::stringstream bars(_text);
    std::string bar;
    int index = 0;
    mChords.clear();
    while (std::getline(bars, bar, '|'))
    {
        std::stringstream words(bar);
        std::vector<std::string> names;
        for (std::string w; words >> w;) { names.push_back(w); }
        if (names.empty()) { continue; }
        for (size_t i = 0; i < names.size(); ++i)
        {
            Chord c;
            c.name = names[i];
            size_t at = 0;
            c.root = c.low = pitchClass(c.name, at);
            const size_t slash = c.name.find('/');
            bool known = false;
            c.tones = chordTones(c.name.substr(at, slash == std::string::npos ? std::string::npos : slash - at), known);
            if (slash != std::string::npos) { size_t low = slash + 1; c.low = pitchClass(c.name, low); }
            if (!known) { std::printf("  %s: 知らない和音 %s\n", mTitle.c_str(), c.name.c_str()); ++mProblems; }
            c.beats = static_cast<float>(mBeatsPerBar) / names.size();
            c.start = index * mBeatsPerBar + i * c.beats;
            mChords.push_back(c);
        }
        ++index;
    }
    if (index != mBars) { std::printf("  %s: 和音が %d 小節ぶんある（曲は %d 小節）\n", mTitle.c_str(), index, mBars); ++mProblems; }
}

Song::Track& Song::track(Track _settings)
{
    mTracks.push_back(std::make_unique<Track>(std::move(_settings)));
    return *mTracks.back();
}

float Song::swung(float _beat) const
{
    const float whole = std::floor(_beat), part = _beat - whole;
    return whole + (part < 0.5f ? part * 2.0f * mSwing : mSwing + (part - 0.5f) * 2.0f * (1.0f - mSwing));
}

const Chord& Song::chordAt(float _beat) const
{
    for (const Chord& c : mChords) { if (_beat < c.start + c.beats - 0.001f) { return c; } }
    return mChords.back();
}

void Song::note(Track& _t, float _beat, float _beats, float _midi, float _vel)
{
    // 人が弾いたように、時刻と強さをほんの少しだけずらす
    const float at = std::max(0.0f, swung(_beat) * secondsPerBeat() + mRng.bi() * 0.005f);
    const float vel = std::min(1.0f, _vel * (1.0f + 0.07f * mRng.bi()));
    const float midi = _midi + _t.transpose;
    const float pan = _t.pan + _t.spread * std::min(1.0f, std::max(-1.0f, (midi - 69.0f) / 18.0f));
    _t.buffer.add(_t.voice(midiToHz(midi), _beats * secondsPerBeat(), vel, mRng), at, _t.gain, pan);
}

void Song::melody(Track& _t, int _bar, const std::string& _mml, float _vel)
{
    static const int steps[] = {9, 11, 0, 2, 4, 5, 7};
    float beat = static_cast<float>(_bar * mBeatsPerBar);
    int octave = 5, bar = _bar;
    size_t i = 0;
    const auto readLength = [&]() {
        float total = 0.0f;
        do
        {
            if (i < _mml.size() && _mml[i] == '_') { ++i; } // _ でつないで伸ばす
            int n = 0;
            while (i < _mml.size() && std::isdigit(static_cast<unsigned char>(_mml[i])) != 0) { n = n * 10 + (_mml[i++] - '0'); }
            float beats = 4.0f / static_cast<float>(n == 0 ? 4 : n), dot = beats * 0.5f;
            while (i < _mml.size() && _mml[i] == '.') { beats += dot; dot *= 0.5f; ++i; }
            total += beats;
        } while (i < _mml.size() && _mml[i] == '_');
        return total;
    };
    while (i < _mml.size())
    {
        const char c = _mml[i++];
        if (c == 'o') { octave = _mml[i++] - '0'; }
        else if (c == '>') { ++octave; }
        else if (c == '<') { --octave; }
        else if (c == 'r') { beat += readLength(); }
        else if (c == '|')
        {
            ++bar;
            if (std::fabs(beat - static_cast<float>(bar * mBeatsPerBar)) > 0.01f)
            {
                std::printf("  %s: %d 小節目の長さが合わない（%.2f 拍ずれ）\n", mTitle.c_str(), bar, beat - bar * mBeatsPerBar);
                ++mProblems;
                beat = static_cast<float>(bar * mBeatsPerBar);
            }
        }
        else if (c >= 'a' && c <= 'g')
        {
            int pitch = steps[c - 'a'];
            while (i < _mml.size() && (_mml[i] == '+' || _mml[i] == '-')) { pitch += _mml[i++] == '+' ? 1 : -1; }
            const float len = readLength(), inBar = std::fmod(beat, static_cast<float>(mBeatsPerBar));
            const float accent = inBar < 0.01f ? 1.06f : std::fmod(beat, 1.0f) > 0.01f ? 0.92f : 1.0f;
            note(_t, beat, len * 0.96f, static_cast<float>(12 * (octave + 1) + pitch), _vel * accent);
            beat += len;
        }
    }
    const float rest = std::fmod(beat, static_cast<float>(mBeatsPerBar));
    if (rest > 0.01f && rest < mBeatsPerBar - 0.01f) { std::printf("  %s: 旋律の終わりが小節の途中（%.2f 拍）\n", mTitle.c_str(), rest); ++mProblems; }
    if (beat > mBars * mBeatsPerBar + 0.01f) { std::printf("  %s: 旋律が曲の終わりを越えている\n", mTitle.c_str()); ++mProblems; }
}

void Song::sustain(Track& _t, int _bar, int _bars, int _low, float _vel, int _voices)
{
    const float from = static_cast<float>(_bar * mBeatsPerBar), to = from + _bars * mBeatsPerBar;
    for (const Chord& c : mChords)
    {
        if (c.start < from - 0.01f || c.start >= to - 0.01f) { continue; }
        // どの和音も同じ高さのあたりに置き、音の動きをなめらかにする
        std::vector<int> notes;
        for (int tone : c.tones)
        {
            int n = c.root + tone;
            while (n < _low) { n += 12; }
            while (n >= _low + 12) { n -= 12; }
            notes.push_back(n);
        }
        std::sort(notes.begin(), notes.end());
        for (int k = 0; k < std::min<int>(_voices, static_cast<int>(notes.size())); ++k)
        {
            note(_t, c.start, c.beats * 0.98f, static_cast<float>(notes[k]), _vel);
        }
    }
}

void Song::arpeggio(Track& _t, int _bar, int _bars, const std::string& _pattern, float _step, int _low, float _vel, float _hold)
{
    const float from = static_cast<float>(_bar * mBeatsPerBar), to = from + _bars * mBeatsPerBar;
    size_t k = 0;
    for (float beat = from; beat < to - 0.01f; beat += _step, ++k)
    {
        const char p = _pattern[k % _pattern.size()];
        if (std::isdigit(static_cast<unsigned char>(p)) == 0) { continue; }
        const Chord& c = chordAt(beat);
        std::vector<int> notes;
        for (int tone : c.tones)
        {
            int n = c.root + tone;
            while (n < _low) { n += 12; }
            while (n >= _low + 12) { n -= 12; }
            notes.push_back(n);
        }
        std::sort(notes.begin(), notes.end());
        const int index = p - '0', count = static_cast<int>(notes.size());
        const float accent = std::fmod(beat, 1.0f) < 0.01f ? 1.0f : 0.86f;
        note(_t, beat, _step * _hold, static_cast<float>(notes[index % count] + 12 * (index / count)), _vel * accent);
    }
}

void Song::bassline(Track& _t, int _bar, int _bars, const std::string& _pattern, float _step, int _low, float _vel)
{
    const float from = static_cast<float>(_bar * mBeatsPerBar);
    const int count = static_cast<int>(std::lround(_bars * mBeatsPerBar / _step)), size = static_cast<int>(_pattern.size());
    for (int k = 0; k < count; ++k)
    {
        const char p = _pattern[k % size];
        if (p == '-' || p == '.') { continue; }
        int hold = 1;
        while (k + hold < count && _pattern[(k + hold) % size] == '-') { ++hold; }
        const float beat = from + k * _step;
        const Chord& c = chordAt(beat);
        int n = c.low;
        while (n < _low) { n += 12; }
        const auto tone = [&](size_t _i) { return _i < c.tones.size() ? c.tones[_i] % 12 : 0; };
        const int rootShift = (c.root - c.low + 12) % 12;
        if (p == '5') { n += c.tones.size() == 2 ? 7 : (rootShift + tone(2)) % 12; }
        else if (p == '3') { n += (rootShift + tone(1)) % 12; }
        else if (p == '8') { n += 12; }
        note(_t, beat, hold * _step * 0.95f, static_cast<float>(n), _vel * (p == 'R' ? 1.0f : 0.88f));
    }
}

void Song::beat(Track& _t, int _bar, int _bars, const std::string& _pattern, float _step, float _tune, float _vel)
{
    const float from = static_cast<float>(_bar * mBeatsPerBar);
    const int count = static_cast<int>(std::lround(_bars * mBeatsPerBar / _step));
    for (int k = 0; k < count; ++k)
    {
        const char p = _pattern[k % _pattern.size()];
        const float level = p == 'X' ? 1.0f : p == 'x' ? 0.68f : p == 'o' ? 0.4f : 0.0f;
        if (level > 0.0f) { note(_t, from + k * _step, _step, _tune, _vel * level); }
    }
}

void Song::wind(Track& _t, float _low, float _high, float _q, float _cycles, float _gain)
{
    // 曲より少し長く作り、はみ出した分を頭と入れ替わるように重ねる
    const float total = length(), cross = 3.0f;
    for (int side = 0; side < 2; ++side)
    {
        Mono out(samples(total + cross));
        Svf bp;
        const float phase = mRng.uni();
        for (size_t i = 0; i < out.size(); ++i)
        {
            const float t = static_cast<float>(i) / RATE, s = 0.5f + 0.5f * std::sin(2.0f * PI_F * (phase + t / total * _cycles)) * std::cos(2.0f * PI_F * t / total * (_cycles + 2.0f));
            bp.run(mRng.bi(), _low * std::pow(_high / _low, s), _q);
            const float in = std::sqrt(std::min(1.0f, t / cross)), outFade = std::sqrt(std::min(1.0f, std::max(0.0f, (total + cross - t) / cross)));
            out[i] = bp.band * (0.35f + 0.65f * s) * in * outFade * _gain;
        }
        _t.buffer.add(out, 0.0f, 0.7071f, side == 0 ? -1.0f : 1.0f);
    }
}

Stereo Song::render(float _lufs, bool _loop)
{
    const size_t loop = static_cast<size_t>(std::lround(length() * RATE));
    Stereo dry(loop), room(loop), far(loop);
    for (auto& entry : mTracks)
    {
        Track& t = *entry;
        if (t.buffer.l.empty()) { continue; }
        if (t.highCut > 0.0f) { filter(t.buffer, Biquad::lowpass(t.highCut)); }
        const Stereo wide = t.width > 0.0f ? widen(t.buffer, t.width) : std::move(t.buffer);
        const float level = voiceTrim(t.voice);
        dry.add(wide, level);
        room.add(wide, level * t.room);
        if (t.echo > 0.0f) { far.add(wide, level * t.echo); }
        t.buffer = Stereo();
    }
    const Stereo delayed = echo(far, mEchoBeats * secondsPerBeat(), mEchoFeedback, 5.0f);
    dry.add(delayed, 1.0f);
    room.add(delayed, 0.35f);
    dry.add(reverb(room, mRoomTime, mRoomDamp, mRoomSize, mRoomTime * 1.3f), 1.0f);

    if (_loop) { foldTail(dry, loop); }
    filter(dry, Biquad::highpass(36.0f), _loop);
    filter(dry, Biquad::highShelf(3800.0f, mAir), _loop);
    // 大きい所だけを少し抑え、ゲームの効果音と混ざっても聞こえるようにする
    gain(dry, _lufs - loudness(dry));
    limit(dry, 0.62f, _loop);
    gain(dry, _lufs - loudness(dry));
    limit(dry, 0.86f, _loop);
    if (!_loop) // 1度だけ鳴らす曲は、ひびきが聞こえなくなったところで終える
    {
        size_t end = dry.l.size();
        const float quiet = peak(dry) * 0.006f;
        while (end > 1 && std::fabs(dry.l[end - 1]) < quiet && std::fabs(dry.r[end - 1]) < quiet) { --end; }
        dry.l.resize(end); dry.r.resize(end);
        const size_t fade = std::min<size_t>(end, RATE / 2);
        for (size_t i = 0; i < fade; ++i) { const float g = static_cast<float>(i) / fade; dry.l[end - 1 - i] *= g; dry.r[end - 1 - i] *= g; }
    }
    return dry;
}
