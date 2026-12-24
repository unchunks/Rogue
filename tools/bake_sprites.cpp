// 3Dモデルから 2D表示用のドット絵を作る道具。
//   cmake --build build --target bake_sprites
//   build/bake_sprites assets
// 影のうち最初の9種（assets/character.png の2〜10行目）は手描きの絵をそのまま写す。
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include <SDL.h>
#include <SDL_image.h>

#include "GenerateDungeon/Enum.h"
#include "Render3D/Creatures.h"

namespace
{
constexpr int CELL = 64;
constexpr int FRAMES = 4;
constexpr int DIRS = 4;
constexpr int OVER = 3; // 縮める前の倍率
constexpr int HAND_DRAWN = static_cast<int>(BALL) + 1;

struct Pixel
{
    Vec3 color;
    float depth = -1e9f;
    float light = 1.0f;
    bool solid = false;
};

using Canvas = std::vector<Pixel>;

/// @brief 斜め上から見下ろす平行投影でモデルを描く
Canvas project(const ModelInstance& _inst, int _size, float _scale, float _baseline, float _tilt)
{
    const int n = _size * OVER;
    Canvas canvas(static_cast<size_t>(n) * n);
    const VoxelModel& model = *_inst.model;
    const float c = std::cos(_tilt), s = std::sin(_tilt), k = _scale * OVER, half = model.voxelSize * k * 0.62f;
    for (size_t i = 0; i < model.parts.size() && i < _inst.pose.size(); ++i)
    {
        for (const auto& v : model.parts[i].surface)
        {
            const Vec3 p = _inst.pose[i].point(v.pos);
            const VoxelMaterial& m = Palette::Models(model.palettePage).get(v.mat);
            const Vec3 color = srgbToLinear(m.rgb) * (1.0f + std::min(m.emissive, 3.0f) * 0.22f);
            const float x = n * 0.5f + p.x * k, y = n - _baseline * OVER - (p.y * c - p.z * s) * k, depth = p.z * c + p.y * s;
            for (int py = static_cast<int>(std::floor(y - half)); py <= static_cast<int>(std::floor(y + half)); ++py)
            {
                for (int px = static_cast<int>(std::floor(x - half)); px <= static_cast<int>(std::floor(x + half)); ++px)
                {
                    if (px < 0 || py < 0 || px >= n || py >= n) { continue; }
                    Pixel& dst = canvas[static_cast<size_t>(py) * n + px];
                    if (depth > dst.depth) { dst = {color, depth, m.emissive > 0.6f ? 2.0f : 1.0f, true}; }
                }
            }
        }
    }
    // 奥行きの傾きから陰影をつける。光は左上から
    Canvas shaded = canvas;
    const int r = OVER;
    for (int y = r; y < n - r; ++y)
    {
        for (int x = r; x < n - r; ++x)
        {
            Pixel& dst = shaded[static_cast<size_t>(y) * n + x];
            if (!dst.solid || dst.light > 1.5f) { continue; }
            const auto at = [&](int _dx, int _dy) { const Pixel& q = canvas[static_cast<size_t>(y + _dy) * n + x + _dx]; return q.solid ? q.depth : dst.depth - 2.0f; };
            const float gx = std::clamp(at(r, 0) - at(-r, 0), -3.0f, 3.0f), gy = std::clamp(at(0, r) - at(0, -r), -3.0f, 3.0f);
            dst.light = std::clamp(0.92f + gx * 0.09f + gy * 0.13f, 0.50f, 1.30f);
        }
    }
    return shaded;
}

Uint32 pack(const Vec3& _linear)
{
    const auto channel = [](float v) { return static_cast<Uint32>(std::clamp(std::pow(std::clamp(v, 0.0f, 1.0f), 1.0f / 2.2f) * 17.0f + 0.5f, 0.0f, 17.0f)) * 15U; }; // 18段階に丸める
    return 0xFF000000U | channel(_linear.x) << 16 | channel(_linear.y) << 8 | channel(_linear.z);
}

/// @brief 縮めて輪郭線をつけ、_sheet の (_ox, _oy) に写す
void stamp(SDL_Surface* _sheet, const Canvas& _canvas, int _size, int _ox, int _oy)
{
    const int n = _size * OVER;
    std::vector<Uint32> out(static_cast<size_t>(_size) * _size, 0);
    for (int y = 0; y < _size; ++y)
    {
        for (int x = 0; x < _size; ++x)
        {
            Vec3 sum(0, 0, 0);
            int count = 0;
            for (int j = 0; j < OVER; ++j)
            {
                for (int i = 0; i < OVER; ++i)
                {
                    const Pixel& p = _canvas[static_cast<size_t>(y * OVER + j) * n + x * OVER + i];
                    if (p.solid) { sum = sum + p.color * std::min(p.light, 1.4f); ++count; }
                }
            }
            if (count * 2 >= OVER * OVER) { out[static_cast<size_t>(y) * _size + x] = pack(sum * (1.0f / count)); }
        }
    }
    const auto solid = [&](int x, int y) { return x >= 0 && y >= 0 && x < _size && y < _size && out[static_cast<size_t>(y) * _size + x] != 0; };
    auto* pixels = static_cast<Uint32*>(_sheet->pixels);
    for (int y = 0; y < _size; ++y)
    {
        for (int x = 0; x < _size; ++x)
        {
            Uint32 c = out[static_cast<size_t>(y) * _size + x];
            if (c == 0 && (solid(x - 1, y) || solid(x + 1, y) || solid(x, y - 1) || solid(x, y + 1))) { c = 0xFF14121EU; }
            if (c != 0) { pixels[(_oy + y) * (_sheet->pitch / 4) + _ox + x] = c; }
        }
    }
}

SDL_Surface* newSheet(int _w, int _h)
{
    SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, _w, _h, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_FillRect(s, nullptr, 0);
    return s;
}

void bakeRow(SDL_Surface* _sheet, int _row, const VoxelModel& _model, float _fit)
{
    const float yaw[DIRS] = {-PI_F * 0.5f, PI_F * 0.5f, PI_F, 0.0f}; // LEFT, RIGHT, UP, DOWN
    const float scale = _fit / std::max(18.0f, _model.height);
    for (int d = 0; d < DIRS; ++d)
    {
        for (int f = 0; f < FRAMES; ++f)
        {
            AnimState a;
            a.time = f * 0.6f;
            a.walk = 0.8f;
            a.walkPhase = f * PI_F * 0.5f;
            stamp(_sheet, project(poseModel(_model, Vec3(0, 0, 0), yaw[d], a), CELL, scale, 7.0f, 0.42f), CELL, (d * FRAMES + f) * CELL, _row * CELL);
        }
    }
}

bool save(SDL_Surface* _sheet, const std::string& _path)
{
    const bool ok = IMG_SavePNG(_sheet, _path.c_str()) == 0;
    std::printf("%s %s (%dx%d)\n", ok ? "saved" : "FAILED", _path.c_str(), _sheet->w, _sheet->h);
    SDL_FreeSurface(_sheet);
    return ok;
}
} // namespace

int main(int argc, char** argv)
{
    const std::string dir = argc > 1 ? argv[1] : "assets";
    SDL_Surface* drawn = IMG_Load((dir + "/character.png").c_str());
    if (!drawn)
    {
        std::printf("character.png が読めない: %s\n", IMG_GetError());
        return 1;
    }

    // 並び: 灯守 / 影と主（ENEMY_TYPE 順）/ 仲間（PARTNER_SPECIES 順）
    const int rows = 1 + static_cast<int>(ENEMY_TYPE_NUMBER) + static_cast<int>(PARTNER_SPECIES_COUNT);
    SDL_Surface* sheet = newSheet(CELL * FRAMES * DIRS, CELL * rows);
    bakeRow(sheet, 0, models::hero(), 46.0f);
    SDL_SetSurfaceBlendMode(drawn, SDL_BLENDMODE_NONE);
    SDL_Rect from = {0, CELL, CELL * FRAMES * DIRS, CELL * HAND_DRAWN}, to = {0, CELL, 0, 0};
    SDL_BlitSurface(drawn, &from, sheet, &to);
    SDL_FreeSurface(drawn);
    for (int i = HAND_DRAWN; i < static_cast<int>(ENEMY_TYPE_NUMBER); ++i)
    {
        bakeRow(sheet, 1 + i, models::enemy(static_cast<ENEMY_TYPE>(i)), i < static_cast<int>(ENEMY_NORMAL_NUMBER) ? 42.0f : 52.0f);
    }
    for (int i = 0; i < static_cast<int>(PARTNER_SPECIES_COUNT); ++i)
    {
        bakeRow(sheet, 1 + static_cast<int>(ENEMY_TYPE_NUMBER) + i, models::partner(static_cast<PARTNER_SPECIES>(i)), 42.0f);
    }
    bool ok = save(sheet, dir + "/characters.png");

    // 拠点で眠る灯守（15コマ）
    constexpr int NAP = 15;
    SDL_Surface* nap = newSheet(CELL * NAP, CELL);
    for (int i = 0; i < NAP; ++i)
    {
        AnimState a;
        a.time = i * (2.0f * PI_F / 1.6f) / NAP;
        a.sleep = 1.0f;
        stamp(nap, project(poseModel(models::hero(), Vec3(0, 0, 0), 0.35f, a), CELL, 1.9f, 8.0f, 0.40f), CELL, i * CELL, 0);
        for (int z = 0; z < 2; ++z) // 寝息の「z」
        {
            const int x = i * CELL + 45 + z * 7, y = 16 - z * 8 - (i % 5), s = 5 - z;
            if ((i / 4 + z) % 3 == 0) { continue; }
            for (int k = 0; k < s; ++k)
            {
                for (const SDL_Point& p : {SDL_Point{x + k, y}, SDL_Point{x + k, y + s - 1}, SDL_Point{x + s - 1 - k, y + k}})
                {
                    if (p.y >= 0 && p.x < (i + 1) * CELL) { static_cast<Uint32*>(nap->pixels)[p.y * (nap->pitch / 4) + p.x] = 0xFFFFFFFFU; }
                }
            }
        }
    }
    ok = save(nap, dir + "/keeper_sleeping.png") && ok;

    // 灯守の宿の紋と、アイコン
    SDL_Surface* emblem = newSheet(220, 220);
    AnimState still;
    stamp(emblem, project(poseModel(models::emblem(), Vec3(0, 0, 0), 0.0f, still), 220, 5.4f, 28.0f, 0.0f), 220, 0, 0);
    ok = save(emblem, dir + "/keeper_emblem.png") && ok;
    SDL_Surface* icon = newSheet(256, 256);
    stamp(icon, project(poseModel(models::hero(), Vec3(0, 0, 0), 0.45f, still), 256, 8.4f, 20.0f, 0.22f), 256, 0, 0);
    ok = save(icon, dir + "/keeper_icon.png") && ok;
    return ok ? 0 : 1;
}
