#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "Synth.h"

/// @brief 和音1つぶん。start と beats の単位は拍
struct Chord
{
    std::string name;
    int root = 0;              // 0〜11
    int low = 0;               // 最低音（分数和音なら / の後ろ）
    std::vector<int> tones;    // 根音からの半音数
    float start = 0.0f;
    float beats = 0.0f;
};

/// @brief 楽譜を音にする。旋律は MML（昔ながらの文字の楽譜）、伴奏は和音の並びから作る
class Song
{
public:
    struct Track
    {
        synth::Voice voice = nullptr;
        float gain = 1.0f;     // 音量
        float pan = 0.0f;
        float room = 0.2f;     // 残響へ送る量
        float echo = 0.0f;     // こだまへ送る量
        float width = 0.0f;    // 左右への広がり
        float highCut = 0.0f;  // 高い音を丸める周波数（0なら使わない）
        float spread = 0.0f;   // 高い音ほど右へ寄せる量
        int transpose = 0;
        synth::Stereo buffer{};
    };

    Song(std::string _title, float _bpm, int _beatsPerBar, int _bars, uint32_t _seed);

    /// @brief 和音の並び。"Dm7 G7 | Cmaj7" のように、小節を | で区切る
    void chords(const std::string& _text);
    Track& track(Track _settings);

    void note(Track& _t, float _beat, float _beats, float _midi, float _vel);
    /// @brief 旋律。o5 で高さ、c4. d8 で音と長さ、r で休み、> < で1オクターブ上下、| は小節線（ずれていれば知らせる）
    void melody(Track& _t, int _bar, const std::string& _mml, float _vel = 0.8f);
    /// @brief 和音をのばす
    void sustain(Track& _t, int _bar, int _bars, int _low, float _vel, int _voices = 4);
    /// @brief 和音を散らす。数字は下から何番目の音か、- は休み
    void arpeggio(Track& _t, int _bar, int _bars, const std::string& _pattern, float _step, int _low, float _vel, float _hold = 1.0f);
    /// @brief 低音。R 根音、5 五度、3 三度、8 1オクターブ上、- は前の音をのばす、. は休み
    void bassline(Track& _t, int _bar, int _bars, const std::string& _pattern, float _step, int _low, float _vel);
    /// @brief 打楽器。X 強く、x ふつう、o 弱く
    void beat(Track& _t, int _bar, int _bars, const std::string& _pattern, float _step, float _tune, float _vel);
    /// @brief 1つの音を好きな場所へ置く（環境音など）
    void place(Track& _t, float _sec, const synth::Mono& _sound, float _gain, float _pan) { _t.buffer.add(_sound, _sec, _gain, _pan); }
    /// @brief 曲の頭と終わりがつながる、絶え間ない雑音（風や水音）
    void wind(Track& _t, float _low, float _high, float _q, float _cycles, float _gain);

    void setSwing(float _swing) { mSwing = _swing; }
    void setRoom(float _seconds, float _damp, float _size) { mRoomTime = _seconds; mRoomDamp = _damp; mRoomSize = _size; }
    /// @brief 仕上げで高い音をどれだけ明るくするか
    void setAir(float _db) { mAir = _db; }
    void setEcho(float _beats, float _feedback) { mEchoBeats = _beats; mEchoFeedback = _feedback; }

    float secondsPerBeat() const { return 60.0f / mBpm; }
    float length() const { return mBars * mBeatsPerBar * secondsPerBeat(); }
    int bars() const { return mBars; }
    int beatsPerBar() const { return mBeatsPerBar; }
    synth::Rng& rng() { return mRng; }
    const std::string& title() const { return mTitle; }
    int problems() const { return mProblems; }

    /// @brief すべてのパートを重ね、残響と音量をととのえる
    synth::Stereo render(float _lufs, bool _loop = true);

private:
    float swung(float _beat) const;
    const Chord& chordAt(float _beat) const;

    std::string mTitle;
    float mBpm;
    int mBeatsPerBar;
    int mBars;
    synth::Rng mRng;
    float mSwing = 0.5f;
    float mRoomTime = 2.2f, mRoomDamp = 0.35f, mRoomSize = 1.0f;
    float mEchoBeats = 0.75f, mEchoFeedback = 0.35f;
    float mAir = 2.0f;
    int mProblems = 0;
    std::vector<Chord> mChords;
    std::vector<std::unique_ptr<Track>> mTracks;
};
