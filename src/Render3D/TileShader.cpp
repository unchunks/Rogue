#include "Render3D/TileShader.h"

#include "Render3D/TileBaker.h"

namespace
{
constexpr int N = DungeonPlan::TILES;
constexpr int W = dungeon3d::TILE * N;      // 地形の一辺（ボクセル）
constexpr int ROWS = W * 2;
constexpr int MEAN = 32;                    // 平均をとる区画の数（2の累乗）
constexpr int MEAN_LEVEL = 5;               // 1画素まで縮めたミップマップの段
constexpr int FIRST_UNIT = 7;               // 0〜6 は3D表示が使い続ける

/// @brief 1階ぶんを描くあいだだけ使うテクスチャと描き込み先
class Workspace
{
public:
    Workspace() = default;
    ~Workspace()
    {
        gl::BindFramebuffer(GL_FRAMEBUFFER, 0);
        gl::DeleteFramebuffers(static_cast<GLsizei>(mFbos.size()), mFbos.data());
        gl::DeleteTextures(static_cast<GLsizei>(mTextures.size()), mTextures.data());
    }
    Workspace(const Workspace&) = delete;
    Workspace& operator=(const Workspace&) = delete;

    GLuint image(int _w, int _h, GLint _internal, GLenum _format, GLenum _type, const void* _data)
    {
        const GLuint tex = make(GL_TEXTURE_2D);
        gl::TexImage2D(GL_TEXTURE_2D, 0, _internal, _w, _h, 0, _format, _type, _data);
        setFilter(GL_TEXTURE_2D, GL_NEAREST);
        return tex;
    }
    GLuint volume(const VoxelGrid& _grid)
    {
        const GLuint tex = make(GL_TEXTURE_3D);
        gl::TexImage3D(GL_TEXTURE_3D, 0, GL_R8UI, _grid.w(), _grid.d(), _grid.h(), 0, GL_RED_INTEGER, GL_UNSIGNED_BYTE, _grid.data().data());
        setFilter(GL_TEXTURE_3D, GL_NEAREST);
        return tex;
    }
    /// @brief _colors へ描くように切り替える
    bool drawTo(const std::vector<GLuint>& _colors, int _w, int _h)
    {
        GLuint fbo = 0;
        gl::GenFramebuffers(1, &fbo);
        mFbos.push_back(fbo);
        gl::BindFramebuffer(GL_FRAMEBUFFER, fbo);
        std::vector<GLenum> slots;
        for (const GLuint tex : _colors)
        {
            slots.push_back(GL_COLOR_ATTACHMENT0 + static_cast<GLenum>(slots.size()));
            gl::FramebufferTexture2D(GL_FRAMEBUFFER, slots.back(), GL_TEXTURE_2D, tex, 0);
        }
        gl::DrawBuffers(static_cast<GLsizei>(slots.size()), slots.data());
        gl::Viewport(0, 0, _w, _h);
        return gl::CheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    }

private:
    std::vector<GLuint> mTextures;
    std::vector<GLuint> mFbos;

    GLuint make(GLenum _target)
    {
        GLuint tex = 0;
        gl::GenTextures(1, &tex);
        mTextures.push_back(tex);
        gl::ActiveTexture(GL_TEXTURE0 + FIRST_UNIT);
        gl::BindTexture(_target, tex);
        return tex;
    }
};

struct Input
{
    const char* name;
    GLenum target;
    GLuint texture;
};

void use(Program& _program, const std::vector<Input>& _inputs)
{
    gl::UseProgram(_program.id);
    int unit = FIRST_UNIT;
    for (const Input& input : _inputs)
    {
        gl::ActiveTexture(GL_TEXTURE0 + unit);
        gl::BindTexture(input.target, input.texture);
        _program.i(input.name, unit++);
    }
}
} // namespace

void TileShader::start()
{
    const std::string vert = "#version 330 core\n";
    const auto define = [](const char* _name, int _value) { return "#define " + std::string(_name) + " " + std::to_string(_value) + "\n"; };
    const std::string frag = vert + define("TILE", dungeon3d::TILE) + define("SPAN", W) + define("GROUND", static_cast<int>(dungeon3d::FLOOR_Y)) +
        define("VOXEL_PX", TileSheet::VOXEL_PX) + "#define CELL_FLOOR " + std::to_string(CELL_TYPE::FLOOR) + "u\n#define CELL_STEP " + std::to_string(CELL_TYPE::STEP) + "u\n";
    mLight.start("fullscreen.vert", "tile_light.frag", vert, frag);
    mMean.start("fullscreen.vert", "tile_mean.frag", vert, frag);
    mPaint.start("fullscreen.vert", "tile_paint.frag", vert, frag);
    gl::GenVertexArrays(1, &mVao);
}

bool TileShader::paint(const DungeonPlan& _plan, const VoxelWorld& _world, GLuint _texture)
{
    if (_texture == 0 || !mLight.finish() || !mMean.finish() || !mPaint.finish())
    {
        return false;
    }
    const TileLighting lighting(_plan, _world);
    const Atmosphere& air = _world.atmosphere;
    const bool wet = _world.water.size() == static_cast<size_t>(W) * W;

    // ---- 入力 ----
    std::vector<float> palette(256 * 3 * 4);
    for (int i = 0; i < 256; ++i)
    {
        const VoxelMaterial& m = _world.palette.get(i);
        const Vec3 c = srgbToLinear(m.rgb), look = Vec3(static_cast<float>(m.rgb >> 16 & 255), static_cast<float>(m.rgb >> 8 & 255), static_cast<float>(m.rgb & 255)) / 255.0f;
        const float rows[3][4] = {{c.x, c.y, c.z, m.emissive}, {m.grain, static_cast<float>(m.kind), m.reflect, 0.0f}, {look.x, look.y, look.z, 0.0f}};
        for (int r = 0; r < 3; ++r)
        {
            std::copy(rows[r], rows[r] + 4, palette.begin() + (r * 256 + i) * 4);
        }
    }
    size_t reach = 1;
    for (const auto& tile : lighting.lights)
    {
        reach = std::max(reach, tile.size());
    }
    std::vector<uint16_t> lit(reach * N * N, 0);
    for (size_t i = 0; i < lighting.lights.size(); ++i)
    {
        for (size_t k = 0; k < lighting.lights[i].size(); ++k)
        {
            lit[i * reach + k] = static_cast<uint16_t>(lighting.lights[i][k] + 1);
        }
    }
    std::vector<float> lamps(std::max<size_t>(1, _world.lights.size()) * 8, 0.0f);
    for (size_t i = 0; i < _world.lights.size(); ++i)
    {
        const PointLight& l = _world.lights[i];
        const float row[8] = {l.pos.x, l.pos.y, l.pos.z, l.radius, l.color.x, l.color.y, l.color.z, 0.0f};
        std::copy(row, row + 8, lamps.begin() + static_cast<std::ptrdiff_t>(i) * 8);
    }

    Workspace work;
    gl::PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    const uint8_t dry = 0;
    const GLuint texVox = work.volume(_world.grid);
    const GLuint texWater = work.image(wet ? W : 1, wet ? W : 1, GL_R8UI, GL_RED_INTEGER, GL_UNSIGNED_BYTE, wet ? _world.water.data() : &dry);
    const GLuint texCell = work.image(N, N, GL_R8UI, GL_RED_INTEGER, GL_UNSIGNED_BYTE, _plan.cell.data());
    const GLuint texNear = work.image(static_cast<int>(reach) * N, N, GL_R16UI, GL_RED_INTEGER, GL_UNSIGNED_SHORT, lit.data());
    const GLuint texLamp = work.image(2, static_cast<int>(lamps.size() / 8), GL_RGBA32F, GL_RGBA, GL_FLOAT, lamps.data());
    const GLuint texPal = work.image(256, 3, GL_RGBA32F, GL_RGBA, GL_FLOAT, palette.data());
    const GLuint texLit = work.image(W, ROWS, GL_RGBA16F, GL_RGBA, GL_HALF_FLOAT, nullptr);
    const GLuint texGlow = work.image(W, ROWS, GL_RGBA16F, GL_RGBA, GL_HALF_FLOAT, nullptr);
    const GLuint texSeen = work.image(W, ROWS, GL_RGBA16UI, GL_RGBA_INTEGER, GL_UNSIGNED_SHORT, nullptr);
    const GLuint texMean = work.image(MEAN, MEAN, GL_RGBA16F, GL_RGBA, GL_HALF_FLOAT, nullptr);

    gl::Disable(GL_BLEND);
    gl::Disable(GL_DEPTH_TEST);
    gl::Disable(GL_CULL_FACE);
    gl::BindVertexArray(mVao);

    // ---- 見えている面を照らす ----
    if (!work.drawTo({texLit, texGlow, texSeen}, W, ROWS))
    {
        return false;
    }
    use(mLight, {{"uVox", GL_TEXTURE_3D, texVox}, {"uWater", GL_TEXTURE_2D, texWater}, {"uCell", GL_TEXTURE_2D, texCell},
                 {"uNear", GL_TEXTURE_2D, texNear}, {"uLightData", GL_TEXTURE_2D, texLamp}, {"uPal", GL_TEXTURE_2D, texPal}});
    mLight.i("uNearMax", static_cast<int>(reach));
    mLight.i("uHeight", _world.grid.h());
    mLight.i("uWaterY", wet ? static_cast<int>(_world.waterLevel) : -1);
    gl::Uniform1ui(mLight.loc("uSeed"), _plan.seed);
    mLight.v3("uFloorColor", lighting.floorColor);
    mLight.v3("uSunDir", air.sunDir);
    mLight.v3("uSunColor", air.sunColor);
    mLight.v3("uAmbient", air.ambient);
    mLight.v3("uSkyTop", air.skyTop);
    mLight.v3("uWaterTint", _world.waterTint);
    gl::DrawArrays(GL_TRIANGLES, 0, 3);

    // ---- 床の明るさの平均 ----
    if (!work.drawTo({texMean}, MEAN, MEAN))
    {
        return false;
    }
    use(mMean, {{"uLit", GL_TEXTURE_2D, texLit}, {"uSeen", GL_TEXTURE_2D, texSeen}, {"uCell", GL_TEXTURE_2D, texCell}});
    gl::Uniform2i(mMean.loc("uBlock"), W / MEAN, ROWS / MEAN);
    gl::DrawArrays(GL_TRIANGLES, 0, 3);
    gl::ActiveTexture(GL_TEXTURE0 + FIRST_UNIT);
    gl::BindTexture(GL_TEXTURE_2D, texMean);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_NEAREST);
    gl::GenerateMipmap(GL_TEXTURE_2D);

    // ---- 仕上げ ----
    if (!work.drawTo({_texture}, TileSheet::SIZE, TileSheet::SIZE))
    {
        return false;
    }
    use(mPaint, {{"uLit", GL_TEXTURE_2D, texLit}, {"uGlow", GL_TEXTURE_2D, texGlow}, {"uSeen", GL_TEXTURE_2D, texSeen},
                 {"uCell", GL_TEXTURE_2D, texCell}, {"uPal", GL_TEXTURE_2D, texPal}, {"uMean", GL_TEXTURE_2D, texMean}});
    mPaint.i("uMeanLevel", MEAN_LEVEL);
    mPaint.f("uExposure", air.exposure);
    mPaint.f("uFloorLight", TileLighting::FLOOR);
    mPaint.f("uRawLight", TileLighting::RAW);
    mPaint.v3("uTint", air.tint);
    gl::DrawArrays(GL_TRIANGLES, 0, 3);
    return gl::GetError() == GL_NO_ERROR;
}
