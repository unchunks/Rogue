#pragma once

#include <functional>
#include <string>
#include <vector>

#include "Synth.h"

/// @brief 書き出す曲1つぶん
struct SongEntry
{
    const char* file;
    std::function<synth::Stereo(int& _problems)> build;
    std::string title;
    float quality = 0.2f;
};

/// @brief 書き出す効果音1つぶん。level は、いちばん大きく聞こえる瞬間の大きさ（dB）
struct SoundEntry
{
    std::string file;
    std::function<synth::Stereo(synth::Rng& _rng)> build;
    float level;
};

std::vector<SongEntry> allSongs();
std::vector<SoundEntry> allSounds();
