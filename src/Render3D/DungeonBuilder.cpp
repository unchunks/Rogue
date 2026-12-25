#include "Render3D/DungeonBuilder.h"

#include "GenerateDungeon/Enum.h"
#include "Render3D/WorldMesher.h"
#include "Render3D/WorldProps.h"

namespace
{
constexpr int T = dungeon3d::TILE;
constexpr int N = DungeonPlan::TILES;
constexpr int SIZE = T * N;
constexpr int HEIGHT = 64;
constexpr int FLOOR = 14;
constexpr int LIQUID = 8;       // 水・溶岩の高さ
constexpr int FAR_AWAY = 250;

enum class Liquid { WATER, LAVA, MIRROR };

/// @brief テーマごとの素材と形の設定
struct Look
{
    Mat rock[3];
    Mat brick[3];
    Mat cap[3];
    Mat tile[3];
    Mat groove;
    Mat path[3];
    Mat trim;
    Mat inlay;
    Mat bed;
    Mat deck[2];
    Mat rail;
    Mat puddle = 0;             // 濡れた床の鏡面
    Mat rug[2] = {0, 0};
    Mat liquid = 0;
    Mat speck = 0;
    bool bricks = false;
    Liquid fluid = Liquid::WATER;
    float wallHeight = 24.0f;
    float wallRough = 10.0f;
    float basin = 0.52f;        // 低いほど水辺が増える
    Vec3 torch{8.5f, 4.4f, 1.6f};
    uint32_t flame = 0xFFB040;
    uint32_t glass = 0xFFC860;
    Vec3 lamp{4.6f, 2.8f, 1.2f};
    Vec3 stairs{2.4f, 5.0f, 7.5f};
};

VoxelMaterial mat(uint32_t _rgb, float _emissive = 0.0f, float _gloss = 0.05f, float _reflect = 0.0f, float _grain = 0.10f, int _kind = MAT_PLAIN)
{
    VoxelMaterial m;
    m.rgb = _rgb; m.emissive = _emissive; m.gloss = _gloss; m.reflect = _reflect; m.grain = _grain; m.kind = _kind;
    return m;
}

Look makeLook(DungeonTheme _theme, Palette& _p)
{
    Look l;
    const auto three = [&](Mat (&_out)[3], uint32_t a, uint32_t b, uint32_t c, float gloss = 0.05f, float reflect = 0.0f) {
        _out[0] = _p.add(mat(a, 0, gloss, reflect)); _out[1] = _p.add(mat(b, 0, gloss, reflect)); _out[2] = _p.add(mat(c, 0, gloss, reflect));
    };
    const auto deck = [&](uint32_t a, uint32_t b, uint32_t r) {
        l.deck[0] = _p.add(mat(a, 0, 0.1f)); l.deck[1] = _p.add(mat(b, 0, 0.1f)); l.rail = _p.add(mat(r, 0, 0.1f));
    };
    switch (_theme)
    {
    case DungeonTheme::FOREST:
        three(l.rock, 0x7E6A50, 0x6C5A46, 0x8E7A5C);
        three(l.brick, 0x8A8878, 0x767666, 0x9A9884);
        three(l.cap, 0x4F7F38, 0x618F42, 0x3F6C30);
        three(l.tile, 0x55833C, 0x487434, 0x678F46);
        three(l.path, 0x9C8260, 0x8C7354, 0xAC926E);
        l.groove = _p.add(mat(0x3E6230)); l.trim = _p.add(mat(0x848A7A)); l.inlay = _p.add(mat(0xB0B49C));
        l.bed = _p.add(mat(0x9C8A5E));
        deck(0x9A6C40, 0x845A34, 0x6A462A);
        l.wallHeight = 19.0f; l.wallRough = 11.0f; l.basin = 0.54f;
        l.torch = Vec3(5.2f, 3.0f, 1.2f); l.lamp = Vec3(4.4f, 2.9f, 1.2f);
        break;
    case DungeonTheme::RUINS:
        three(l.rock, 0x5C6274, 0x4E5466, 0x6A7084);
        three(l.brick, 0x7A8094, 0x686E84, 0x8A90A2);
        three(l.cap, 0x5E7A46, 0x6A7084, 0x4E6A3E);
        three(l.tile, 0x868A98, 0x747888, 0x969AA6, 0.25f);
        three(l.path, 0x7E8292, 0x6C7082, 0x8C90A0, 0.25f);
        l.groove = _p.add(mat(0x3A3E4C)); l.trim = _p.add(mat(0xB4AE98, 0, 0.3f)); l.inlay = _p.add(mat(0xC89A4C, 0, 0.7f, 0.12f));
        l.bed = _p.add(mat(0x4A5464));
        deck(0x8A8E9C, 0x767A8A, 0x9A9EAC);
        l.bricks = true; l.wallHeight = 26.0f; l.wallRough = 4.0f; l.basin = 0.57f;
        break;
    case DungeonTheme::MIST:
        three(l.rock, 0x37505A, 0x2C424C, 0x446270);
        three(l.brick, 0x4A6470, 0x3C545E, 0x587682);
        three(l.cap, 0x2F7A68, 0x3C9078, 0x276656);
        three(l.tile, 0x55707A, 0x475F6A, 0x64828C, 0.35f, 0.05f);
        three(l.path, 0x4C6670, 0x405862, 0x5A7680, 0.35f);
        l.groove = _p.add(mat(0x1E4A46)); l.trim = _p.add(mat(0x7A98A0, 0, 0.3f)); l.inlay = _p.add(mat(0x4AF0D8, 1.5f, 0.6f, 0, 0.05f, MAT_RUNE));
        l.bed = _p.add(mat(0x24505A));
        deck(0x5A6A5E, 0x4A584E, 0x3C4840);
        l.wallHeight = 23.0f; l.wallRough = 13.0f; l.basin = 0.50f;
        l.torch = Vec3(1.2f, 5.4f, 5.6f); l.flame = 0x5AF0E0; l.glass = 0x7AF4E0; l.lamp = Vec3(0.9f, 3.6f, 3.5f); l.stairs = Vec3(5.8f, 3.2f, 7.8f);
        break;
    case DungeonTheme::VOLCANO:
        three(l.rock, 0x3E3A48, 0x312E3A, 0x4C4756);
        three(l.brick, 0x524C5A, 0x443E4C, 0x625A68);
        three(l.cap, 0x57525E, 0x46424E, 0x68606C);
        three(l.tile, 0x4C4854, 0x403C48, 0x5A5462, 0.45f, 0.04f);
        three(l.path, 0x565060, 0x484452, 0x665E6C, 0.45f, 0.04f);
        l.groove = _p.add(mat(0xFF5A18, 1.9f, 0.1f, 0, 0.3f)); l.trim = _p.add(mat(0x7C7480, 0, 0.4f)); l.inlay = _p.add(mat(0xFF7A2A, 1.8f, 0.3f, 0, 0.05f, MAT_RUNE));
        l.bed = _p.add(mat(0x2A2022));
        l.liquid = _p.add(mat(0xFF6A10, 2.1f, 0.1f, 0, 0, MAT_LAVA));
        deck(0x6A5450, 0x584644, 0x80645A);
        l.fluid = Liquid::LAVA; l.wallHeight = 24.0f; l.wallRough = 14.0f; l.basin = 0.53f;
        l.torch = Vec3(9.0f, 3.6f, 1.0f); l.flame = 0xFF8A2A; l.lamp = Vec3(5.0f, 2.0f, 0.7f); l.stairs = Vec3(3.0f, 5.2f, 7.8f);
        break;
    case DungeonTheme::ICE:
        three(l.rock, 0x5480B4, 0x446EA2, 0x6894C6, 0.6f, 0.05f);
        three(l.brick, 0x6690C2, 0x5680B2, 0x7AA2D0, 0.6f, 0.05f);
        three(l.cap, 0xC4D8EE, 0xB2C8E2, 0xD4E4F6, 0.3f);
        three(l.tile, 0x35689E, 0x2C5A8E, 0x4078B0, 0.94f, 0.62f);
        three(l.path, 0xAAC2DE, 0x98B2D2, 0xBCD0E8, 0.35f, 0.05f);
        l.groove = _p.add(mat(0x9CC8EE, 0.08f)); l.trim = _p.add(mat(0x9CBCDE, 0, 0.7f, 0.2f)); l.inlay = _p.add(mat(0x5AC4FF, 1.6f, 0.8f, 0.2f, 0.05f, MAT_RUNE));
        l.bed = _p.add(mat(0x3A78B0));
        deck(0x8CB0D8, 0x7AA0CC, 0xB4D0EC);
        l.wallHeight = 23.0f; l.wallRough = 14.0f; l.basin = 0.53f;
        l.torch = Vec3(1.2f, 3.2f, 6.6f); l.flame = 0x7AC8FF; l.glass = 0xA0E0FF; l.lamp = Vec3(1.4f, 2.8f, 4.8f); l.stairs = Vec3(7.0f, 4.6f, 2.2f);
        break;
    case DungeonTheme::DESERT:
        three(l.rock, 0xB48A58, 0x9E764A, 0xC89E68);
        three(l.brick, 0xB8926A, 0xA47E5A, 0xCAA680);
        three(l.cap, 0xE2BE84, 0xD4AE72, 0xEECE98);
        three(l.tile, 0xB89A78, 0xA68A6C, 0xC8AC8A, 0.15f);
        three(l.path, 0xDCC096, 0xCCAE82, 0xE8D0AA);
        l.groove = _p.add(mat(0x8C6A40)); l.trim = _p.add(mat(0x3E8E94, 0, 0.6f, 0.05f)); l.inlay = _p.add(mat(0xE8B048, 0.12f, 0.9f, 0.15f));
        l.bed = _p.add(mat(0xC8AA70));
        deck(0xC09A64, 0xAC8652, 0xD8B47C);
        l.bricks = true; l.wallHeight = 22.0f; l.wallRough = 6.0f; l.basin = 0.60f;
        l.torch = Vec3(4.4f, 2.4f, 1.0f); l.flame = 0xFFA83A; l.lamp = Vec3(2.8f, 1.9f, 0.9f); l.stairs = Vec3(2.0f, 5.6f, 7.0f);
        break;
    case DungeonTheme::FUNGAL:
        three(l.rock, 0x5C3E54, 0x4A3046, 0x704C64);
        three(l.brick, 0x7A5468, 0x68465A, 0x8E6478);
        three(l.cap, 0x8A4A78, 0x9E5C6A, 0x743C6C);
        three(l.tile, 0x77596A, 0x674A5C, 0x886A78, 0.2f);
        three(l.path, 0x8E6E62, 0x7C5E54, 0xA07E70);
        l.groove = _p.add(mat(0xA8D86A, 0.55f, 0.2f, 0, 0.3f)); l.trim = _p.add(mat(0xD8B49C, 0, 0.3f)); l.inlay = _p.add(mat(0xD8FF7A, 1.5f, 0.5f, 0, 0.05f, MAT_RUNE));
        l.bed = _p.add(mat(0x5A4A30));
        deck(0xB08868, 0x9A7456, 0xD0A884);
        l.wallHeight = 21.0f; l.wallRough = 15.0f; l.basin = 0.53f;
        l.torch = Vec3(6.2f, 2.2f, 3.2f); l.flame = 0xFF8AC0; l.glass = 0xFFB46A; l.lamp = Vec3(4.4f, 2.0f, 2.0f); l.stairs = Vec3(2.8f, 5.8f, 4.0f);
        break;
    case DungeonTheme::CLOCKWORK:
        three(l.rock, 0x4A3430, 0x3C2A28, 0x5A403A, 0.2f);
        three(l.brick, 0x6E4A38, 0x5C3C30, 0x805844, 0.4f);
        three(l.cap, 0x54443E, 0x463834, 0x64524A, 0.3f);
        three(l.tile, 0x8A6A3E, 0x765A36, 0x9E7C4A, 0.88f, 0.16f);
        three(l.path, 0x5E4034, 0x4E342C, 0x6E4C3E, 0.6f, 0.06f);
        l.groove = _p.add(mat(0x2E2220, 0, 0.3f)); l.trim = _p.add(mat(0xC8963E, 0.03f, 0.95f, 0.25f)); l.inlay = _p.add(mat(0xFFD88A, 0.9f, 0.8f, 0.1f, 0.05f));
        l.bed = _p.add(mat(0x3A2818));
        deck(0x9A7440, 0x826034, 0xD0A04C);
        l.bricks = true; l.wallHeight = 27.0f; l.wallRough = 5.0f; l.basin = 0.56f;
        l.torch = Vec3(6.6f, 4.0f, 1.5f); l.flame = 0xFFC860; l.glass = 0xFFE0A0; l.lamp = Vec3(4.6f, 3.0f, 1.4f); l.stairs = Vec3(1.8f, 5.4f, 6.4f);
        break;
    case DungeonTheme::ABYSS:
        three(l.rock, 0x1C1C34, 0x14142A, 0x282846, 0.5f, 0.05f);
        three(l.brick, 0x2A2A4C, 0x222240, 0x36365A, 0.5f, 0.05f);
        three(l.cap, 0x34345C, 0x2A2A50, 0x44446E, 0.4f);
        three(l.tile, 0x4E5478, 0x424868, 0x5C6288, 0.65f, 0.14f);
        three(l.path, 0x6A7296, 0x5A6284, 0x7A82A6, 0.6f, 0.10f);
        l.groove = _p.add(mat(0x15152C, 0, 0.8f, 0.2f)); l.trim = _p.add(mat(0xB8C0DC, 0.04f, 0.8f, 0.2f)); l.inlay = _p.add(mat(0xFFF0C0, 1.7f, 0.6f, 0, 0.05f, MAT_RUNE));
        l.bed = _p.add(mat(0x06060F, 0, 0.8f)); l.speck = _p.add(mat(0xFFF6DC, 4.4f, 0, 0, 0.3f, MAT_CRYSTAL));
        deck(0x747CA0, 0x626A8E, 0xB8C0DC);
        l.fluid = Liquid::MIRROR; l.wallHeight = 20.0f; l.wallRough = 15.0f; l.basin = 0.45f;
        l.torch = Vec3(6.0f, 4.6f, 2.4f); l.flame = 0xFFE0A0; l.glass = 0xFFE8B8; l.lamp = Vec3(4.0f, 3.2f, 1.9f); l.stairs = Vec3(8.4f, 5.4f, 2.0f);
        break;
    default:
        three(l.rock, 0x3C4070, 0x32365F, 0x484C80, 0.4f);
        three(l.brick, 0x7E82AE, 0x6E729E, 0x9094BE, 0.5f, 0.05f);
        three(l.cap, 0x9094BE, 0x7E82AE, 0xA2A6CE, 0.5f);
        three(l.tile, 0x2A2E62, 0x7C80AA, 0x22264F, 0.94f, 0.50f);
        three(l.path, 0x7478A4, 0x666A96, 0x8488B2, 0.85f, 0.30f);
        l.groove = _p.add(mat(0xC8963C, 0.25f, 0.9f)); l.trim = _p.add(mat(0xD0A048, 0.08f, 0.95f, 0.3f)); l.inlay = _p.add(mat(0xFFCE6A, 1.5f, 0.8f, 0, 0.05f, MAT_RUNE));
        l.bed = _p.add(mat(0x10122E, 0, 0.6f)); l.speck = _p.add(mat(0xD8E4FF, 3.6f, 0, 0, 0.3f, MAT_CRYSTAL));
        deck(0x8E92BC, 0x7A7EAA, 0xD0A048);
        l.bricks = true; l.fluid = Liquid::MIRROR; l.wallHeight = 28.0f; l.wallRough = 3.0f; l.basin = 0.48f;
        l.torch = Vec3(4.6f, 3.4f, 5.4f); l.flame = 0xE8C8FF; l.glass = 0xF0D8FF; l.lamp = Vec3(3.4f, 2.9f, 4.2f); l.stairs = Vec3(8.0f, 6.2f, 2.6f);
        break;
    }
    if (_theme == DungeonTheme::RUINS || _theme == DungeonTheme::MIST)
    {
        l.puddle = _p.add(mat(_theme == DungeonTheme::RUINS ? 0x2E3546 : 0x1C3A42, 0, 0.97f, 0.85f, 0.03f));
    }
    if (_theme == DungeonTheme::RUINS || _theme == DungeonTheme::SANCTUM)
    {
        l.rug[0] = _p.add(mat(_theme == DungeonTheme::RUINS ? 0x8A2630 : 0x4A2E7E, 0, 0.03f, 0, 0.16f));
        l.rug[1] = _p.add(mat(0xC8963C, 0.05f, 0.5f));
    }
    return l;
}

struct CellPattern
{
    uint32_t id;
    float edge; // 境界までの近さ（0に近いほど目地）
};

/// @brief 不揃いな石畳（ボロノイ）
CellPattern cobble(float _x, float _z, float _size, uint32_t _seed)
{
    const float px = _x / _size, pz = _z / _size;
    const int ix = static_cast<int>(std::floor(px)), iz = static_cast<int>(std::floor(pz));
    float d1 = 9.0f, d2 = 9.0f;
    uint32_t id = 0;
    for (int j = -1; j <= 1; ++j)
    {
        for (int i = -1; i <= 1; ++i)
        {
            const uint32_t h = hash3(ix + i, 0, iz + j, _seed);
            const float cx = ix + i + 0.5f + (static_cast<float>(h & 255) / 255.0f - 0.5f) * 0.75f;
            const float cz = iz + j + 0.5f + (static_cast<float>((h >> 8) & 255) / 255.0f - 0.5f) * 0.75f;
            const float d = std::sqrt((px - cx) * (px - cx) + (pz - cz) * (pz - cz));
            if (d < d1)
            {
                d2 = d1; d1 = d; id = h;
            }
            else if (d < d2)
            {
                d2 = d;
            }
        }
    }
    return {id >> 16, (d2 - d1) * _size};
}

/// @brief 木などを使い回すための型
struct Stamp
{
    struct Voxel { int16_t x, y, z; Mat m; };
    std::vector<Voxel> voxels;
    int height = 0;
};

class Builder
{
public:
    explicit Builder(const DungeonPlan& _plan)
        : mPlan(_plan), mWorld(std::make_shared<VoxelWorld>()), mLook(makeLook(_plan.theme, mWorld->palette)), mSeed(_plan.seed)
    {
        mWorld->grid = VoxelGrid(SIZE, HEIGHT, SIZE);
        mWorld->atmosphere = dungeon3d::themeAtmosphere(_plan.theme);
    }

    std::shared_ptr<VoxelWorld> run()
    {
        analyze();
        fillTerrain();
        makeStairs();
        decorateFacades();
        decorateShores();
        decorateTops();
        mWorld->touch();
        return mWorld;
    }

private:
    const DungeonPlan& mPlan;
    std::shared_ptr<VoxelWorld> mWorld;
    Look mLook;
    uint32_t mSeed;

    std::vector<uint8_t> mWalk;     // 歩けるマスの列か
    std::vector<uint8_t> mBasin;    // 水辺・溶岩・奈落の列か
    std::vector<uint8_t> mNorth;    // 北へ進んで床に着くまでの距離（手前側の壁の高さ制限に使う）
    std::vector<uint8_t> mDist;     // 最も近い床までの距離
    std::vector<uint8_t> mTop;      // 地形の高さ
    std::vector<uint8_t> mBase;     // 飾りを付ける前の高さ
    std::array<std::array<int8_t, N>, N> mBridge{}; // 0:なし 1:東西の橋 2:南北の橋
    std::array<std::array<int8_t, N>, N> mRoom{};

    static size_t col(int _x, int _z) { return static_cast<size_t>(_z) * SIZE + _x; }
    int cellAt(int _tx, int _tz) const { return _tx < 0 || _tz < 0 || _tx >= N || _tz >= N ? 0 : mPlan.cell[_tz][_tx]; }
    bool walkTile(int _tx, int _tz) const { return cellAt(_tx, _tz) >= CELL_TYPE::FLOOR; }
    bool is(DungeonTheme _t) const { return mPlan.theme == _t; }
    VoxelGrid& grid() { return mWorld->grid; }
    float limitAt(int _x, int _z) const { return FLOOR + 5.0f + 1.3f * mNorth[col(_x, _z)]; }

    void analyze()
    {
        mWalk.assign(static_cast<size_t>(SIZE) * SIZE, 0);
        mBasin = mWalk; mNorth = mWalk; mDist = mWalk; mTop = mWalk; mBase = mWalk;
        for (auto& row : mRoom) { row.fill(-1); }
        for (size_t i = 0; i < mPlan.rooms.size(); ++i)
        {
            const auto& r = mPlan.rooms[i];
            for (int z = r.y; z < r.y + r.h; ++z)
            {
                for (int x = r.x; x < r.x + r.w; ++x)
                {
                    if (x >= 0 && z >= 0 && x < N && z < N)
                    {
                        mRoom[z][x] = static_cast<int8_t>(i);
                    }
                }
            }
        }
        const float bs = 1.0f / 86.0f;
        parallelFor(SIZE, [&](int z) {
            for (int x = 0; x < SIZE; ++x)
            {
                const bool walk = walkTile(x / T, z / T);
                mWalk[col(x, z)] = walk;
                if (!walk)
                {
                    const float warp = valueNoise(x * 0.11f, 2.0f, z * 0.11f, mSeed + 3) * 9.0f;
                    const float n = valueNoise((x + warp) * bs, 0.0f, (z + warp) * bs, mSeed) * 0.72f + valueNoise(x * bs * 2.4f, 5.0f, z * bs * 2.4f, mSeed + 1) * 0.28f;
                    mBasin[col(x, z)] = n > mLook.basin && x > 5 && z > 5 && x < SIZE - 6 && z < SIZE - 6;
                }
            }
        });

        // 北向きの距離と、床までの距離（チェビシェフとマンハッタンの中間の簡易距離変換）
        std::vector<int> dist(static_cast<size_t>(SIZE) * SIZE, 3000);
        for (int z = 0; z < SIZE; ++z)
        {
            for (int x = 0; x < SIZE; ++x)
            {
                const size_t c = col(x, z);
                mNorth[c] = mWalk[c] ? 0 : (z == 0 ? FAR_AWAY : static_cast<uint8_t>(std::min(FAR_AWAY, mNorth[col(x, z - 1)] + 1)));
                int d = mWalk[c] ? 0 : dist[c];
                if (x > 0) d = std::min(d, dist[c - 1] + 5);
                if (z > 0) d = std::min(d, dist[c - SIZE] + 5);
                if (x > 0 && z > 0) d = std::min(d, dist[c - SIZE - 1] + 7);
                if (x < SIZE - 1 && z > 0) d = std::min(d, dist[c - SIZE + 1] + 7);
                dist[c] = d;
            }
        }
        for (int z = SIZE - 1; z >= 0; --z)
        {
            for (int x = SIZE - 1; x >= 0; --x)
            {
                const size_t c = col(x, z);
                int d = dist[c];
                if (x < SIZE - 1) d = std::min(d, dist[c + 1] + 5);
                if (z < SIZE - 1) d = std::min(d, dist[c + SIZE] + 5);
                if (x < SIZE - 1 && z < SIZE - 1) d = std::min(d, dist[c + SIZE + 1] + 7);
                if (x > 0 && z < SIZE - 1) d = std::min(d, dist[c + SIZE - 1] + 7);
                dist[c] = d;
                mDist[c] = static_cast<uint8_t>(std::min(FAR_AWAY, (d + 4) / 5));
            }
        }

        // 両側が水辺の通路は橋にする
        const auto wet = [&](int tx, int tz) {
            if (tx < 0 || tz < 0 || tx >= N || tz >= N || walkTile(tx, tz))
            {
                return false;
            }
            return mBasin[col(tx * T + 8, tz * T + 8)] + mBasin[col(tx * T + 3, tz * T + 3)] + mBasin[col(tx * T + 12, tz * T + 12)] >= 2;
        };
        for (int z = 0; z < N; ++z)
        {
            for (int x = 0; x < N; ++x)
            {
                mBridge[z][x] = 0;
                if (cellAt(x, z) == AISLE)
                {
                    if (wet(x, z - 1) && wet(x, z + 1)) mBridge[z][x] = 1;
                    else if (wet(x - 1, z) && wet(x + 1, z)) mBridge[z][x] = 2;
                }
            }
        }
        if (mLook.fluid != Liquid::LAVA)
        {
            mWorld->water.assign(static_cast<size_t>(SIZE) * SIZE, 0);
            mWorld->waterLevel = LIQUID + 0.6f;
        }
    }

    // ---- 床 ----
    struct FloorPick { Mat m; bool groove; };

    FloorPick floorAt(int _x, int _z) const
    {
        const Look& l = mLook;
        const int tx = _x / T, tz = _z / T;
        const bool aisle = cellAt(tx, tz) == AISLE;
        const float patch = fbm2(_x * 0.045f, _z * 0.045f, mSeed + 11);
        const uint32_t speck = hash3(_x, 1, _z, mSeed);

        // 部屋の中央の飾り石
        const int room = mRoom[tz][tx];
        if (room >= 0 && !aisle)
        {
            const auto& r = mPlan.rooms[room];
            const int side = std::min(r.w, r.h);
            if (side >= 4)
            {
                const float dx = _x + 0.5f - (r.x + r.w * 0.5f) * T, dz = _z + 0.5f - (r.y + r.h * 0.5f) * T;
                const float R = std::min(side * T * 0.30f, 40.0f), d = std::sqrt(dx * dx + dz * dz);
                if (d < R + 1.5f)
                {
                    const float a = std::atan2(dx, dz);
                    const int points = 5 + static_cast<int>(hash3(room, 3, 0, mSeed) % 4);
                    const float seg = std::fabs(std::remainder(a, 2.0f * PI_F / points)) / (PI_F / points);
                    const float star = lerp(R * 0.86f, R * 0.36f, seg);
                    if (std::fabs(d - R) < 1.6f) return {l.trim, false};
                    if (is(DungeonTheme::CLOCKWORK)) return {clockFloor(dx, dz, d, R, room), false};
                    if (is(DungeonTheme::ABYSS)) // 欠けた月
                    {
                        const bool moon = d < R * 0.80f && std::sqrt((dx - R * 0.32f) * (dx - R * 0.32f) + (dz + R * 0.12f) * (dz + R * 0.12f)) > R * 0.66f;
                        return {moon ? l.trim : std::fabs(d - R * 0.88f) < 0.8f || speck % 97 == 0 ? l.inlay : l.groove, false};
                    }
                    if (std::fabs(d - R * 0.90f) < 0.9f || std::fabs(d - star) < 1.1f || std::fabs(d - R * 0.22f) < 0.9f) return {l.inlay, false};
                    if (d < R * 0.22f) return {l.trim, false};
                    const bool in = d < star;
                    return {is(DungeonTheme::FOREST) ? (in ? l.trim : l.brick[speck % 3]) : in ? l.path[2] : l.path[1], false};
                }
            }
        }

        // 壁際の縁取りと、大きな部屋の中央を通る敷物
        if (!aisle && (l.rug[0] != 0 || is(DungeonTheme::ICE)))
        {
            const int lx = _x % T, lz = _z % T;
            int edge = 99;
            if (!walkTile(tx - 1, tz)) edge = std::min(edge, lx);
            if (!walkTile(tx + 1, tz)) edge = std::min(edge, T - 1 - lx);
            if (!walkTile(tx, tz - 1)) edge = std::min(edge, lz);
            if (!walkTile(tx, tz + 1)) edge = std::min(edge, T - 1 - lz);
            if (edge == 5) return {l.inlay, false};
            if (edge < 5) return {l.path[hash3(_x / 6, 1, _z / 6, mSeed) % 3], false};
            if (room >= 0 && l.rug[0] != 0)
            {
                const auto& r = mPlan.rooms[room];
                const float dx = std::fabs(_x + 0.5f - (r.x + r.w * 0.5f) * T), dz = std::fabs(_z + 0.5f - (r.y + r.h * 0.5f) * T);
                const bool vertical = r.h >= r.w;
                const float across = vertical ? dx : dz, along = vertical ? dz : dx, half = (vertical ? r.h : r.w) * T * 0.5f - 20.0f;
                if (std::max(r.w, r.h) >= 6 && std::min(r.w, r.h) >= 4 && across < 13.0f && along < half)
                {
                    const bool border = (across > 10.0f && across < 12.0f) || along > half - 2.0f;
                    const float zig = std::fabs(std::fmod(along, 16.0f) - 8.0f);
                    return {border || std::fabs(across - zig) < 0.8f ? l.rug[1] : l.rug[0], false};
                }
            }
        }
        if (l.puddle != 0)
        {
            const float wet = fbm2(_x * 0.030f + 40.0f, _z * 0.030f, mSeed + 12);
            if (wet > 0.655f) return {l.puddle, false};
        }

        if (is(DungeonTheme::FOREST))
        {
            // 踏み固められた土の道と、まばらな飛び石
            const bool dirt = aisle ? patch < 0.66f : patch > 0.60f;
            if (dirt)
            {
                const CellPattern c = cobble(static_cast<float>(_x), static_cast<float>(_z), 9.0f, mSeed);
                if (c.id % 5 == 0 && c.edge > 1.6f) return {l.brick[c.id % 3], false};
                return {l.path[(speck % 7 == 0) ? 1 : (speck % 5 == 0) ? 2 : 0], false};
            }
            return {l.tile[patch < 0.40f ? 1 : speck % 6 == 0 ? 2 : 0], false};
        }
        if (is(DungeonTheme::RUINS))
        {
            if (aisle)
            {
                const CellPattern c = cobble(static_cast<float>(_x), static_cast<float>(_z), 7.0f, mSeed);
                return {patch > 0.62f && speck % 3 != 0 ? l.cap[0] : l.path[c.id % 3], c.edge < 0.9f};
            }
            const int row = _z / 8, ox = _x + (row % 2) * 4;
            const uint32_t id = hash3(ox / 8, 0, row, mSeed);
            const bool gap = ox % 8 == 0 || _z % 8 == 0;
            if (patch > 0.60f && (gap || speck % 4 == 0)) return {l.cap[speck % 2 == 0 ? 0 : 2], false};
            return {l.tile[id % 3], gap || id % 41 == 0};
        }
        if (is(DungeonTheme::SANCTUM))
        {
            if (aisle)
            {
                const int edge = std::min(std::min(_x % T, T - 1 - _x % T), std::min(_z % T, T - 1 - _z % T));
                return {edge == 2 ? l.groove : l.path[hash3(_x / 8, 0, _z / 8, mSeed) % 3], false};
            }
            const int lx = _x % T, lz = _z % T;
            if (lx == 0 || lz == 0) return {l.groove, false};
            const bool diamond = std::abs(lx - 8) + std::abs(lz - 8) < 4;
            const int k = (tx + tz) % 2;
            return {diamond ? l.tile[1 - k] : l.tile[k], false};
        }
        if (is(DungeonTheme::ICE))
        {
            if (patch > 0.55f || aisle) return {l.path[speck % 3], false}; // 雪
            const CellPattern c = cobble(static_cast<float>(_x), static_cast<float>(_z), 23.0f, mSeed);
            return {c.edge < 0.8f ? l.groove : l.tile[c.id % 3], false};
        }
        if (is(DungeonTheme::DESERT))
        {
            const float ripple = std::sin((_x * 0.35f + _z * 0.9f) * 0.62f + patch * 14.0f); // 風紋
            const Mat sand = l.path[ripple > 0.62f ? 2 : ripple < -0.55f ? 1 : 0];
            if (aisle || patch > 0.53f) return {sand, false};
            const int row = _z / 12, ox = _x + (row % 2) * 6;
            const bool gap = ox % 12 == 0 || _z % 12 == 0;
            if (patch > 0.47f && (gap || speck % 3 == 0)) return {sand, false};
            return {l.tile[hash3(ox / 12, 0, row, mSeed) % 3], gap};
        }
        if (is(DungeonTheme::FUNGAL))
        {
            const CellPattern c = cobble(static_cast<float>(_x), static_cast<float>(_z), 11.0f, mSeed);
            if (c.edge < 1.0f) return {patch < 0.40f && c.edge < 0.7f ? l.groove : l.rock[1], patch >= 0.40f || c.edge >= 0.7f}; // 菌糸が光る割れ目
            if (patch > 0.57f && speck % 4 != 0) return {l.cap[speck % 3], false};
            return {(aisle ? l.path : l.tile)[c.id % 3], false};
        }
        if (is(DungeonTheme::CLOCKWORK))
        {
            const int lx = _x % T, lz = _z % T;
            if (aisle)
            {
                const bool alongX = walkTile(tx - 1, tz) || walkTile(tx + 1, tz);
                const int u = alongX ? _z : _x, v = alongX ? _x : _z;
                return {u % T == 2 || u % T == T - 3 ? l.trim : l.path[hash3(u / 4, 1, v / 14 + u / 4, mSeed) % 3], u % 4 == 0 && u % T != 0};
            }
            const uint32_t id = hash3(tx, 5, tz, mSeed);
            if (lx == 0 || lz == 0) return {l.groove, true};
            if ((lx == 2 || lx == T - 2) && (lz == 2 || lz == T - 2)) return {l.trim, false}; // びょう
            if (id % 5 == 0 && lx > 3 && lx < T - 3 && lz > 3 && lz < T - 3) return {(lx + lz) % 3 == 0 ? l.trim : l.groove, (lx + lz) % 3 != 0}; // 格子の床
            if (id % 5 == 1) // 床に埋まった歯車
            {
                const float gx = lx - 8.0f, gz = lz - 8.0f, gd = std::sqrt(gx * gx + gz * gz);
                if (gd < 5.2f + (std::sin(std::atan2(gz, gx) * 8.0f) > 0 ? 1.2f : 0.0f) && gd > 2.0f) return {l.trim, false};
            }
            return {l.tile[id % 3], false};
        }
        if (is(DungeonTheme::ABYSS))
        {
            const CellPattern c = cobble(static_cast<float>(_x), static_cast<float>(_z), 15.0f, mSeed);
            if (c.edge < 1.1f) return {speck % 41 == 0 ? l.speck : l.groove, speck % 41 != 0}; // 割れ目の奥に星
            return {patch > 0.56f ? l.cap[c.id % 3] : (aisle ? l.path : l.tile)[c.id % 3], false};
        }
        const CellPattern c = cobble(static_cast<float>(_x), static_cast<float>(_z), is(DungeonTheme::VOLCANO) ? 13.0f : 9.0f, mSeed);
        if (is(DungeonTheme::MIST) && patch > 0.58f && speck % 3 != 0) return {l.cap[speck % 2], false};
        const bool crack = c.edge < 1.0f; // 溶岩の割れ目が光るのは一部だけ
        if (is(DungeonTheme::VOLCANO) && crack)
        {
            return patch < 0.40f && c.edge < 0.75f ? FloorPick{l.tile[0], true} : FloorPick{l.rock[1], false};
        }
        return {(aisle ? l.path : l.tile)[c.id % 3], crack};
    }

    /// @brief 大時計の床の文字盤。針は止まったまま
    Mat clockFloor(float _dx, float _dz, float _d, float _radius, int _room) const
    {
        const Look& l = mLook;
        const float a = std::atan2(_dx, -_dz);
        const auto hand = [&](float _angle, float _length, float _width) {
            const float t = _dx * std::sin(_angle) - _dz * std::cos(_angle), s = _dx * std::cos(_angle) + _dz * std::sin(_angle);
            return t > -3.0f && t < _length && std::fabs(s) < _width * (1.0f - 0.5f * t / _length);
        };
        const uint32_t h = hash3(_room, 6, 0, mSeed);
        if (_d < 2.4f || hand((h % 12) * PI_F / 6.0f, _radius * 0.50f, 1.9f) || hand(((h >> 5) % 12) * PI_F / 6.0f, _radius * 0.76f, 1.3f)) return l.trim;
        const float tick = std::fabs(std::remainder(a, PI_F / 6.0f)) * _d;
        if (_d > _radius * 0.80f && _d < _radius * 0.93f && tick < 1.1f) return l.inlay;
        if (std::fabs(_d - _radius * 0.72f) < 0.6f) return l.inlay;
        return _d < _radius * 0.72f ? l.path[1] : l.path[0];
    }

    // ---- 壁 ----
    int wallTop(int _x, int _z) const
    {
        const Look& l = mLook;
        const float d = mDist[col(_x, _z)];
        const float n = fbm2(_x * 0.028f, _z * 0.028f, mSeed + 21);
        float h = l.wallHeight + (n - 0.42f) * l.wallRough * 2.2f + std::min(d, 40.0f) * 0.16f;
        if (l.bricks)
        {
            h = l.wallHeight + std::floor(n * 3.0f) * 3.0f + (d > 14.0f ? 4.0f : 0.0f);
        }
        else
        {
            // 岩棚: 段を付けて崖らしくする
            const float step = is(DungeonTheme::VOLCANO) ? 6.0f : 4.0f;
            const float jag = valueNoise(_x * 0.13f, 1.0f, _z * 0.13f, mSeed + 22) * step;
            h = std::floor((h + jag) / step) * step;
            if (is(DungeonTheme::VOLCANO) || is(DungeonTheme::ICE) || is(DungeonTheme::ABYSS))
            {
                const CellPattern c = cobble(static_cast<float>(_x), static_cast<float>(_z), 8.0f, mSeed + 5); // 柱状節理・氷柱
                h += static_cast<float>(c.id % 9) - 3.0f - (c.edge < 0.8f ? 1.0f : 0.0f);
            }
        }
        float y = FLOOR + std::max(3.0f, h);
        const float cap = limitAt(_x, _z);
        if (y > cap)
        {
            y = l.bricks ? cap : std::floor(cap / 2.0f) * 2.0f;
        }
        const int border = std::min(std::min(_x, _z), std::min(SIZE - 1 - _x, SIZE - 1 - _z));
        return std::clamp(static_cast<int>(y), FLOOR + 3, std::min(HEIGHT - 14, FLOOR + 6 + border * 2));
    }

    Mat rockAt(int _x, int _y, int _z) const
    {
        const Look& l = mLook;
        const float strata = _y * 0.30f + valueNoise(_x * 0.06f, _y * 0.05f, _z * 0.06f, mSeed + 31) * 4.0f;
        const int band = static_cast<int>(std::floor(strata));
        const uint32_t h = hash3(_x / 3, _y / 2, _z / 3, mSeed + 32);
        return l.rock[h % 7 == 0 ? 2 : ((band % 3) + 3) % 3];
    }

    void fillTerrain()
    {
        VoxelGrid& g = grid();
        const Look& l = mLook;
        parallelFor(SIZE, [&](int z) {
            for (int x = 0; x < SIZE; ++x)
            {
                const size_t c = col(x, z);
                mBase[c] = static_cast<uint8_t>(mWalk[c] ? FLOOR : mBasin[c] ? LIQUID : wallTop(x, z));
            }
        });
        parallelFor(SIZE, [&](int z) {
            for (int x = 0; x < SIZE; ++x)
            {
                const size_t c = col(x, z);
                const int tx = x / T, tz = z / T;
                Mat* v = g.data().data() + static_cast<size_t>(z) * SIZE + x;
                const std::ptrdiff_t up = static_cast<std::ptrdiff_t>(SIZE) * SIZE;
                const auto put = [&](int y, Mat m) { v[up * y] = m; };

                if (mWalk[c])
                {
                    if (mBridge[tz][tx] != 0)
                    {
                        fillBridge(x, z, mBridge[tz][tx], put);
                        mTop[c] = FLOOR;
                        continue;
                    }
                    const FloorPick f = floorAt(x, z);
                    for (int y = 0; y < FLOOR - 1; ++y)
                    {
                        put(y, y > 8 ? l.brick[hash3(x / 6, y / 4, z / 6, mSeed) % 3] : l.rock[0]);
                    }
                    if (f.groove)
                    {
                        put(FLOOR - 2, l.groove);
                    }
                    else
                    {
                        put(FLOOR - 1, f.m);
                    }
                    mTop[c] = FLOOR;
                    continue;
                }

                const int d = mDist[c];
                if (mBasin[c])
                {
                    fillBasin(x, z, d, put);
                    continue;
                }

                const int top = mBase[c];
                mTop[c] = static_cast<uint8_t>(top);
                for (int y = 0; y < top; ++y)
                {
                    const bool nearTop = y >= top - 2;
                    if (d > 3 && !nearTop)
                    {
                        const int cliff = cliffDepth(x, z, y);
                        if (cliff == 0)
                        {
                            put(y, l.rock[0]); // 見えない内部
                            continue;
                        }
                        // 水辺に面した崖の凹凸
                        const float carve = valueNoise(x * 0.19f, y * 0.30f, z * 0.19f, mSeed + 44);
                        if (y > LIQUID + 1 && ((cliff == 1 && carve > 0.42f) || (cliff == 2 && carve > 0.64f)))
                        {
                            continue;
                        }
                    }
                    // 石積み・岩肌の凹凸
                    if (d <= 2 && y >= FLOOR)
                    {
                        if (l.bricks)
                        {
                            const int row = y / 5, along = x + z + (row % 2) * 5;
                            const bool mortar = y % 5 == 0 || along % 10 == 0;
                            const uint32_t id = hash3(along / 10, row, (x - z) / 10, mSeed);
                            if (d == 1 && (mortar || id % 19 == 0) && y < top - 1 && y > FLOOR + 1)
                            {
                                continue;
                            }
                            const bool plinth = y <= FLOOR + 1 || y == top - 1;
                            put(y, plinth ? l.trim : (is(DungeonTheme::RUINS) && id % 13 == 0) ? l.cap[2] : l.brick[id % 3]);
                            continue;
                        }
                        const float carve = valueNoise(x * 0.21f, y * 0.26f, z * 0.21f, mSeed + 41);
                        if ((d == 1 && carve > 0.54f) || (d == 2 && carve > 0.74f))
                        {
                            continue;
                        }
                    }
                    if (nearTop)
                    {
                        const float p = valueNoise(x * 0.09f, 4.0f, z * 0.09f, mSeed + 42);
                        put(y, l.cap[p > 0.62f ? 1 : p < 0.34f ? 2 : 0]);
                    }
                    else if (!l.bricks && d <= 3 && y >= top - 2 - static_cast<int>(hash3(x, 0, z, mSeed + 43) % 4))
                    {
                        put(y, l.cap[2]); // ふちから垂れる草や雪
                    }
                    else
                    {
                        put(y, l.bricks && d > 2 ? l.rock[(y / 4) % 3] : rockAt(x, y, z));
                    }
                }
            }
        });
    }

    /// @brief 側面が見える崖の表面からの深さ（0なら見えない内部）
    int cliffDepth(int _x, int _z, int _y) const
    {
        for (int r = 1; r <= 3; ++r)
        {
            for (const auto& o : {std::pair<int, int>{r, 0}, {-r, 0}, {0, r}, {0, -r}})
            {
                const int x = std::clamp(_x + o.first, 0, SIZE - 1), z = std::clamp(_z + o.second, 0, SIZE - 1);
                if (mBase[col(x, z)] <= _y + 1)
                {
                    return r;
                }
            }
        }
        return 0;
    }

    template <class Put>
    void fillBasin(int _x, int _z, int _d, const Put& _put)
    {
        const Look& l = mLook;
        const size_t c = col(_x, _z);
        // 部屋や通路のふちの低い縁石。橋の脇には欄干を付ける
        if (_d <= 2)
        {
            const int bridge = bridgeNear(_x, _z);
            if (bridge == 0)
            {
                const int along = (_x + _z) % 9;
                const int top = FLOOR + (_d == 1 ? 1 : 0) + (along < 2 ? 1 : 0);
                for (int y = 0; y < top; ++y)
                {
                    _put(y, y >= FLOOR - 1 ? l.trim : l.brick[hash3((_x + _z) / 6, y / 4, 0, mSeed) % 3]);
                }
                mTop[c] = static_cast<uint8_t>(top);
                return;
            }
            const int along = bridge == 1 ? _x : _z;
            if (_d == 1)
            {
                const bool post = along % 8 < 2;
                if (post)
                {
                    for (int y = 2; y < FLOOR + 6; ++y) { _put(y, l.rail); }
                }
                else
                {
                    const int sag = l.bricks ? 0 : (std::abs(along % 8 - 5) < 2 ? 1 : 0);
                    _put(FLOOR + 4 - sag, l.rail);
                    _put(FLOOR - 1, l.deck[1]);
                    if (l.bricks) { _put(FLOOR, l.rail); _put(FLOOR + 1, l.rail); }
                }
            }
        }
        const float n = fbm2(_x * 0.06f, _z * 0.06f, mSeed + 51);
        float bed = 2.0f + n * 4.5f + std::max(0.0f, 6.0f - _d) * 0.4f;
        const bool shoal = n > 0.66f && _d > 6; // 水面から出る岩
        if (shoal)
        {
            bed = LIQUID + (n - 0.66f) * 42.0f;
        }
        const int top = std::clamp(static_cast<int>(bed), 1, 20);
        const int limit = static_cast<int>(limitAt(_x, _z)) - 2;
        for (int y = 0; y < std::min(top, std::max(limit, LIQUID)); ++y)
        {
            _put(y, shoal ? (y >= top - 1 ? l.cap[0] : l.rock[hash3(_x / 3, y / 2, _z / 3, mSeed) % 3]) : l.bed);
        }
        mTop[c] = static_cast<uint8_t>(std::max(top, LIQUID));
        if (shoal)
        {
            return;
        }
        if (l.fluid == Liquid::LAVA)
        {
            for (int y = top; y < LIQUID; ++y) { _put(y, l.liquid); }
        }
        else
        {
            mWorld->water[c] = 1;
            if (l.fluid == Liquid::MIRROR)
            {
                // 奈落の底に沈んだ星
                for (int y = 1; y < top; ++y) { _put(y, 0); }
                _put(0, hash3(_x / 2, 7, _z / 2, mSeed) % 61 == 0 ? l.speck : l.bed);
            }
        }
    }

    int bridgeNear(int _x, int _z) const
    {
        for (const auto& o : {std::pair<int, int>{3, 0}, {-3, 0}, {0, 3}, {0, -3}})
        {
            const int tx = (_x + o.first) / T, tz = (_z + o.second) / T;
            if (tx >= 0 && tz >= 0 && tx < N && tz < N && mBridge[tz][tx] != 0)
            {
                return mBridge[tz][tx];
            }
        }
        return 0;
    }

    template <class Put>
    void fillBridge(int _x, int _z, int _dir, const Put& _put)
    {
        const Look& l = mLook;
        const int along = _dir == 1 ? _x : _z, across = (_dir == 1 ? _z : _x) % T;
        const uint32_t plank = hash3(along / 4, 0, _dir, mSeed);
        _put(0, l.bed); _put(1, l.bed); _put(2, l.bed);
        if (l.fluid == Liquid::LAVA)
        {
            for (int y = 3; y < LIQUID; ++y) { _put(y, l.liquid); }
        }
        else
        {
            mWorld->water[col(_x, _z)] = 1;
        }
        if (l.bricks || is(DungeonTheme::VOLCANO))
        {
            // 石橋: 橋脚とアーチ
            const float arch = std::fabs(static_cast<float>(along % 32) - 16.0f) / 16.0f;
            const int under = 11 - static_cast<int>(arch * arch * 9.0f);
            for (int y = under; y < FLOOR; ++y)
            {
                _put(y, y == FLOOR - 1 ? (along % 8 == 0 || across == 0 || across == T - 1 ? l.trim : l.deck[plank % 2]) : l.brick[hash3(along / 6, y / 4, across / 6, mSeed) % 3]);
            }
            return;
        }
        // 板橋: 板のすき間から水面が見える
        if (along % 4 != 0 || plank % 3 == 0)
        {
            _put(FLOOR - 1, l.deck[plank % 2]);
        }
        if (across == 3 || across == T - 4)
        {
            _put(FLOOR - 2, l.rail);
            if (along % T < 2)
            {
                for (int y = 2; y < FLOOR - 2; ++y) { _put(y, l.rail); }
            }
        }
    }

    // ---- 階段 ----
    void makeStairs()
    {
        VoxelGrid& g = grid();
        const Look& l = mLook;
        const Mat glow = mWorld->palette.add(mat(0xE8F6FF, 3.0f, 0.1f, 0, 0.1f, MAT_PORTAL));
        for (int tz = 0; tz < N; ++tz)
        {
            for (int tx = 0; tx < N; ++tx)
            {
                if (cellAt(tx, tz) != STEP)
                {
                    continue;
                }
                const int x0 = tx * T, z0 = tz * T;
                for (int z = 0; z < T; ++z)
                {
                    for (int x = 0; x < T; ++x)
                    {
                        const bool frame = x < 2 || x > T - 3 || z < 1;
                        const int top = frame ? FLOOR + (x < 2 || x > T - 3 ? 1 : 0) : std::max(1, FLOOR - 1 - ((T - 1 - z) / 2) * 2);
                        for (int y = 0; y < HEIGHT; ++y)
                        {
                            Mat m = 0;
                            if (y < top)
                            {
                                m = frame ? (y >= top - 1 ? l.trim : l.brick[hash3(x / 4, y / 3, z / 4, mSeed) % 3]) : (y == top - 1 ? l.trim : l.brick[1]);
                            }
                            g.set(x0 + x, y, z0 + z, m);
                        }
                        if (!frame && z < 3 && z > 0)
                        {
                            for (int y = 1; y < 9; ++y) { g.set(x0 + x, y, z0 + z, glow); } // 奥の光の扉
                        }
                    }
                }
                mWorld->lights.push_back({Vec3(x0 + 8.0f, 13.0f, z0 + 8.0f), mLook.stairs, 78.0f, 0.15f});
            }
        }
    }

    // ---- 手前を向いた壁の飾り ----
    bool solidWall(int _x, int _y, int _z) { return grid().get(_x, _y, _z) != 0; }

    void alcove(int _cx, int _z0, uint32_t _h)
    {
        VoxelGrid& g = grid();
        const int half = 6, depth = 9;
        for (int x = -half - 1; x <= half + 1; ++x)
        {
            const int top = FLOOR + 21 - (std::abs(x) * std::abs(x)) / 7;
            for (int y = FLOOR; y <= top + 1; ++y)
            {
                for (int d = 1; d <= depth; ++d)
                {
                    const bool rim = std::abs(x) == half + 1 || y > top;
                    if (rim)
                    {
                        if (d <= 2) { g.set(_cx + x, y, _z0 - d, mLook.trim); }
                    }
                    else
                    {
                        g.set(_cx + x, y, _z0 - d, d == depth ? mLook.brick[hash3(x / 3, y / 4, 0, _h) % 3] : 0);
                    }
                }
            }
        }
        const int zc = _z0 - 5;
        switch (_h % 4)
        {
        case 0:
            props::statue(*mWorld, _cx, FLOOR, zc, is(DungeonTheme::VOLCANO) ? 0x5A4644 : is(DungeonTheme::DESERT) ? 0xC8A46A : is(DungeonTheme::CLOCKWORK) ? 0xB08848 : is(DungeonTheme::ABYSS) ? 0x4A4E78 : 0x9AA0B0, mLook.glass);
            break;
        case 1:
            if (is(DungeonTheme::CLOCKWORK))
            {
                props::wallClock(*mWorld, _cx, FLOOR + 11, _z0 - depth + 1, 6.6f, _h);
                break;
            }
            if (is(DungeonTheme::DESERT))
            {
                props::obelisk(*mWorld, _cx, FLOOR, zc, 18, 0xC8A46A, 0x4AE0D0);
                break;
            }
            props::crystals(*mWorld, Vec3(_cx + 0.5f, FLOOR, zc + 0.5f), 15.0f, is(DungeonTheme::VOLCANO) ? 0xFF6A2A : is(DungeonTheme::FOREST) ? 0x8AF06A : is(DungeonTheme::FUNGAL) ? 0xFF7AC0 : is(DungeonTheme::ABYSS) ? 0xFFE6A8 : 0x50C8FF, 2.2f, 5, _h);
            mWorld->lights.push_back({Vec3(_cx + 0.5f, FLOOR + 10.0f, _z0 + 1.0f), is(DungeonTheme::VOLCANO) ? Vec3(4.6f, 1.6f, 0.6f) : is(DungeonTheme::FOREST) ? Vec3(1.6f, 3.8f, 1.0f) : is(DungeonTheme::FUNGAL) || is(DungeonTheme::ABYSS) ? mLook.torch * 0.8f : Vec3(0.9f, 3.0f, 4.8f), 60.0f, 0.1f});
            return;
        case 2:
            props::pot(*mWorld, _cx - 3, FLOOR, zc, 2.8f, 0xB4643C);
            props::pot(*mWorld, _cx + 3, FLOOR, zc - 1, 2.2f, 0x4A7A8C);
            props::pot(*mWorld, _cx + 1, FLOOR, zc + 3, 1.7f, 0xC89A3C);
            break;
        default:
            props::bookshelf(*mWorld, _cx - 5, FLOOR, _z0 - depth + 1, 11, 16, _h);
            break;
        }
        mWorld->lights.push_back({Vec3(_cx + 0.5f, FLOOR + 17.0f, _z0 - 2.0f), mLook.lamp * 0.7f, 46.0f, 0.4f});
    }

    void decorateFacades()
    {
        const Look& l = mLook;
        if (!is(DungeonTheme::FOREST))
        {
            for (const auto& r : mPlan.rooms)
            {
                if (std::min(r.w, r.h) >= 4)
                {
                    mWorld->lights.push_back({Vec3((r.x + r.w * 0.5f) * T, 34.0f, (r.y + r.h * 0.5f) * T), l.lamp * 0.8f, 96.0f, 0.1f});
                }
            }
        }
        for (int tz = 0; tz + 1 < N; ++tz)
        {
            int run = 0;
            for (int tx = 0; tx < N; ++tx)
            {
                if (walkTile(tx, tz) || !walkTile(tx, tz + 1))
                {
                    run = 0;
                    continue;
                }
                const int z0 = (tz + 1) * T, cx = tx * T + 8;
                const uint32_t h = hash3(tx, 9, tz, mSeed);
                if (!solidWall(cx, FLOOR + 12, z0 - 5) || mBasin[col(cx, z0 - 3)])
                {
                    run = 0;
                    continue;
                }
                ++run;
                const bool room = mRoom[tz + 1][tx] >= 0 && cellAt(tx, tz + 1) != AISLE;
                const bool tall = solidWall(cx, FLOOR + 21, z0 - 8) && !walkTile(tx, tz - 1);
                const int torchEvery = room ? 3 : 4;
                if (run % torchEvery == (room ? 2 : 1))
                {
                    if (is(DungeonTheme::MIST) || is(DungeonTheme::ICE))
                    {
                        const bool ice = is(DungeonTheme::ICE);
                        props::crystals(*mWorld, Vec3(cx + 0.5f, FLOOR + 9.0f, z0 - 2.5f), 9.0f, ice ? 0x7AC8FF : (h & 64) ? 0xB88AFF : 0x4AF0D8, 2.6f, 5, h);
                        const Vec3 lc = ice ? l.torch : (h & 64) ? Vec3(4.0f, 2.4f, 6.6f) : l.torch;
                        mWorld->lights.push_back({Vec3(cx + 0.5f, FLOOR + 14.0f, z0 + 4.0f), lc, 82.0f, 0.12f});
                    }
                    else if (is(DungeonTheme::FUNGAL)) // 壁から生えた光るきのこ
                    {
                        const uint32_t hue = (h & 64) ? 0xFF9A4A : 0xFF6AB4;
                        props::mushroom(*mWorld, Vec3(cx + 0.5f, FLOOR + 9.0f, z0 - 0.5f), 4.0f, 4.6f, hue, 1.7f, h);
                        props::mushroom(*mWorld, Vec3(cx + 5.5f, FLOOR + 5.0f, z0 - 0.5f), 2.4f, 2.6f, hue, 1.7f, h + 3);
                        mWorld->lights.push_back({Vec3(cx + 0.5f, FLOOR + 14.0f, z0 + 5.0f), (h & 64) ? Vec3(6.4f, 3.0f, 1.2f) : l.torch, 82.0f, 0.1f});
                    }
                    else if (is(DungeonTheme::ABYSS)) // 壁に刺さった流れ星
                    {
                        props::crystals(*mWorld, Vec3(cx + 0.5f, FLOOR + 10.0f, z0 - 2.0f), 7.0f, 0xFFE6A8, 3.0f, 5, h);
                        mWorld->lights.push_back({Vec3(cx + 0.5f, FLOOR + 14.0f, z0 + 4.0f), l.torch, 84.0f, 0.2f});
                    }
                    else
                    {
                        props::wallTorch(*mWorld, cx, FLOOR + 13, z0, l.torch, l.flame);
                    }
                }
                else if (tall && room && h % 5 < 2)
                {
                    alcove(cx, z0, h >> 4);
                }
                else if (is(DungeonTheme::CLOCKWORK) && h % 3 != 0 && solidWall(cx, FLOOR + 20, z0 - 2))
                {
                    if (h % 3 == 1) { props::wallClock(*mWorld, cx, FLOOR + 12, z0, 5.2f, h >> 6); }
                    else
                    {
                        props::gear(*mWorld, cx - 3, FLOOR + 14, z0, 5.4f, false, 0xB08038, h >> 6);
                        props::gear(*mWorld, cx + 5, FLOOR + 8, z0, 3.0f, false, 0x8A8E9C, h >> 9);
                    }
                }
                else if (l.bricks && h % 3 != 0 && solidWall(cx, FLOOR + 20, z0 - 2))
                {
                    const uint32_t cloths[3] = {0x9A2E3A, 0x2A4A8C, 0x3C6A4A};
                    props::banner(*mWorld, cx, FLOOR + 20, z0, 9, 16, is(DungeonTheme::SANCTUM) ? 0x3A3F86 : is(DungeonTheme::DESERT) ? ((h >> 7) % 2 ? 0x1E7E86 : 0xB4482C) : cloths[(mSeed + tz) % 3], 0xE0B050);
                }
                if (is(DungeonTheme::FOREST) || is(DungeonTheme::RUINS) || is(DungeonTheme::MIST) || is(DungeonTheme::FUNGAL))
                {
                    const uint32_t green = is(DungeonTheme::MIST) ? 0x2F8A74 : is(DungeonTheme::FUNGAL) ? 0xB4587E : 0x5A8A3A;
                    for (int i = 0; i < 4; ++i)
                    {
                        const uint32_t k = hash3(tx, i, tz, mSeed + 61);
                        const int x = tx * T + static_cast<int>(k % T);
                        props::hangingVine(*mWorld, x, mTop[col(x, z0 - 1)], z0, 4 + static_cast<int>((k >> 5) % 12), green, k);
                    }
                }
                // 部屋の角や壁の継ぎ目の柱
                if (l.bricks && room && (run == 1 || !walkTile(tx + 1, tz + 1) || run % 6 == 0))
                {
                    pillar(run == 1 ? tx * T + 2 : tx * T + T - 3, z0, std::min(static_cast<int>(mTop[col(cx, z0 - 4)]) + 2, HEIGHT - 6));
                }
            }
        }
    }

    void pillar(int _x, int _z0, int _top)
    {
        VoxelGrid& g = grid();
        for (int y = FLOOR; y < _top; ++y)
        {
            const bool wide = y < FLOOR + 3 || y > _top - 4;
            const int r = wide ? 3 : 2;
            for (int x = -r; x <= r; ++x)
            {
                for (int d = -1; d <= (wide ? 2 : 1); ++d)
                {
                    const bool flute = !wide && std::abs(x) == 1 && d == 1;
                    if (!flute) { g.set(_x + x, y, _z0 + d - 1, wide ? mLook.trim : mLook.brick[2]); }
                }
            }
        }
    }

    // ---- 水辺 ----
    void decorateShores()
    {
        VoxelGrid& g = grid();
        const Look& l = mLook;
        const Mat pad = is(DungeonTheme::FOREST) || is(DungeonTheme::MIST) || is(DungeonTheme::DESERT) ? mWorld->palette.add(mat(is(DungeonTheme::MIST) ? 0x3CA08C : 0x5AA84A, 0, 0.3f, 0, 0.1f, MAT_LEAF)) : static_cast<Mat>(0);
        const Mat lotus = pad != 0 ? mWorld->palette.add(mat(is(DungeonTheme::MIST) ? 0x9AF4FF : 0xFFC0DC, is(DungeonTheme::MIST) ? 1.8f : 0.2f)) : static_cast<Mat>(0);
        int lamps = 0;
        for (int z = 8; z < SIZE - 8; z += 7)
        {
            for (int x = 8; x < SIZE - 8; x += 7)
            {
                const uint32_t h = hash3(x, 2, z, mSeed + 71);
                const int px = x + static_cast<int>(h % 5), pz = z + static_cast<int>((h >> 4) % 5);
                const size_t c = col(px, pz);
                if (!mBasin[c] || mDist[c] > 60)
                {
                    continue;
                }
                // 縁石の上の灯り
                if (mDist[c] <= 2 && bridgeNear(px, pz) == 0)
                {
                    if (h % 5 == 0 && lamps < 34 && lightsNear(px, pz, 58.0f) == 0)
                    {
                        props::standingLantern(*mWorld, px, mTop[c], pz, 8, l.lamp, l.glass);
                        ++lamps;
                    }
                    continue;
                }
                if (pad != 0 && !mWorld->water.empty() && mWorld->water[c] && mDist[c] > 5 && h % 5 == 0)
                {
                    const int r = 2 + static_cast<int>((h >> 9) % 3);
                    for (int dz = -r; dz <= r; ++dz)
                    {
                        for (int dx = -r; dx <= r; ++dx)
                        {
                            const size_t cc = col(px + dx, pz + dz);
                            if (dx * dx + dz * dz <= r * r + 1 && !(dx >= 0 && std::abs(dz) < dx * 0.4f && dx > 0) && mWorld->water[cc])
                            {
                                g.setIfEmpty(px + dx, LIQUID + 1, pz + dz, pad);
                            }
                        }
                    }
                    if (h % 3 == 0)
                    {
                        g.set(px, LIQUID + 2, pz, lotus);
                        g.box(px - 1, LIQUID + 2, pz, px + 1, LIQUID + 2, pz, lotus);
                        g.box(px, LIQUID + 2, pz - 1, px, LIQUID + 2, pz + 1, lotus);
                        g.set(px, LIQUID + 3, pz, lotus);
                    }
                }
                if ((is(DungeonTheme::MIST) || is(DungeonTheme::ICE)) && h % 13 == 0 && mDist[c] > 7 && limitAt(px, pz) > FLOOR + 14)
                {
                    const bool ice = is(DungeonTheme::ICE);
                    props::crystals(*mWorld, Vec3(px + 0.5f, 3.0f, pz + 0.5f), 17.0f, ice ? 0x6AB8F4 : (h & 1024) ? 0xB88AFF : 0x4AF0D8, ice ? 1.2f : 1.9f, 6, h);
                    if (lightsNear(px, pz, 44.0f) == 0)
                    {
                        mWorld->lights.push_back({Vec3(px + 0.5f, 16.0f, pz + 0.5f), ice ? Vec3(0.9f, 1.8f, 3.2f) : (h & 1024) ? Vec3(2.6f, 1.5f, 4.4f) : Vec3(0.7f, 3.4f, 3.2f), 62.0f, 0.1f});
                    }
                }
                if (is(DungeonTheme::FUNGAL) && h % 13 == 0 && mDist[c] > 7 && limitAt(px, pz) > FLOOR + 14)
                {
                    props::mushroom(*mWorld, Vec3(px + 0.5f, 3.0f, pz + 0.5f), 13.0f + (h >> 7) % 5, 6.0f, (h & 1024) ? 0xFF8A3C : 0xE85AA8, 1.2f, h);
                    if (lightsNear(px, pz, 44.0f) == 0)
                    {
                        mWorld->lights.push_back({Vec3(px + 0.5f, 14.0f, pz + 4.5f), (h & 1024) ? Vec3(4.2f, 2.0f, 0.7f) : Vec3(3.8f, 1.2f, 2.6f), 60.0f, 0.1f});
                    }
                }
                if (is(DungeonTheme::CLOCKWORK) && h % 19 == 0 && mDist[c] > 8 && limitAt(px, pz) > FLOOR + 12) // 油に沈みかけた歯車
                {
                    props::gear(*mWorld, px, LIQUID + 2, pz, 5.0f + (h >> 7) % 4, (h & 256) != 0, (h & 512) ? 0xB08038 : 0x7E8494, h >> 9);
                }
                if ((is(DungeonTheme::SANCTUM) || is(DungeonTheme::ABYSS)) && h % 17 == 0 && mDist[c] > 9 && limitAt(px, pz) > FLOOR + 16)
                {
                    floatingIsle(px, 20 + static_cast<int>((h >> 7) % 12), pz, 4.0f + (h >> 12) % 4, h);
                }
            }
        }

        // 滝: 水辺の北に高い崖がある場所
        int falls = 0;
        for (int z = 12; z < SIZE - 12; z += 3)
        {
            for (int x = 12; x < SIZE - 24 && falls < 12; x += 6)
            {
                const uint32_t h = hash3(x, 5, z, mSeed + 81);
                const size_t c = col(x + 4, z);
                if (!mBasin[c] || mBasin[col(x + 4, z - 1)] || mWalk[col(x + 4, z - 1)] || mDist[c] > 70 || h % 9 != 0)
                {
                    continue;
                }
                const int top = mTop[col(x + 4, z - 5)];
                bool clear = top > FLOOR + 10;
                for (int i = 0; i < 9 && clear; i += 2)
                {
                    clear = mBasin[col(x + i, z + 4)] && !mWalk[col(x + i, z - 3)] && bridgeNear(x + i, z + 2) == 0 && mTop[col(x + i, z + 4)] <= LIQUID;
                }
                if (!clear)
                {
                    continue;
                }
                const bool lava = l.fluid == Liquid::LAVA;
                for (int i = -1; i < 9; ++i) // 流路を掘って岩肌を平らにする
                {
                    for (int y = LIQUID; y < HEIGHT; ++y)
                    {
                        for (int d = 0; d < 3; ++d) { g.set(x + i, y, z + d, 0); }
                        for (int d = 1; d < 8; ++d) { g.set(x + i, y, z - d, y < top - (i >= 0 && i < 8 ? 1 : -1) ? (d == 1 ? rockAt(x + i, y, z) : l.rock[1]) : 0); }
                    }
                }
                props::waterfall(*mWorld, x, top - 1, LIQUID, z, 8, fallColor(), lava ? 3.0f : is(DungeonTheme::SANCTUM) ? 1.2f : is(DungeonTheme::ABYSS) ? 1.8f : is(DungeonTheme::FUNGAL) || is(DungeonTheme::CLOCKWORK) ? 0.6f : 0.25f);
                if (lava)
                {
                    mWorld->lights.push_back({Vec3(x + 4.0f, 22.0f, z + 7.0f), Vec3(7.5f, 2.6f, 0.6f), 84.0f, 0.3f});
                }
                ++falls;
                x += 60;
            }
        }
    }

    uint32_t fallColor() const
    {
        switch (mPlan.theme)
        {
        case DungeonTheme::VOLCANO: return 0xFF7A1C;
        case DungeonTheme::SANCTUM: return 0xC8B8FF;
        case DungeonTheme::FUNGAL: return 0xC8F07A;
        case DungeonTheme::CLOCKWORK: return 0xE8A848; // 機械油
        case DungeonTheme::ABYSS: return 0xD0DCFF;     // 落ちつづける星の光
        default: return 0x8AD0F0;
        }
    }

    int lightsNear(int _x, int _z, float _r) const
    {
        int n = 0;
        for (const PointLight& p : mWorld->lights)
        {
            n += (p.pos.x - _x) * (p.pos.x - _x) + (p.pos.z - _z) * (p.pos.z - _z) < _r * _r ? 1 : 0;
        }
        return n;
    }

    void floatingIsle(int _x, int _y, int _z, float _r, uint32_t _h)
    {
        VoxelGrid& g = grid();
        const int r = static_cast<int>(_r) + 1;
        for (int y = -r * 2; y <= 0; ++y)
        {
            const float rr = _r * (1.0f + y / (_r * 2.0f));
            for (int z = -r; z <= r; ++z)
            {
                for (int x = -r; x <= r; ++x)
                {
                    if (std::sqrt(static_cast<float>(x * x + z * z)) + rand01(x, y, z, _h) * 1.4f < rr)
                    {
                        g.set(_x + x, _y + y, _z + z, y == 0 ? mLook.cap[0] : mLook.rock[(y & 3) % 3]);
                    }
                }
            }
        }
        props::crystals(*mWorld, Vec3(_x + 0.5f, _y + 1.0f, _z + 0.5f), _r * 2.0f, 0xFFD87A, 2.4f, 4, _h);
    }

    // ---- 壁の上の植生 ----
    std::vector<Stamp> makeTrees()
    {
        std::vector<Stamp> stamps;
        props::LeafStyle style;
        const bool ice = is(DungeonTheme::ICE), mist = is(DungeonTheme::MIST);
        if (mist) { style.dark = 0x1E5A58; style.mid = 0x2C7E74; style.light = 0x5AC0A4; style.bark = 0x4A5A5C; style.barkDark = 0x34444A; }
        if (ice) { style.dark = 0x3A6A8A; style.mid = 0x5A90AC; style.light = 0x9CC8DC; }
        if (is(DungeonTheme::RUINS)) { style.dark = 0x2C5240; style.mid = 0x3E6E4A; style.light = 0x6A9A5A; }
        for (int i = 0; i < 6; ++i)
        {
            VoxelWorld tmp;
            tmp.grid = VoxelGrid(56, 52, 56);
            tmp.palette = mWorld->palette;
            const uint32_t s = mSeed + 91U + i * 17U;
            props::LeafStyle st = style;
            if (is(DungeonTheme::FOREST) && i == 4) { st.dark = 0xB05A7C; st.mid = 0xE48AAA; st.light = 0xFFC4D8; } // 桜
            if (is(DungeonTheme::FOREST) && i == 5) { st.dark = 0xA8622A; st.mid = 0xDC9A3A; st.light = 0xF6C85A; } // 紅葉
            const float r = 9.0f + (i % 3) * 2.4f, h = 20.0f + (i % 4) * 4.0f;
            if (is(DungeonTheme::DESERT))
            {
                if (i < 4) { props::palm(tmp, Vec3(28, 2, 28), h - 1.0f, r + 1.0f, s); }
                else { props::cactus(tmp, Vec3(28, 2, 28), 12.0f + i * 1.5f, s); }
            }
            else if (is(DungeonTheme::FUNGAL)) // 木のかわりに大きなきのこ
            {
                const uint32_t caps[6] = {0xE85AA8, 0xFF8A3C, 0xB04AC8, 0xE85AA8, 0xD8485A, 0xFF8A3C};
                props::mushroom(tmp, Vec3(28, 2, 28), h * 0.86f, r + 2.0f, caps[i], 0.55f, s);
                props::mushroom(tmp, Vec3(35, 2, 32), h * 0.42f, r * 0.5f, caps[(i + 1) % 6], 0.9f, s + 5);
            }
            else if (is(DungeonTheme::ABYSS)) { props::deadTree(tmp, Vec3(28, 2, 28), h + 3.0f, 0x3A3A60, 0xFFF0C0, s); }
            else if (ice || (is(DungeonTheme::FOREST) && i == 3)) { props::pine(tmp, Vec3(28, 2, 28), h + 6.0f, r * 0.85f, s, st, ice); }
            else { props::tree(tmp, Vec3(28, 2, 28), h, r, s, st); }
            mWorld->palette = tmp.palette;
            Stamp stamp;
            for (int y = 0; y < tmp.grid.h(); ++y)
            {
                for (int z = 0; z < tmp.grid.d(); ++z)
                {
                    for (int x = 0; x < tmp.grid.w(); ++x)
                    {
                        const Mat m = tmp.grid.raw(x, y, z);
                        if (m != 0)
                        {
                            stamp.voxels.push_back({static_cast<int16_t>(x - 28), static_cast<int16_t>(y - 2), static_cast<int16_t>(z - 28), m});
                            stamp.height = std::max(stamp.height, y - 1);
                        }
                    }
                }
            }
            stamps.push_back(std::move(stamp));
        }
        return stamps;
    }

    void decorateTops()
    {
        VoxelGrid& g = grid();
        const DungeonTheme theme = mPlan.theme;
        const bool trees = theme != DungeonTheme::VOLCANO && theme != DungeonTheme::SANCTUM && theme != DungeonTheme::CLOCKWORK;
        const std::vector<Stamp> stamps = trees ? makeTrees() : std::vector<Stamp>();
        const float density = theme == DungeonTheme::FOREST ? 0.86f : theme == DungeonTheme::RUINS ? 0.30f : theme == DungeonTheme::FUNGAL ? 0.66f : 0.42f;
        const int step = 15;
        for (int z = 10; z < SIZE - 10; z += step)
        {
            for (int x = 10; x < SIZE - 10; x += step)
            {
                const uint32_t h = hash3(x, 3, z, mSeed + 95);
                const int px = std::min(SIZE - 9, x + static_cast<int>(h % 11)), pz = std::min(SIZE - 9, z + static_cast<int>((h >> 5) % 11));
                const size_t c = col(px, pz);
                if (mWalk[c] || mBasin[c] || mDist[c] > 110 || mDist[c] < 4)
                {
                    continue;
                }
                const int top = mTop[c];
                const float limit = limitAt(px, pz);
                const float roll = static_cast<float>((h >> 12) & 255) / 255.0f;
                if (trees && roll < density && mDist[c] >= 7)
                {
                    const Stamp& s = stamps[(h >> 20) % stamps.size()];
                    if (top + s.height * 0.92f < limit && top + s.height < HEIGHT + 6)
                    {
                        for (const auto& v : s.voxels)
                        {
                            const int vx = px + v.x, vy = top + v.y, vz = pz + v.z;
                            // 床の真上に枝がかぶさって足元が見えなくなるのを避ける
                            if (vx >= 0 && vz >= 0 && vx < SIZE && vz < SIZE && !mWalk[col(vx, vz)] && vy < limitAt(vx, vz) + 6.0f)
                            {
                                g.setIfEmpty(vx, vy, vz, v.m);
                            }
                        }
                        continue;
                    }
                }
                if (top + 8.0f > limit + 4.0f)
                {
                    continue;
                }
                const Vec3 at(px + 0.5f, static_cast<float>(top), pz + 0.5f);
                switch (theme)
                {
                case DungeonTheme::FOREST:
                {
                    props::LeafStyle st;
                    st.blossom = (h & 2) ? 0xFFFFFF : 0;
                    props::bush(*mWorld, at, 3.4f + (h >> 3) % 3, h, st);
                    break;
                }
                case DungeonTheme::MIST:
                    props::mushroom(*mWorld, at, 7.0f + (h >> 3) % 7, 4.0f + (h >> 6) % 4, (h & 4) ? 0x3CC8E8 : 0xA87AFF, 1.5f, h);
                    if (h % 3 == 0 && lightsNear(px, pz, 40.0f) == 0)
                    {
                        mWorld->lights.push_back({at + Vec3(0, 8, 4), (h & 4) ? Vec3(0.6f, 2.4f, 3.2f) : Vec3(2.0f, 1.2f, 3.4f), 54.0f, 0.1f});
                    }
                    break;
                case DungeonTheme::ICE:
                    props::crystals(*mWorld, at, 9.0f + (h >> 3) % 6, 0x6AB8F4, 1.2f, 5, h);
                    break;
                case DungeonTheme::VOLCANO:
                    if (h % 3 == 0) { props::crystals(*mWorld, at, 8.0f + (h >> 3) % 5, 0xFF6A2A, 1.3f, 4, h); }
                    else { props::rock(*mWorld, at, 3.0f + (h >> 3) % 4, 0x4A3A3C, h); }
                    break;
                case DungeonTheme::RUINS:
                    if (h % 4 == 0) { brokenColumn(px, top, pz, h); }
                    else { props::bush(*mWorld, at, 3.0f + (h >> 3) % 2, h, {0x2C5240, 0x3E6E4A, 0x6A9A5A}); }
                    break;
                case DungeonTheme::DESERT:
                    if (h % 5 == 0) { props::obelisk(*mWorld, px, top, pz, 16 + static_cast<int>((h >> 3) % 8), 0xC8A46A, 0x4AE0D0); }
                    else if (h % 5 == 1) { brokenColumn(px, top, pz, h); }
                    else if (h % 5 == 2) { props::cactus(*mWorld, at, 7.0f + (h >> 3) % 5, h); }
                    else { props::rock(*mWorld, at, 3.0f + (h >> 3) % 4, 0xB48A58, h); }
                    break;
                case DungeonTheme::FUNGAL:
                    props::mushroom(*mWorld, at, 5.0f + (h >> 3) % 6, 3.0f + (h >> 6) % 4, (h & 4) ? 0xFFB05A : 0xE85AA8, 1.3f, h);
                    if (h % 3 == 0 && lightsNear(px, pz, 40.0f) == 0)
                    {
                        mWorld->lights.push_back({at + Vec3(0, 8, 4), (h & 4) ? Vec3(3.4f, 1.9f, 0.7f) : Vec3(3.2f, 1.0f, 2.2f), 54.0f, 0.1f});
                    }
                    break;
                case DungeonTheme::CLOCKWORK:
                    if (h % 4 == 0) { props::gear(*mWorld, px, top + 8, pz, 7.0f + (h >> 3) % 3, false, 0xB08038, h >> 5); }
                    else if (h % 4 == 1) { props::gear(*mWorld, px, top, pz, 6.0f + (h >> 3) % 5, true, (h & 64) ? 0x7E8494 : 0xB08038, h >> 5); }
                    else if (h % 4 == 2) { props::crate(*mWorld, px, top, pz, 6 + static_cast<int>((h >> 3) % 3), 0x7A5438); }
                    else // 蒸気のぬける煙突
                    {
                        const int height = 9 + static_cast<int>((h >> 3) % 8);
                        g.limb(at, at + Vec3(0, static_cast<float>(height), 0), 2.0f, 2.0f, [&](int, int y, int) { return (y - top) % 5 == 0 ? mLook.trim : mLook.brick[1]; });
                        mWorld->emitters.push_back({AmbientEmitter::SMOKE, at + Vec3(0, height + 2.0f, 0), Vec3(1.2f, 0.5f, 1.2f), Vec3(0.8f, 0.76f, 0.7f), 3.0f});
                    }
                    break;
                case DungeonTheme::ABYSS:
                    if (h % 3 == 0) { props::crystals(*mWorld, at, 8.0f + (h >> 3) % 5, 0xFFE6A8, 1.8f, 4, h); }
                    else if (h % 3 == 1) { props::rock(*mWorld, at, 3.0f + (h >> 3) % 4, 0x2A2A4C, h); }
                    else { brokenColumn(px, top, pz, h); }
                    break;
                default:
                    if (h % 2 == 0) { props::crystals(*mWorld, at, 9.0f + (h >> 3) % 6, 0xB88AFF, 1.6f, 4, h); }
                    else { brokenColumn(px, top, pz, h); }
                    break;
                }
            }
        }

        // 床のすみの小さな草・花・石（ゲームの邪魔にならない高さだけ）
        const uint32_t tufts[DUNGEON_THEME_COUNT] = {0x6CB048, 0x5E8A46, 0x3CA88C, 0, 0, 0, 0xB49A4E, 0xC4648E, 0, 0};
        const uint32_t petals[4] = {0xFFFFFF, 0xFFC83C, 0xFF8AB4, 0xA890FF};
        const uint32_t tuft = tufts[static_cast<int>(theme)];
        for (int z = 2; z < SIZE - 2; z += 4)
        {
            for (int x = 2; x < SIZE - 2; x += 4)
            {
                const size_t c = col(x, z);
                if (!mWalk[c] || cellAt(x / T, z / T) == STEP || mBridge[z / T][x / T] != 0 || g.get(x, FLOOR - 1, z) == 0)
                {
                    continue;
                }
                const uint32_t h = hash3(x, 4, z, mSeed + 97);
                // 壁際ほど多い
                const bool nearWall = !mWalk[col(std::max(0, x - 5), z)] || !mWalk[col(std::min(SIZE - 1, x + 5), z)] || !mWalk[col(x, std::max(0, z - 5))] || !mWalk[col(x, std::min(SIZE - 1, z + 5))];
                const int chance = nearWall ? 30 : (theme == DungeonTheme::FOREST ? 11 : 2);
                if (static_cast<int>(h % 100) >= chance)
                {
                    continue;
                }
                if (tuft != 0 && (h >> 8) % 4 != 0)
                {
                    props::grassTuft(*mWorld, x, FLOOR, z, tuft, h);
                    if (theme == DungeonTheme::FOREST && (h >> 10) % 3 == 0) { props::flower(*mWorld, x + 2, FLOOR, z + 1, petals[(h >> 14) % 4], h); }
                    if (theme == DungeonTheme::MIST && (h >> 10) % 5 == 0) { props::mushroom(*mWorld, Vec3(x + 0.5f, FLOOR, z + 0.5f), 3.0f, 1.8f, 0x3CC8E8, 1.5f, h); }
                }
                else if (nearWall && theme == DungeonTheme::CLOCKWORK)
                {
                    if (h % 3 == 0) { props::gear(*mWorld, x, FLOOR, z, 1.6f, true, 0xC8963E, h >> 5); }
                }
                else if (nearWall && theme != DungeonTheme::SANCTUM && theme != DungeonTheme::ABYSS)
                {
                    g.box(x, FLOOR, z, x + static_cast<int>((h >> 9) % 2), FLOOR + static_cast<int>((h >> 11) % 2), z + 1, theme == DungeonTheme::ICE || theme == DungeonTheme::DESERT ? mLook.cap[0] : mLook.rock[(h >> 13) % 3]);
                }
            }
        }
    }

    void brokenColumn(int _x, int _y, int _z, uint32_t _h)
    {
        VoxelGrid& g = grid();
        const int height = 9 + static_cast<int>((_h >> 3) % 12);
        for (int y = 0; y < height; ++y)
        {
            for (int z = -3; z <= 3; ++z)
            {
                for (int x = -3; x <= 3; ++x)
                {
                    const float d = std::sqrt(static_cast<float>(x * x + z * z));
                    const bool base = y < 2;
                    if (d < (base ? 3.8f : 2.7f) && y < height - static_cast<int>(rand01(x, 0, z, _h) * 4.0f))
                    {
                        g.setIfEmpty(_x + x, _y + y, _z + z, base ? mLook.trim : mLook.brick[(y / 4) % 3]);
                    }
                }
            }
        }
    }
};
} // namespace

namespace dungeon3d
{
DungeonTheme themeForRealm(REALM_TYPE _realm)
{
    static_assert(static_cast<int>(REALM_TYPE_NUMBER) == DUNGEON_THEME_COUNT, "土地の種別と地形の並びをそろえる");
    return static_cast<DungeonTheme>(std::clamp(static_cast<int>(_realm), 0, DUNGEON_THEME_COUNT - 1));
}

const char* themeName(DungeonTheme _theme)
{
    switch (_theme)
    {
    case DungeonTheme::FOREST: return "木もれ日の森";
    case DungeonTheme::RUINS: return "月影の遺跡";
    case DungeonTheme::MIST: return "霧灯りの湿原";
    case DungeonTheme::VOLCANO: return "炎の炉心";
    case DungeonTheme::ICE: return "氷晶の回廊";
    case DungeonTheme::DESERT: return "砂に眠る都";
    case DungeonTheme::FUNGAL: return "胞子の谷";
    case DungeonTheme::CLOCKWORK: return "止まった大時計";
    case DungeonTheme::ABYSS: return "夜の底";
    default: return "星の聖域";
    }
}

Atmosphere themeAtmosphere(DungeonTheme _theme)
{
    Atmosphere a;
    a.sunDir = Vec3(-0.50f, 0.78f, 0.40f);
    switch (_theme)
    {
    case DungeonTheme::FOREST:
        a.sunDir = Vec3(-0.60f, 0.66f, 0.36f); a.sunColor = Vec3(2.7f, 2.1f, 1.25f); a.ambient = Vec3(0.085f, 0.130f, 0.190f);
        a.skyTop = Vec3(0.30f, 0.55f, 0.95f); a.skyBottom = Vec3(0.10f, 0.17f, 0.17f); a.skyKind = 0;
        a.fogColor = Vec3(0.05f, 0.09f, 0.08f); a.fogDensity = 0.0020f; a.fogHeight = 30.0f; a.shafts = 0.22f; a.exposure = 0.84f;
        a.saturation = 1.0f; a.contrast = 1.10f;
        break;
    case DungeonTheme::RUINS:
        a.sunColor = Vec3(0.42f, 0.55f, 0.95f); a.ambient = Vec3(0.050f, 0.065f, 0.115f);
        a.skyTop = Vec3(0.06f, 0.09f, 0.20f); a.skyBottom = Vec3(0.012f, 0.018f, 0.035f);
        a.fogColor = Vec3(0.010f, 0.015f, 0.030f); a.fogDensity = 0.0024f; a.shafts = 0.9f; a.exposure = 1.18f;
        break;
    case DungeonTheme::MIST:
        a.sunColor = Vec3(0.22f, 0.55f, 0.62f); a.ambient = Vec3(0.035f, 0.080f, 0.100f);
        a.skyTop = Vec3(0.05f, 0.16f, 0.20f); a.skyBottom = Vec3(0.012f, 0.040f, 0.050f);
        a.fogColor = Vec3(0.012f, 0.040f, 0.046f); a.fogDensity = 0.0046f; a.fogHeight = 22.0f; a.shafts = 1.0f; a.exposure = 1.22f; a.bloom = 1.25f;
        break;
    case DungeonTheme::VOLCANO:
        a.sunColor = Vec3(0.34f, 0.27f, 0.40f); a.ambient = Vec3(0.050f, 0.046f, 0.080f);
        a.skyTop = Vec3(0.20f, 0.07f, 0.05f); a.skyBottom = Vec3(0.05f, 0.014f, 0.010f);
        a.fogColor = Vec3(0.040f, 0.013f, 0.008f); a.fogDensity = 0.0026f; a.shafts = 0.6f; a.exposure = 1.10f; a.bloom = 1.15f;
        break;
    case DungeonTheme::ICE:
        a.sunColor = Vec3(0.48f, 0.72f, 1.15f); a.ambient = Vec3(0.045f, 0.075f, 0.145f);
        a.skyTop = Vec3(0.25f, 0.45f, 0.80f); a.skyBottom = Vec3(0.04f, 0.08f, 0.15f);
        a.fogColor = Vec3(0.025f, 0.045f, 0.085f); a.fogDensity = 0.0022f; a.shafts = 0.5f; a.exposure = 0.86f; a.contrast = 1.14f; a.bloom = 0.85f;
        break;
    case DungeonTheme::DESERT:
        a.sunDir = Vec3(-0.70f, 0.52f, 0.34f); a.sunColor = Vec3(2.1f, 1.50f, 0.92f); a.ambient = Vec3(0.090f, 0.105f, 0.200f);
        a.skyTop = Vec3(0.28f, 0.42f, 0.72f); a.skyBottom = Vec3(0.36f, 0.19f, 0.10f);
        a.fogColor = Vec3(0.150f, 0.085f, 0.040f); a.fogDensity = 0.0024f; a.fogHeight = 26.0f; a.shafts = 0.35f; a.exposure = 0.80f; a.contrast = 1.12f; a.bloom = 0.9f;
        break;
    case DungeonTheme::FUNGAL:
        a.sunColor = Vec3(0.62f, 0.44f, 0.52f); a.ambient = Vec3(0.075f, 0.055f, 0.100f);
        a.skyTop = Vec3(0.16f, 0.07f, 0.18f); a.skyBottom = Vec3(0.050f, 0.026f, 0.030f);
        a.fogColor = Vec3(0.045f, 0.022f, 0.036f); a.fogDensity = 0.0036f; a.fogHeight = 24.0f; a.shafts = 0.9f; a.exposure = 1.12f; a.bloom = 1.15f;
        break;
    case DungeonTheme::CLOCKWORK:
        a.sunColor = Vec3(0.62f, 0.60f, 0.66f); a.ambient = Vec3(0.060f, 0.062f, 0.090f);
        a.skyTop = Vec3(0.12f, 0.20f, 0.26f); a.skyBottom = Vec3(0.040f, 0.030f, 0.022f);
        a.fogColor = Vec3(0.026f, 0.020f, 0.016f); a.fogDensity = 0.0022f; a.shafts = 1.0f; a.exposure = 1.12f; a.contrast = 1.08f;
        break;
    case DungeonTheme::ABYSS:
        a.sunColor = Vec3(0.40f, 0.46f, 0.78f); a.ambient = Vec3(0.040f, 0.044f, 0.090f);
        a.skyTop = Vec3(0.04f, 0.05f, 0.16f); a.skyBottom = Vec3(0.004f, 0.004f, 0.014f); a.skyKind = 3;
        a.fogColor = Vec3(0.006f, 0.006f, 0.018f); a.fogDensity = 0.0024f; a.shafts = 0.7f; a.exposure = 1.16f; a.bloom = 1.2f; a.contrast = 1.10f;
        break;
    default:
        a.sunColor = Vec3(0.44f, 0.42f, 0.80f); a.ambient = Vec3(0.050f, 0.050f, 0.110f);
        a.skyTop = Vec3(0.14f, 0.10f, 0.32f); a.skyBottom = Vec3(0.014f, 0.013f, 0.045f); a.skyKind = 3;
        a.fogColor = Vec3(0.016f, 0.013f, 0.040f); a.fogDensity = 0.0020f; a.shafts = 0.8f; a.exposure = 0.98f; a.bloom = 0.9f; a.contrast = 1.08f;
        break;
    }
    return a;
}

std::shared_ptr<VoxelWorld> build(const DungeonPlan& _plan)
{
    auto world = Builder(_plan).run();
    switch (_plan.theme)
    {
    case DungeonTheme::MIST: world->waterTint = Vec3(0.10f, 0.62f, 0.60f); break;
    case DungeonTheme::ICE: world->waterTint = Vec3(0.22f, 0.60f, 0.86f); break;
    case DungeonTheme::RUINS: world->waterTint = Vec3(0.14f, 0.42f, 0.58f); break;
    case DungeonTheme::SANCTUM: world->waterTint = Vec3(0.26f, 0.22f, 0.62f); break;
    case DungeonTheme::DESERT: world->waterTint = Vec3(0.08f, 0.66f, 0.62f); break;
    case DungeonTheme::FUNGAL: world->waterTint = Vec3(0.44f, 0.56f, 0.16f); break;
    case DungeonTheme::CLOCKWORK: world->waterTint = Vec3(0.58f, 0.32f, 0.08f); break;
    case DungeonTheme::ABYSS: world->waterTint = Vec3(0.12f, 0.12f, 0.34f); break;
    default: world->waterTint = Vec3(0.16f, 0.58f, 0.62f); break;
    }
    return world;
}

void applyMood(Atmosphere& _air, NIGHT_MOOD _mood)
{
    switch (_mood)
    {
    case MOOD_FOG:
        _air.fogColor = _air.fogColor * 0.4f + Vec3(0.085f, 0.105f, 0.120f);
        _air.fogDensity = std::max(_air.fogDensity * 3.0f, 0.0085f); _air.fogHeight = 34.0f;
        _air.sunColor = _air.sunColor * 0.45f; _air.saturation *= 0.72f; _air.shafts *= 0.4f;
        break;
    case MOOD_REST:
        _air.tint = Vec3(1.08f, 1.01f, 0.92f); _air.exposure *= 1.12f; _air.bloom *= 1.25f;
        break;
    case MOOD_TREASURE:
        _air.tint = Vec3(1.09f, 1.02f, 0.86f); _air.bloom *= 1.15f;
        break;
    case MOOD_SLUMBER:
        _air.tint = Vec3(0.86f, 0.92f, 1.14f); _air.saturation *= 0.84f; _air.exposure *= 0.94f;
        break;
    case MOOD_STARFALL:
        _air.tint = Vec3(0.94f, 0.96f, 1.12f); _air.bloom *= 1.4f; _air.exposure *= 1.06f;
        break;
    case MOOD_HASTE:
        _air.tint = Vec3(1.12f, 0.88f, 0.86f); _air.exposure *= 0.90f; _air.contrast *= 1.06f;
        break;
    case MOOD_TWISTED:
        _air.tint = Vec3(1.05f, 0.88f, 1.14f); _air.saturation *= 1.12f;
        break;
    case MOOD_VOICES:
        _air.tint = Vec3(0.90f, 1.07f, 1.00f); _air.saturation *= 0.90f;
        break;
    default:
        break;
    }
}
} // namespace dungeon3d
