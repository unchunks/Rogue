// 曲と効果音を合成して書き出す道具。
//   cmake --build build --target bake_audio
//   build/bake_audio assets          すべて作り直す
//   build/bake_audio assets boss     名前に boss を含むものだけ作る
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "audio/Audio.h"

using namespace synth;

namespace
{
/// @brief 前後の無音を落とし、大きさをそろえる
void finishSound(Stereo& _s, float _level)
{
    size_t end = _s.l.size();
    const float quiet = peak(_s) * 0.0012f;
    while (end > 1 && std::fabs(_s.l[end - 1]) < quiet && std::fabs(_s.r[end - 1]) < quiet) { --end; }
    _s.l.resize(end); _s.r.resize(end);
    filter(_s, Biquad::highpass(35.0f));
    gain(_s, _level - loudestMoment(_s));
    limit(_s, 0.89f, false);
    const size_t fade = std::min<size_t>(end, 256);
    for (size_t i = 0; i < fade; ++i) { const float g = static_cast<float>(i) / fade; _s.l[end - 1 - i] *= g; _s.r[end - 1 - i] *= g; }
}
} // namespace

int main(int _argc, char** _argv)
{
    if (_argc < 2) { std::printf("使い方: bake_audio <assets フォルダー> [名前の一部]\n"); return 1; }
    const std::filesystem::path root = _argv[1];
    const std::string only = _argc > 2 ? _argv[2] : "";
    std::error_code error;
    std::filesystem::create_directories(root / "music", error);
    std::filesystem::create_directories(root / "sound", error);

    std::vector<std::function<void()>> jobs;
    std::mutex print;
    std::atomic<int> failures{0};
    for (const SongEntry& song : allSongs())
    {
        if (std::string(song.file).find(only) == std::string::npos) { continue; }
        jobs.push_back([&, song]() {
            int problems = 0;
            const Stereo s = song.build(problems);
            const bool ok = writeOgg((root / "music" / (std::string(song.file) + ".ogg")).string(), s, song.quality, song.title);
            const std::lock_guard<std::mutex> lock(print);
            std::printf("%-16s %6.1f 秒  %6.1f LUFS  最大 %.2f%s\n", song.file, static_cast<float>(s.l.size()) / RATE, loudness(s), peak(s), ok ? "" : "  書き込み失敗");
            failures += problems + (ok ? 0 : 1);
        });
    }
    for (const SoundEntry& sound : allSounds())
    {
        if (sound.file.find(only) == std::string::npos) { continue; }
        jobs.push_back([&, sound]() {
            uint32_t seed = 7;
            for (char c : sound.file) { seed = seed * 31U + static_cast<unsigned char>(c); }
            Rng rng(seed);
            Stereo s = sound.build(rng);
            finishSound(s, sound.level);
            const bool ok = writeOgg((root / "sound" / (sound.file + ".ogg")).string(), s, 0.25f, sound.file);
            const std::lock_guard<std::mutex> lock(print);
            std::printf("  %-24s %5.2f 秒  最大 %.2f%s\n", sound.file.c_str(), static_cast<float>(s.l.size()) / RATE, peak(s), ok ? "" : "  書き込み失敗");
            failures += ok ? 0 : 1;
        });
    }

    std::atomic<size_t> next{0};
    std::vector<std::thread> workers;
    for (unsigned i = 0; i < std::max(1U, std::min(12U, std::thread::hardware_concurrency() / 2)); ++i)
    {
        workers.emplace_back([&]() { for (size_t at = next++; at < jobs.size(); at = next++) { jobs[at](); } });
    }
    for (std::thread& w : workers) { w.join(); }
    std::printf("%zu 個を書き出した（問題 %d 件）\n", jobs.size(), failures.load());
    return failures == 0 ? 0 : 1;
}
