#include "Render3D/Stages3D.h"

#include <algorithm>
#include <cmath>

#include <SDL_ttf.h>

#include "Functions/Util.h"
#include "GenerateDungeon/DungeonGenerationStrategy.h"
#include "Meta/MetaSession.h"
#include "Render3D/Creatures.h"
#include "Render3D/DungeonBuilder.h"
#include "Render3D/StageWorlds.h"

namespace
{
float easeOutBack(float _t)
{
    const float u = clamp01(_t) - 1.0f;
    return 1.0f + 2.4f * u * u * u + 1.4f * u * u;
}

float easeInOut(float _t)
{
    const float t = clamp01(_t);
    return t * t * (3.0f - 2.0f * t);
}

Vec3 mix3(const Vec3& _a, const Vec3& _b, float _t)
{
    return _a + (_b - _a) * _t;
}
} // namespace

Stages3D& Stages3D::Instance()
{
    static Stages3D instance;
    return instance;
}

void Stages3D::release()
{
    mTitle.reset(); mHome.reset(); mDepart.reset();
    mLogo.clear();
    mMini[0].reset(); mMini[1].reset();
    mCurrent = nullptr;
}

void Stages3D::enter(SCENE _scene)
{
    mFx.clear();
    mEntered = 0.0f;
    mLeaving = 0.0f;
    if (_scene == DUNGEON_MENU)
    {
        mSelection = 0;
        mSelectBlend = 0.0f;
        buildMiniatures();
    }
}

float Stages3D::groundHeight(float _x, float _z) const
{
    const VoxelGrid& g = mCurrent->grid;
    const int x = std::clamp(static_cast<int>(_x), 0, g.w() - 1), z = std::clamp(static_cast<int>(_z), 0, g.d() - 1);
    for (int y = 64; y > 0; --y)
    {
        if (g.raw(x, y - 1, z) != 0 && g.raw(x, y, z) == 0)
        {
            return static_cast<float>(y);
        }
    }
    return 0.0f;
}

void Stages3D::placeActor(const VoxelModel& _model, const Vec3& _pos, float _yaw, float _seed, float _scale, float _cheer, float _sleep)
{
    AnimState a;
    a.time = mTime + _seed * 3.7f;
    a.seed = _seed;
    a.cheer = _cheer;
    a.sleep = _sleep;
    Renderer3D::Instance().drawModel(poseModel(_model, _pos, _yaw, a, _scale));
}

/// @brief ゲームのドットフォントの1画素を1ボクセルにした立体ロゴ
void Stages3D::buildLogo()
{
    TTF_Font* font = TTF_OpenFont(resource_path("JF-Dot-K14B.ttf").c_str(), 14);
    if (!font)
    {
        return;
    }
    const char* letters[] = {"ヨ", "モ", "シ", "ビ"};
    const Mat face[4] = {modelMat(0xFFF2B0, 0.55f, 0.6f), modelMat(0xFFD452, 0.45f, 0.6f), modelMat(0xF7A22E, 0.40f, 0.6f), modelMat(0xD9641E, 0.35f, 0.6f)};
    const Mat side = modelMat(0x9A3A1C, 0.10f, 0.4f), rim = modelMat(0x1E2148, 0.05f, 0.3f);
    float x = 0.0f;
    for (const char* text : letters)
    {
        SDL_Surface* raw = TTF_RenderUTF8_Solid(font, text, {255, 255, 255, 255});
        if (!raw)
        {
            continue;
        }
        const int w = raw->w, h = raw->h;
        std::vector<uint8_t> bits(static_cast<size_t>(w) * h, 0);
        int left = w, right = -1;
        for (int y = 0; y < h; ++y)
        {
            for (int px = 0; px < w; ++px)
            {
                if (static_cast<const uint8_t*>(raw->pixels)[y * raw->pitch + px] != 0)
                {
                    bits[static_cast<size_t>(y) * w + px] = 1;
                    left = std::min(left, px); right = std::max(right, px);
                }
            }
        }
        SDL_FreeSurface(raw);
        const auto on = [&](int px, int py) { return px >= 0 && py >= 0 && px < w && py < h && bits[static_cast<size_t>(py) * w + px]; };
        const float mid = (left + right + 1) * 0.5f;
        ModelBuilder b(std::string("logo") + text, 1.0f);
        b.part(PartRole::BODY, Vec3(0, 7, 0));
        b.fill(Vec3(-10, -2, -3), Vec3(10, 18, 4), [&](Vec3 p) -> int {
            const int px = static_cast<int>(std::floor(p.x + mid)), py = h - 1 - static_cast<int>(std::floor(p.y));
            if (on(px, py))
            {
                if (p.z < 2.0f) { return p.z < -2.0f ? rim : side; }
                return face[std::clamp(py * 4 / std::max(1, h), 0, 3)];
            }
            if (p.z < -1.0f)
            {
                for (int j = -1; j <= 1; ++j) { for (int i = -1; i <= 1; ++i) { if (on(px + i, py + j)) { return rim; } } }
            }
            return 0;
        });
        const float width = static_cast<float>(right - left + 1);
        mLogo.push_back({b.build(), x + width * 0.5f});
        x += width + 5.0f;
    }
    TTF_CloseFont(font);
    for (Letter& l : mLogo) { l.x -= (x - 5.0f) * 0.5f; }
}

/// @brief 2つの生成方式の実際の結果を、机に載る大きさの立体地図にする
void Stages3D::buildMiniatures()
{
    const auto& offer = MetaSession::Instance().getSelectedOffer();
    const DungeonTheme theme = dungeon3d::themeForRealm(offer.mission.getRealmForFloor(1));
    struct Colors { uint32_t floorA, floorB, wall, top, path; };
    static const Colors table[] = {
        {0x67A045, 0x5A8E3C, 0x7E6A50, 0x4C8436, 0xB4946A}, {0x8A8E9E, 0x787C8C, 0x5C6274, 0x4E6A4E, 0x9CA0AE}, {0x55808A, 0x476E78, 0x2F4852, 0x2F8A74, 0x6A98A2},
        {0x5A5462, 0x4C4854, 0x3A3440, 0x57525E, 0xE0602A}, {0x4E8CC8, 0x427CB6, 0x6C98CC, 0xD4E4F6, 0xAAC6E4}, {0x3A3F86, 0x8488B2, 0x6E729E, 0xD0A048, 0xA2A6CE},
        {0xCBA46C, 0xBC945C, 0xB48850, 0xE2BE84, 0xECCC96}, {0x77596A, 0x674A5C, 0x5C3E54, 0xB04A88, 0xA07E70}, {0x8A6A3E, 0x765A36, 0x5C3C30, 0xC8963E, 0x5E4034}, {0x8088A8, 0x6C7494, 0x1C1C34, 0x34345C, 0x565C80}};
    const Colors& c = table[static_cast<int>(theme)];
    const Mat floorA = modelMat(c.floorA, 0.10f), floorB = modelMat(c.floorB, 0.10f), wall = modelMat(c.wall), top = modelMat(c.top), path = modelMat(c.path, 0.15f);
    const Mat rock = modelMat(0x4A5068), under = modelMat(0x3C4258), glow = modelMat(0x5AF0F0, 2.2f);

    for (int k = 0; k < 2; ++k)
    {
        auto gen = DungeonGenerationStrategyFactory::create(k == 0 ? DUNGEON_AREA_DIVIDE : DUNGEON_RRA);
        gen->generate();
        CELL_TYPE cells[FLOOR_H][FLOOR_W];
        gen->copyTo(cells);
        ModelBuilder b(k == 0 ? "miniArea" : "miniRra", 0.5f);
        b.part(PartRole::BODY, Vec3(0, 0, 0));
        b.fill(Vec3(-40, -12, -40), Vec3(40, 7, 40), [&](Vec3 p) -> int {
            const int vx = static_cast<int>(std::floor(p.x)) + 40, vz = static_cast<int>(std::floor(p.z)) + 40, y = static_cast<int>(std::floor(p.y));
            const int tx = std::clamp(vx / 2, 0, FLOOR_W - 1), tz = std::clamp(vz / 2, 0, FLOOR_H - 1);
            const CELL_TYPE cell = cells[tz][tx];
            const uint32_t h = hash3(vx, 1, vz, 7U + k);
            if (y < 0) // 裏側は削れた岩の塊
            {
                const float r = std::max(std::fabs(p.x), std::fabs(p.z)), limit = 40.0f + y * 3.0f + (valueNoise(p.x * 0.2f, y * 0.3f, p.z * 0.2f, 5) - 0.7f) * 8.0f;
                return r < std::max(limit, y == -1 ? 40.0f : 0.0f) ? (y % 3 == 0 ? under : rock) : 0;
            }
            if (cell >= CELL_TYPE::FLOOR)
            {
                return y > 0 ? 0 : cell == CELL_TYPE::AISLE ? path : (tx + tz) % 2 ? floorA : floorB;
            }
            const int height = 3 + static_cast<int>(valueNoise(vx * 0.15f, 0, vz * 0.15f, 9) * 4.0f);
            if (y > height) { return 0; }
            return y == height ? (h % 23 == 0 ? glow : top) : wall;
        });
        mMini[k] = b.build();
    }
}

void Stages3D::frame(SCENE _scene, float _time, float _dt)
{
    mTime = _time;
    mEntered += _dt;
    switch (_scene)
    {
    case START: title(_dt); break;
    case DUNGEON_MENU: depart(_dt); break;
    default: home(_scene, _dt); break;
    }
    mFx.update(_dt);
    mFx.draw(Renderer3D::Instance());
}

void Stages3D::title(float _dt)
{
    using S = stage3d::TitleStage;
    Renderer3D& r = Renderer3D::Instance();
    if (!mTitle)
    {
        mTitle = stage3d::buildTitle();
        buildLogo();
    }
    mCurrent = mTitle.get();
    r.setWorld(mTitle);

    // ゆっくり漂うカメラ。旅立つときは門の光へ吸い込まれる
    const Vec3 gate(S::GATE_X + 0.5f, S::PORTAL_Y, S::GATE_Z);
    const float intro = 1.0f - easeInOut(mEntered / 2.6f), leave = easeInOut(mLeaving);
    View3D v;
    v.eye = Vec3(166.0f + std::sin(mTime * 0.17f) * 9.0f, 62.0f + std::sin(mTime * 0.23f) * 2.5f + intro * 22.0f, 318.0f + intro * 40.0f);
    v.target = Vec3(160.0f + std::sin(mTime * 0.13f) * 2.0f, 76.0f + intro * 10.0f, 110.0f);
    v.eye = mix3(v.eye, gate + Vec3(0, 0, 22), leave * leave);
    v.target = mix3(v.target, gate, leave);
    v.fovDeg = 36.0f + leave * 18.0f;
    v.focus = length(v.eye - Vec3(160, 60, 150)); v.focusRange = 110.0f; v.maxBlur = 4.0f;
    r.setView(v);

    // 主人公と仲間は門を見上げる小道に立つ
    const float heroX = 158.0f, heroZ = 168.0f;
    placeActor(models::hero(), Vec3(heroX, groundHeight(heroX, heroZ), heroZ), 0.35f, 0.0f, 1.2f);
    r.addLight({Vec3(heroX + 6.0f, S::GROUND + 13.0f, heroZ + 7.0f), Vec3(5.0f, 3.0f, 1.2f), 62.0f, 0.5f});
    std::vector<PARTNER_SPECIES> party;
    for (const RosterMember& m : MetaSession::Instance().getProfile().getActivePartners()) { party.push_back(m.species); }
    for (PARTNER_SPECIES s : {SPECIES_THUNDER_OWL, SPECIES_COTTON_HARE, SPECIES_EMBER_PANDA})
    {
        if (party.size() < 3 && std::find(party.begin(), party.end(), s) == party.end()) { party.push_back(s); }
    }
    const Vec3 spots[3] = {Vec3(180, 0, 178), Vec3(136, 0, 176), Vec3(200, 0, 164)};
    const float yaws[3] = {-0.35f, 0.55f, -0.65f};
    for (size_t i = 0; i < party.size() && i < 3; ++i)
    {
        placeActor(models::partner(party[i]), Vec3(spots[i].x, groundHeight(spots[i].x, spots[i].z), spots[i].z), yaws[i], 1.0f + i, 1.2f);
    }

    // 立体ロゴ: 1文字ずつ落ちてきて弾む
    const Vec3 forward = normalize(v.target - v.eye), right = normalize(cross(forward, Vec3(0, 1, 0))), up = cross(right, forward);
    const Vec3 anchor = v.eye + forward * 118.0f + up * (24.5f + leave * 60.0f);
    const float yaw = std::atan2(-forward.x, -forward.z);
    for (size_t i = 0; i < mLogo.size(); ++i)
    {
        const float t = (mEntered - 0.5f - i * 0.085f) / 0.62f;
        if (t <= 0.0f)
        {
            continue;
        }
        const float drop = (1.0f - easeOutBack(t)) * 46.0f, bob = std::sin(mTime * 1.5f + i * 0.55f) * 0.45f;
        const float scale = 1.32f;
        ModelInstance inst;
        inst.model = mLogo[i].model.get();
        const Vec3 at = anchor + right * (mLogo[i].x * scale) + up * (drop + bob);
        const float swing = std::sin(mTime * 0.8f + i * 0.30f) * 0.035f + (1.0f - clamp01(t)) * 2.4f;
        inst.pose.fill(Mat4::translate(at) * Mat4::rotY(yaw + swing) * Mat4::scale(Vec3(scale, scale, scale)));
        const float sweep = std::fmod(mTime * 0.42f, 2.6f) * 9.0f - 4.0f; // 光沢が横切る
        inst.flash = 0.55f * std::exp(-std::pow((static_cast<float>(i) - sweep) * 0.9f, 2.0f));
        inst.flashColor = Vec3(1.0f, 0.96f, 0.80f);
        inst.castShadow = false;
        r.drawModel(inst);
    }

    mFx.ambient(*mTitle, Vec3(160, 40, 140), 400.0f, _dt);
    mFx.weather(Weather::PETALS, Vec3(150, 34, 130), 95.0f, _dt * 1.1f);
    mFx.weather(Weather::SUNNY, Vec3(160, 32, 150), 80.0f, _dt * 0.6f);
}

void Stages3D::home(SCENE _scene, float _dt)
{
    using S = stage3d::HomeStage;
    Renderer3D& r = Renderer3D::Instance();
    if (!mHome)
    {
        mHome = stage3d::buildHome();
    }
    mCurrent = mHome.get();
    const bool win = _scene == CONGRATULATIONS, lose = _scene == GAME_OVER;
    mHome->atmosphere = win ? stage3d::homeVictory() : lose ? stage3d::homeDefeat() : stage3d::homeDay();
    r.setWorld(mHome);

    const float intro = 1.0f - easeInOut(mEntered / 1.8f), leave = easeInOut(mLeaving);
    View3D v;
    if (_scene == HOME)
    {
        // 依頼ボードのパネルが右側に載るので、基地は左に寄せて見せる
        v.target = Vec3(168.0f, 36.0f, 128.0f);
        v.eye = v.target + Vec3(20.0f + std::sin(mTime * 0.16f) * 7.0f, 96.0f + intro * 26.0f, 226.0f + intro * 30.0f);
        v.fovDeg = 36.0f;
    }
    else
    {
        v.target = Vec3(S::FIRE_X, win ? 48.0f : 36.0f, S::FIRE_Z - 2.0f);
        const float a = std::sin(mTime * 0.12f) * 0.22f;
        v.eye = v.target + Vec3(std::sin(a) * 150.0f, win ? 56.0f : 72.0f, std::cos(a) * 156.0f + intro * 40.0f);
        v.fovDeg = 34.0f;
    }
    v.eye = mix3(v.eye, v.target, leave * 0.35f);
    v.focus = length(v.eye - Vec3(S::FIRE_X, S::GROUND, S::FIRE_Z)); v.focusRange = 90.0f; v.maxBlur = 4.0f;
    r.setView(v);

    std::vector<PARTNER_SPECIES> party;
    for (const RosterMember& m : MetaSession::Instance().getProfile().getActivePartners()) { party.push_back(m.species); }
    const float y = groundHeight(S::FIRE_X - 14.0f, S::FIRE_Z);
    if (win)
    {
        const float hop = 1.0f;
        placeActor(models::hero(), Vec3(S::FIRE_X, y, S::FIRE_Z + 24.0f), 0.0f, 0.0f, 1.35f, hop);
        placeActor(models::rescueTarget(), Vec3(S::FIRE_X - 22.0f, y, S::FIRE_Z + 20.0f), 0.3f, 4.0f, 1.25f, hop);
        placeActor(models::rescueTarget(), Vec3(S::FIRE_X + 38.0f, y, S::FIRE_Z + 10.0f), -0.5f, 6.0f, 1.25f, hop);
        for (size_t i = 0; i < party.size(); ++i) { placeActor(models::partner(party[i]), Vec3(S::FIRE_X + (i % 2 ? -42.0f : 21.0f), y, S::FIRE_Z + 21.0f - i * 5.0f), i % 2 ? 0.5f : -0.3f, 2.0f + i, 1.3f, hop); }
        placeActor(models::emblem(), Vec3(S::FIRE_X, y + 33.0f + std::sin(mTime * 1.4f) * 1.5f, S::FIRE_Z + 6.0f), std::sin(mTime * 0.7f) * 0.6f, 0.0f, 1.0f);
        r.addLight({Vec3(S::FIRE_X, y + 44.0f, S::FIRE_Z + 14.0f), Vec3(2.6f, 2.0f, 0.9f), 90.0f, 0.1f});
        Effects3D::beam(r, Vec3(S::FIRE_X, y, S::FIRE_Z), Vec3(1.0f, 0.80f, 0.35f), 110.0f, 12.0f, mTime);
        if (std::fmod(mTime, 0.12f) < _dt) { mFx.confetti(Vec3(S::FIRE_X, y + 78.0f, S::FIRE_Z + 20.0f), 70.0f); }
    }
    else if (lose)
    {
        placeActor(models::hero(), Vec3(S::FIRE_X - 28.0f, y + 1.0f, S::FIRE_Z + 5.0f), 0.5f, 0.0f, 1.3f, 0.0f, 1.0f);
        for (size_t i = 0; i < party.size(); ++i) { placeActor(models::partner(party[i]), Vec3(S::FIRE_X + (i % 2 ? -6.0f : 21.0f) + i * 3.0f, y, S::FIRE_Z + (i % 2 ? 24.0f : 14.0f)), i % 2 ? -1.0f : -0.9f, 2.0f + i, 1.25f); }
        mFx.weather(Weather::RAIN, Vec3(S::FIRE_X, y, S::FIRE_Z + 30.0f), 130.0f, _dt);
    }
    else
    {
        placeActor(models::hero(), Vec3(S::FIRE_X - 28.0f, y + 1.0f, S::FIRE_Z + 5.0f), 0.6f, 0.0f, 1.25f, 0.0f, 1.0f); // 焚き火のそばで休む主人公
        const Vec3 seats[4] = {Vec3(19, 0, 13), Vec3(-7, 0, 23), Vec3(17, 0, -13), Vec3(-9, 0, -14)};
        for (size_t i = 0; i < party.size() && i < 4; ++i)
        {
            const Vec3 at = Vec3(S::FIRE_X, y, S::FIRE_Z) + seats[i];
            placeActor(models::partner(party[i]), at, std::atan2(-seats[i].x * 0.9f, 18.0f), 2.0f + i, 1.25f);
        }
        // 助けた仲間たちが基地で暮らしている（控えの仲間も歩き回る）
        const auto& roster = MetaSession::Instance().getProfile().getRoster();
        for (size_t i = 0; i < roster.size() && i < 5; ++i)
        {
            if (std::find(party.begin(), party.end(), roster[i].species) != party.end()) { continue; }
            const float phase = mTime * 0.22f + i * 2.1f, x = 96.0f + std::sin(phase) * 26.0f, z = 134.0f + i * 7.0f;
            AnimState a;
            a.time = mTime + i; a.seed = static_cast<float>(i); a.walk = std::fabs(std::cos(phase)); a.walkPhase = mTime * 7.0f;
            r.drawModel(poseModel(models::partner(roster[i].species), Vec3(x, groundHeight(x, z), z), std::cos(phase) > 0.0f ? PI_F * 0.5f : -PI_F * 0.5f, a, 1.2f));
        }
        const float vx = 143.0f;
        placeActor(models::rescueTarget(), Vec3(vx, groundHeight(vx, 156.0f), 156.0f), 2.6f, 5.0f, 1.2f); // 掲示板を見る住人
        mFx.weather(Weather::SUNNY, Vec3(140, 26, 150), 110.0f, _dt);
    }
    mFx.ambient(*mHome, Vec3(140, 30, 140), 400.0f, _dt);
}

void Stages3D::depart(float _dt)
{
    using S = stage3d::DepartStage;
    Renderer3D& r = Renderer3D::Instance();
    if (!mDepart)
    {
        mDepart = stage3d::buildDepart();
    }
    if (!mMini[0])
    {
        buildMiniatures();
    }
    mCurrent = mDepart.get();
    r.setWorld(mDepart);

    const float target = mSelection == 0 ? -1.0f : 1.0f;
    mSelectBlend += (target - mSelectBlend) * (1.0f - std::exp(-6.0f * _dt));
    const float intro = 1.0f - easeInOut(mEntered / 1.8f), leave = easeInOut(mLeaving);
    View3D v;
    v.eye = Vec3(128.0f + mSelectBlend * 10.0f + std::sin(mTime * 0.2f) * 3.0f, 142.0f + intro * 18.0f, 286.0f + intro * 24.0f);
    v.target = Vec3(128.0f + mSelectBlend * 6.0f, 46.0f, 126.0f);
    // 突入: 階段を駆け下りて光の門へ
    v.eye = mix3(v.eye, Vec3(128, 30, 100), leave * leave);
    v.target = mix3(v.target, Vec3(128, 18, 60), leave);
    v.fovDeg = 38.0f + leave * 16.0f;
    v.focus = length(v.eye - Vec3(128, 48, 140)); v.focusRange = 90.0f; v.maxBlur = 4.0f;
    r.setView(v);

    for (int k = 0; k < 2; ++k)
    {
        const float chosen = clamp01(0.5f + (k == 0 ? -0.5f : 0.5f) * mSelectBlend);
        const Vec3 at(k == 0 ? S::PEDESTAL_LX : S::PEDESTAL_RX, S::PEDESTAL_TOP + 9.0f + chosen * 4.0f + std::sin(mTime * 1.1f + k * 2.0f) * 1.1f, S::PEDESTAL_Z);
        ModelInstance inst;
        inst.model = mMini[k].get();
        inst.pose.fill(Mat4::translate(at) * Mat4::rotY(mTime * 0.28f + k * 0.8f) * Mat4::scale(Vec3(1.0f, 1.0f, 1.0f) * (0.60f + chosen * 0.18f)));
        inst.glow = 0.25f * chosen;
        const float shade = 0.55f + chosen * 0.45f;
        inst.tint = Vec3(shade, shade, shade);
        r.drawModel(inst);
        if (chosen > 0.05f)
        {
            r.addLight({at + Vec3(0, 22, 18), Vec3(3.6f, 3.1f, 2.0f) * chosen, 70.0f, 0.0f});
            Effects3D::beam(r, Vec3(at.x, S::PEDESTAL_TOP, at.z), Vec3(0.30f, 0.95f, 1.0f) * chosen, 46.0f, 17.0f, mTime);
        }
    }

    // 階段の前に並ぶ灯守隊
    const float run = leave * 34.0f;
    std::vector<PARTNER_SPECIES> party;
    for (const RosterMember& m : MetaSession::Instance().getProfile().getActivePartners()) { party.push_back(m.species); }
    const auto stand = [&](const VoxelModel& _model, float _x, float _z, float _seed) {
        AnimState a;
        a.time = mTime + _seed; a.seed = _seed; a.walk = mLeaving > 0.0f ? 1.0f : 0.0f; a.walkPhase = mTime * 14.0f;
        r.drawModel(poseModel(_model, Vec3(_x, S::GROUND, _z - run), mLeaving > 0.0f ? PI_F : PI_F - 0.35f * mSelectBlend, a, 1.15f));
    };
    stand(models::hero(), 121.0f, 170.0f, 0.0f);
    for (size_t i = 0; i < party.size(); ++i) { stand(models::partner(party[i]), 121.0f + (i % 2 ? -17.0f : 17.0f), 178.0f + (i / 2) * 14.0f, 1.0f + i); }
    r.addLight({Vec3(134, S::GROUND + 12.0f, 160 - run), Vec3(4.6f, 2.8f, 1.1f), 58.0f, 0.5f});

    mFx.ambient(*mDepart, Vec3(128, 40, 120), 400.0f, _dt);
    mFx.weather(Weather::DUST, Vec3(136, 44, 110), 70.0f, _dt * 1.4f);
}
