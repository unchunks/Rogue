#include "Render3D/Renderer3D.h"

#include <cstring>
#include <fstream>
#include <sstream>
#include <unordered_map>

#include <SDL_image.h>

#include "Functions/Util.h"
#include "GenerateDungeon/Const.h"
#include "Render3D/GL.h"
#include "Render3D/WorldMesher.h"

namespace
{
constexpr int MAX_DYN_LIGHTS = 32;          // UBOの先頭が動く光源、その後ろが固定光源
constexpr int MAX_STATIC_LIGHTS = 223;      // 255 は「なし」の印
constexpr int LIGHTS_PER_TILE = 8;
constexpr int BLOOM_LEVELS = 6;
constexpr int QUERY_COUNT = 4;

// テクスチャユニットの割り当て。0〜6 は全パス共通
enum Unit { U_VOX, U_COARSE, U_ALB, U_GI, U_PAL, U_TILES, U_EMI, U_A, U_B, U_C, U_D, U_E };

struct Program
{
    GLuint id = 0;
    std::unordered_map<std::string, GLint> cache;

    GLint loc(const char* _name)
    {
        const auto it = cache.find(_name);
        if (it != cache.end())
        {
            return it->second;
        }
        const GLint l = gl::GetUniformLocation(id, _name);
        cache.emplace(_name, l);
        return l;
    }
    void i(const char* _n, int _v) { gl::Uniform1i(loc(_n), _v); }
    void f(const char* _n, float _v) { gl::Uniform1f(loc(_n), _v); }
    void v2(const char* _n, float _x, float _y) { gl::Uniform2f(loc(_n), _x, _y); }
    void v3(const char* _n, const Vec3& _v) { gl::Uniform3f(loc(_n), _v.x, _v.y, _v.z); }
    void v4(const char* _n, const Vec3& _v, float _w) { gl::Uniform4f(loc(_n), _v.x, _v.y, _v.z, _w); }
    void m4(const char* _n, const Mat4& _m) { gl::UniformMatrix4fv(loc(_n), 1, GL_FALSE, _m.m); }
};

struct Target
{
    GLuint tex = 0;
    GLuint fbo = 0;
    int w = 0;
    int h = 0;
};

struct VoxelBox
{
    int x0, y0, z0, x1, y1, z1;
};

std::string readText(const std::string& _path)
{
    std::ifstream in(_path, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

GLuint compileStage(GLenum _type, const std::string& _source, const std::string& _name)
{
    const GLuint id = gl::CreateShader(_type);
    const char* text = _source.c_str();
    gl::ShaderSource(id, 1, &text, nullptr);
    gl::CompileShader(id);
    GLint ok = 0;
    gl::GetShaderiv(id, GL_COMPILE_STATUS, &ok);
    if (!ok)
    {
        char log[4096] = {};
        gl::GetShaderInfoLog(id, sizeof(log), nullptr, log);
        SDL_Log("Shader compile error (%s): %s", _name.c_str(), log);
        gl::DeleteShader(id);
        return 0;
    }
    return id;
}

void setFilter(GLenum _target, GLint _filter)
{
    gl::TexParameteri(_target, GL_TEXTURE_MIN_FILTER, _filter);
    gl::TexParameteri(_target, GL_TEXTURE_MAG_FILTER, _filter);
    gl::TexParameteri(_target, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl::TexParameteri(_target, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    if (_target == GL_TEXTURE_3D)
    {
        gl::TexParameteri(_target, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    }
}

/// @brief 箱がビュー行列の視錐台に少しでも入っているか
bool boxVisible(const Mat4& _vp, const Vec3& _lo, const Vec3& _hi)
{
    int out[6] = {};
    for (int i = 0; i < 8; ++i)
    {
        const Vec3 p((i & 1) ? _hi.x : _lo.x, (i & 2) ? _hi.y : _lo.y, (i & 4) ? _hi.z : _lo.z);
        const Vec3 c = _vp.point(p);
        const float w = _vp.w(p);
        out[0] += c.x < -w; out[1] += c.x > w;
        out[2] += c.y < -w; out[3] += c.y > w;
        out[4] += c.z < -w; out[5] += c.z > w;
    }
    for (const int o : out)
    {
        if (o == 8)
        {
            return false;
        }
    }
    return true;
}

float maxComponent(const Vec3& _v)
{
    return std::max(_v.x, std::max(_v.y, _v.z));
}
} // namespace

struct Renderer3D::Impl
{
    SDL_GLContext context = nullptr;
    std::string common;
    std::string sky;

    Program world, model, xray, particle, glow, light, gi, fog, fogMix, water, down, up, dof, post, final;

    GLuint emptyVao = 0;
    GLuint quadIbo = 0;
    int quadCapacity = 0;
    GLuint worldVao = 0, worldVbo = 0;
    GLuint waterVao = 0, waterVbo = 0;
    int waterVertices = 0;
    GLuint cubeVao = 0, cubeVbo = 0, cubeInstances = 0;
    GLuint lightUbo = 0;
    std::vector<WorldChunk> chunks;

    GLuint texVox = 0, texCoarse = 0, texAlb = 0, texEmi = 0, texPal = 0, texTiles = 0, texUi = 0, texBlack = 0;
    GLuint texGi[2] = {0, 0};
    int giIndex = 0;
    GLuint giFbo = 0;
    int giWarmup = 0;
    int uiW = 0, uiH = 0;

    // CPU側の写し。動く物体の影をここへ書き込んでから差分だけ送る
    int gw = 0, gh = 0, gd = 0;
    std::vector<uint8_t> vox;
    std::vector<uint8_t> coarseStatic;
    std::vector<uint8_t> coarse;
    std::vector<size_t> dynCells;
    std::vector<size_t> dynCoarse;
    std::vector<VoxelBox> dynBoxes;
    uint64_t worldRevision = 0;
    int modelPaletteCount = -1;

    // 画面サイズに依存するもの
    int rw = 0, rh = 0;
    static constexpr int MAX_RINGS = 32;
    GLuint gTex[4] = {};
    GLuint depthTex = 0;
    GLuint gFbo = 0;
    Target scene[2];
    Target fogTarget;
    Target ldr;
    Target shot;
    Target bloom[BLOOM_LEVELS];

    GLuint queries[QUERY_COUNT] = {};
    bool queryUsed[QUERY_COUNT] = {};
    int queryIndex = 0;
    float scaleTimer = 0.0f;

    // ---- シェーダー ----
    bool build(Program& _p, const char* _vert, const char* _frag, bool _useSky = false)
    {
        const std::string head = "#version 330 core\n" + common;
        const std::string vs = head + readText(resource_path((std::string("shaders/") + _vert).c_str()));
        const std::string fs = head + (_useSky ? sky : std::string()) + readText(resource_path((std::string("shaders/") + _frag).c_str()));
        const GLuint v = compileStage(GL_VERTEX_SHADER, vs, _vert);
        const GLuint f = compileStage(GL_FRAGMENT_SHADER, fs, _frag);
        if (v == 0 || f == 0)
        {
            return false;
        }
        _p.id = gl::CreateProgram();
        gl::AttachShader(_p.id, v);
        gl::AttachShader(_p.id, f);
        gl::LinkProgram(_p.id);
        gl::DeleteShader(v);
        gl::DeleteShader(f);
        GLint ok = 0;
        gl::GetProgramiv(_p.id, GL_LINK_STATUS, &ok);
        if (!ok)
        {
            char log[4096] = {};
            gl::GetProgramInfoLog(_p.id, sizeof(log), nullptr, log);
            SDL_Log("Shader link error (%s + %s): %s", _vert, _frag, log);
            return false;
        }
        const GLuint block = gl::GetUniformBlockIndex(_p.id, "Lights");
        if (block != GL_INVALID_INDEX)
        {
            gl::UniformBlockBinding(_p.id, block, 0);
        }
        gl::UseProgram(_p.id);
        _p.i("uVox", U_VOX); _p.i("uCoarse", U_COARSE); _p.i("uAlb", U_ALB); _p.i("uGI", U_GI);
        _p.i("uPal", U_PAL); _p.i("uTileLights", U_TILES); _p.i("uEmi", U_EMI);
        return true;
    }

    bool loadShaders()
    {
        common = readText(resource_path("shaders/common.glsl"));
        sky = readText(resource_path("shaders/sky.glsl"));
        if (common.empty() || sky.empty())
        {
            SDL_Log("Shader files are missing: %s", resource_path("shaders/").c_str());
            return false;
        }
        return build(world, "world.vert", "world.frag") && build(model, "model.vert", "model.frag") && build(xray, "model.vert", "xray.frag") &&
               build(particle, "particle.vert", "particle.frag") && build(glow, "particle.vert", "glow.frag") &&
               build(light, "fullscreen.vert", "light.frag", true) && build(gi, "fullscreen.vert", "gi.frag") &&
               build(fog, "fullscreen.vert", "fog.frag") && build(fogMix, "fullscreen.vert", "fogmix.frag") &&
               build(water, "water.vert", "water.frag", true) && build(down, "fullscreen.vert", "down.frag") &&
               build(up, "fullscreen.vert", "up.frag") && build(dof, "fullscreen.vert", "dof.frag") &&
               build(post, "fullscreen.vert", "post.frag") && build(final, "fullscreen.vert", "final.frag");
    }

    // ---- 小物 ----
    static void bindTex(int _unit, GLenum _target, GLuint _tex)
    {
        gl::ActiveTexture(GL_TEXTURE0 + _unit);
        gl::BindTexture(_target, _tex);
    }

    static void createTarget(Target& _t, int _w, int _h, GLint _internal, GLenum _format, GLenum _type)
    {
        if (_t.tex == 0)
        {
            gl::GenTextures(1, &_t.tex);
            gl::GenFramebuffers(1, &_t.fbo);
        }
        _t.w = std::max(1, _w);
        _t.h = std::max(1, _h);
        bindTex(U_A, GL_TEXTURE_2D, _t.tex);
        gl::TexImage2D(GL_TEXTURE_2D, 0, _internal, _t.w, _t.h, 0, _format, _type, nullptr);
        setFilter(GL_TEXTURE_2D, GL_LINEAR);
        gl::BindFramebuffer(GL_FRAMEBUFFER, _t.fbo);
        gl::FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, _t.tex, 0);
    }

    void bindTarget(const Target& _t)
    {
        gl::BindFramebuffer(GL_FRAMEBUFFER, _t.fbo);
        gl::Viewport(0, 0, _t.w, _t.h);
    }

    void fullscreen()
    {
        gl::BindVertexArray(emptyVao);
        gl::DrawArrays(GL_TRIANGLES, 0, 3);
    }

    void ensureQuads(int _count)
    {
        if (_count <= quadCapacity)
        {
            return;
        }
        quadCapacity = _count + _count / 4 + 1024;
        std::vector<uint32_t> idx(static_cast<size_t>(quadCapacity) * 6);
        for (int q = 0; q < quadCapacity; ++q)
        {
            const uint32_t b = static_cast<uint32_t>(q) * 4;
            const uint32_t v[6] = {b, b + 1, b + 2, b, b + 2, b + 3};
            std::copy(v, v + 6, idx.begin() + static_cast<size_t>(q) * 6);
        }
        gl::BindVertexArray(0);
        gl::BindBuffer(GL_ELEMENT_ARRAY_BUFFER, quadIbo);
        gl::BufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(idx.size() * sizeof(uint32_t)), idx.data(), GL_STATIC_DRAW);
    }

    void setupMeshVao(GLuint _vao, GLuint _vbo)
    {
        gl::BindVertexArray(_vao);
        gl::BindBuffer(GL_ARRAY_BUFFER, _vbo);
        gl::EnableVertexAttribArray(0);
        gl::VertexAttribPointer(0, 3, GL_SHORT, GL_FALSE, sizeof(ModelVertex), nullptr);
        gl::EnableVertexAttribArray(1);
        gl::VertexAttribIPointer(1, 4, GL_UNSIGNED_BYTE, sizeof(ModelVertex), reinterpret_cast<const void*>(6));
        gl::BindBuffer(GL_ELEMENT_ARRAY_BUFFER, quadIbo);
    }

    void createStatic()
    {
        gl::GenVertexArrays(1, &emptyVao);
        gl::GenBuffers(1, &quadIbo);
        ensureQuads(200000);

        gl::GenVertexArrays(1, &worldVao);
        gl::GenBuffers(1, &worldVbo);
        setupMeshVao(worldVao, worldVbo);

        gl::GenVertexArrays(1, &waterVao);
        gl::GenBuffers(1, &waterVbo);
        gl::BindVertexArray(waterVao);
        gl::BindBuffer(GL_ARRAY_BUFFER, waterVbo);
        gl::EnableVertexAttribArray(0);
        gl::VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vec3), nullptr);

        // 単位立方体 + インスタンス属性
        VoxelGrid one(1, 1, 1);
        one.set(0, 0, 0, 1);
        std::vector<ModelVertex> cube;
        meshModelGrid(one, 0, 0, 0, cube);
        gl::GenVertexArrays(1, &cubeVao);
        gl::GenBuffers(1, &cubeVbo);
        gl::GenBuffers(1, &cubeInstances);
        gl::BindBuffer(GL_ARRAY_BUFFER, cubeVbo);
        gl::BufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(cube.size() * sizeof(ModelVertex)), cube.data(), GL_STATIC_DRAW);
        setupMeshVao(cubeVao, cubeVbo);
        gl::BindBuffer(GL_ARRAY_BUFFER, cubeInstances);
        for (int i = 0; i < 3; ++i)
        {
            gl::EnableVertexAttribArray(2 + i);
            gl::VertexAttribPointer(2 + i, 4, GL_FLOAT, GL_FALSE, 48, reinterpret_cast<const void*>(static_cast<uintptr_t>(i) * 16));
            gl::VertexAttribDivisor(2 + i, 1);
        }
        gl::BindVertexArray(0);

        gl::GenBuffers(1, &lightUbo);
        gl::BindBuffer(GL_UNIFORM_BUFFER, lightUbo);
        gl::BufferData(GL_UNIFORM_BUFFER, 512 * 16, nullptr, GL_DYNAMIC_DRAW);
        gl::BindBufferBase(GL_UNIFORM_BUFFER, 0, lightUbo);

        GLuint* ids[] = {&texVox, &texCoarse, &texAlb, &texEmi, &texPal, &texTiles, &texUi, &texBlack, &texGi[0], &texGi[1]};
        for (GLuint* id : ids)
        {
            gl::GenTextures(1, id);
        }
        const uint8_t black[4] = {0, 0, 0, 255};
        bindTex(U_A, GL_TEXTURE_2D, texBlack);
        gl::TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, black);
        setFilter(GL_TEXTURE_2D, GL_LINEAR);
        gl::GenFramebuffers(1, &giFbo);
        gl::GenQueries(QUERY_COUNT, queries);
    }

    void resize(int _w, int _h)
    {
        if (_w == rw && _h == rh)
        {
            return;
        }
        rw = _w;
        rh = _h;
        if (gFbo == 0)
        {
            gl::GenFramebuffers(1, &gFbo);
            gl::GenTextures(4, gTex);
            gl::GenTextures(1, &depthTex);
        }
        gl::BindFramebuffer(GL_FRAMEBUFFER, gFbo);
        GLenum attachments[4];
        for (int i = 0; i < 4; ++i)
        {
            bindTex(U_A, GL_TEXTURE_2D, gTex[i]);
            gl::TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, rw, rh, 0, GL_RGBA, GL_HALF_FLOAT, nullptr);
            setFilter(GL_TEXTURE_2D, GL_NEAREST);
            attachments[i] = GL_COLOR_ATTACHMENT0 + i;
            gl::FramebufferTexture2D(GL_FRAMEBUFFER, attachments[i], GL_TEXTURE_2D, gTex[i], 0);
        }
        bindTex(U_A, GL_TEXTURE_2D, depthTex);
        gl::TexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F, rw, rh, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
        setFilter(GL_TEXTURE_2D, GL_NEAREST);
        gl::FramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthTex, 0);
        gl::DrawBuffers(4, attachments);
        if (gl::CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        {
            SDL_Log("G-buffer is incomplete (%dx%d)", rw, rh);
        }

        createTarget(scene[0], rw, rh, GL_RGBA16F, GL_RGBA, GL_HALF_FLOAT);
        createTarget(scene[1], rw, rh, GL_RGBA16F, GL_RGBA, GL_HALF_FLOAT);
        createTarget(fogTarget, rw / 2, rh / 2, GL_RGBA16F, GL_RGBA, GL_HALF_FLOAT);
        createTarget(ldr, rw, rh, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE);
        for (int i = 0; i < BLOOM_LEVELS; ++i)
        {
            createTarget(bloom[i], rw >> (i + 1), rh >> (i + 1), GL_R11F_G11F_B10F, GL_RGB, GL_HALF_FLOAT);
        }
    }

    // ---- 世界のアップロード ----
    void uploadPalette(const VoxelWorld& _w)
    {
        // 2行で1ページ。0ページ目は世界とモデルで分け合い、残りはモデルだけが使う
        constexpr int ROWS = Palette::MODEL_PAGES * 2;
        std::vector<float> px(256 * ROWS * 4, 0.0f);
        for (int page = 0; page < Palette::MODEL_PAGES; ++page)
        {
            for (int i = 0; i < 256; ++i)
            {
                const bool shared = i >= Palette::MODEL_FIRST && i <= Palette::MODEL_LAST;
                const VoxelMaterial& m = shared ? Palette::Models(page).get(i) : _w.palette.get(i);
                const Vec3 c = srgbToLinear(m.rgb);
                const float a[4] = {c.x, c.y, c.z, m.emissive};
                const float b[4] = {m.gloss, m.reflect, m.grain, static_cast<float>(m.kind)};
                std::copy(a, a + 4, px.begin() + (page * 512 + i) * 4);
                std::copy(b, b + 4, px.begin() + (page * 512 + 256 + i) * 4);
            }
        }
        bindTex(U_PAL, GL_TEXTURE_2D, texPal);
        gl::TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, 256, ROWS, 0, GL_RGBA, GL_FLOAT, px.data());
        setFilter(GL_TEXTURE_2D, GL_NEAREST);
        modelPaletteCount = Palette::ModelCount();
    }

    void uploadWorld(const VoxelWorld& _w)
    {
        gw = _w.grid.w();
        gh = _w.grid.h();
        gd = _w.grid.d();
        vox = _w.grid.data();
        dynCells.clear();
        dynCoarse.clear();
        dynBoxes.clear();
        uploadPalette(_w);

        gl::PixelStorei(GL_UNPACK_ALIGNMENT, 1);
        bindTex(U_VOX, GL_TEXTURE_3D, texVox);
        gl::TexImage3D(GL_TEXTURE_3D, 0, GL_R8UI, gw, gd, gh, 0, GL_RED_INTEGER, GL_UNSIGNED_BYTE, vox.data());
        setFilter(GL_TEXTURE_3D, GL_NEAREST);

        // 4x4x4 ごとの占有・平均色・発光をまとめる
        const int cw = gw / 4, ch = gh / 4, cd = gd / 4;
        const size_t cells = static_cast<size_t>(cw) * ch * cd;
        coarseStatic.assign(cells, 0);
        std::vector<uint8_t> alb(cells * 4, 0);
        std::vector<float> emi(cells * 4, 0.0f);
        std::array<Vec3, 256> linear;
        for (int i = 0; i < 256; ++i)
        {
            linear[i] = srgbToLinear(_w.palette.get(i).rgb);
        }
        const VoxelGrid& g = _w.grid;
        parallelFor(ch, [&](int cy) {
            for (int cz = 0; cz < cd; ++cz)
            {
                for (int cx = 0; cx < cw; ++cx)
                {
                    int filled = 0, any = 0, exposed = 0;
                    Vec3 color, exposedColor, emission;
                    for (int i = 0; i < 64; ++i)
                    {
                        const int x = cx * 4 + (i & 3), y = cy * 4 + ((i >> 2) & 3), z = cz * 4 + (i >> 4);
                        const Mat m = g.raw(x, y, z);
                        if (m == 0)
                        {
                            continue;
                        }
                        ++any;
                        if (m < Palette::CLEAR_FIRST)
                        {
                            ++filled;
                            color += linear[m];
                        }
                        const bool open = !g.get(x, y + 1, z) || !g.get(x + 1, y, z) || !g.get(x - 1, y, z) ||
                                          !g.get(x, y, z + 1) || !g.get(x, y, z - 1);
                        if (open)
                        {
                            ++exposed;
                            exposedColor += linear[m];
                            const float e = _w.palette.get(m).emissive;
                            if (e > 0.0f)
                            {
                                emission += linear[m] * e;
                            }
                        }
                    }
                    const size_t idx = static_cast<size_t>(cy) * cw * cd + static_cast<size_t>(cz) * cw + cx;
                    coarseStatic[idx] = any > 0 ? 1 : 0;
                    if (filled > 0)
                    {
                        const Vec3 c = exposed > 0 ? exposedColor / static_cast<float>(exposed) : color / static_cast<float>(filled);
                        alb[idx * 4] = static_cast<uint8_t>(clamp01(c.x) * 255.0f);
                        alb[idx * 4 + 1] = static_cast<uint8_t>(clamp01(c.y) * 255.0f);
                        alb[idx * 4 + 2] = static_cast<uint8_t>(clamp01(c.z) * 255.0f);
                        alb[idx * 4 + 3] = static_cast<uint8_t>(std::min(255, filled * 4));
                    }
                    const Vec3 e = emission / 16.0f;
                    emi[idx * 4] = e.x;
                    emi[idx * 4 + 1] = e.y;
                    emi[idx * 4 + 2] = e.z;
                }
            }
        });
        coarse = coarseStatic;
        bindTex(U_COARSE, GL_TEXTURE_3D, texCoarse);
        gl::TexImage3D(GL_TEXTURE_3D, 0, GL_R8UI, cw, cd, ch, 0, GL_RED_INTEGER, GL_UNSIGNED_BYTE, coarse.data());
        setFilter(GL_TEXTURE_3D, GL_NEAREST);
        bindTex(U_ALB, GL_TEXTURE_3D, texAlb);
        gl::TexImage3D(GL_TEXTURE_3D, 0, GL_RGBA8, cw, cd, ch, 0, GL_RGBA, GL_UNSIGNED_BYTE, alb.data());
        setFilter(GL_TEXTURE_3D, GL_LINEAR);
        bindTex(U_EMI, GL_TEXTURE_3D, texEmi);
        gl::TexImage3D(GL_TEXTURE_3D, 0, GL_RGBA16F, cw, cd, ch, 0, GL_RGBA, GL_FLOAT, emi.data());
        setFilter(GL_TEXTURE_3D, GL_NEAREST);

        // 間接光は環境光から始めて、最初の数フレームで一気に収束させる
        std::vector<float> init(cells * 4);
        for (size_t i = 0; i < cells; ++i)
        {
            init[i * 4] = _w.atmosphere.ambient.x;
            init[i * 4 + 1] = _w.atmosphere.ambient.y;
            init[i * 4 + 2] = _w.atmosphere.ambient.z;
            init[i * 4 + 3] = 1.0f;
        }
        for (const GLuint tex : texGi)
        {
            bindTex(U_GI, GL_TEXTURE_3D, tex);
            gl::TexImage3D(GL_TEXTURE_3D, 0, GL_RGBA16F, cw, cd, ch, 0, GL_RGBA, GL_FLOAT, init.data());
            setFilter(GL_TEXTURE_3D, GL_LINEAR);
        }
        giWarmup = 48;

        std::vector<ModelVertex> vertices;
        meshWorld(g, vertices, chunks);
        ensureQuads(static_cast<int>(vertices.size() / 4));
        gl::BindBuffer(GL_ARRAY_BUFFER, worldVbo);
        gl::BufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(ModelVertex)), vertices.data(), GL_STATIC_DRAW);

        uploadWater(_w);
        uploadTileLights(_w);
        worldRevision = _w.revision;
    }

    void uploadWater(const VoxelWorld& _w)
    {
        std::vector<Vec3> v;
        if (_w.water.size() == static_cast<size_t>(gw) * gd)
        {
            std::vector<uint8_t> mask = _w.water;
            for (int z = 0; z < gd; ++z)
            {
                for (int x = 0; x < gw;)
                {
                    if (!mask[static_cast<size_t>(z) * gw + x])
                    {
                        ++x;
                        continue;
                    }
                    int w = 1;
                    while (x + w < gw && mask[static_cast<size_t>(z) * gw + x + w])
                    {
                        ++w;
                    }
                    int h = 1;
                    for (; z + h < gd; ++h)
                    {
                        const auto row = mask.begin() + static_cast<std::ptrdiff_t>(z + h) * gw + x;
                        if (std::find(row, row + w, 0) != row + w)
                        {
                            break;
                        }
                    }
                    for (int k = 0; k < h; ++k)
                    {
                        std::fill_n(mask.begin() + static_cast<std::ptrdiff_t>(z + k) * gw + x, w, static_cast<uint8_t>(0));
                    }
                    const float y = _w.waterLevel;
                    const Vec3 a(static_cast<float>(x), y, static_cast<float>(z)), b(static_cast<float>(x + w), y, static_cast<float>(z));
                    const Vec3 c(static_cast<float>(x + w), y, static_cast<float>(z + h)), d(static_cast<float>(x), y, static_cast<float>(z + h));
                    const Vec3 quad[6] = {a, c, b, a, d, c};
                    v.insert(v.end(), quad, quad + 6);
                    x += w;
                }
            }
        }
        waterVertices = static_cast<int>(v.size());
        gl::BindBuffer(GL_ARRAY_BUFFER, waterVbo);
        gl::BufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(v.size() * sizeof(Vec3)), v.data(), GL_STATIC_DRAW);
    }

    /// @brief 固定光源を16ボクセル四方のタイルごとに、影響の大きい順で8個まで登録する
    void uploadTileLights(const VoxelWorld& _w)
    {
        const int tx = std::max(1, gw / 16), tz = std::max(1, gd / 16);
        std::vector<uint8_t> tiles(static_cast<size_t>(tx) * LIGHTS_PER_TILE * tz, 255);
        const int count = std::min(static_cast<int>(_w.lights.size()), MAX_STATIC_LIGHTS);
        if (static_cast<int>(_w.lights.size()) > MAX_STATIC_LIGHTS)
        {
            SDL_Log("Too many static lights: %d", static_cast<int>(_w.lights.size()));
        }
        std::vector<std::pair<float, int>> found;
        for (int z = 0; z < tz; ++z)
        {
            for (int x = 0; x < tx; ++x)
            {
                found.clear();
                for (int i = 0; i < count; ++i)
                {
                    const PointLight& l = _w.lights[i];
                    const float dx = std::max(0.0f, std::fabs(l.pos.x - (x * 16 + 8)) - 8.0f);
                    const float dz = std::max(0.0f, std::fabs(l.pos.z - (z * 16 + 8)) - 8.0f);
                    const float d = std::sqrt(dx * dx + dz * dz);
                    if (d < l.radius)
                    {
                        const float k = 1.0f - std::pow(d / l.radius, 4.0f);
                        found.emplace_back(-maxComponent(l.color) * k * k / (1.0f + d * d * 0.0055f), i);
                    }
                }
                std::sort(found.begin(), found.end());
                for (size_t k = 0; k < found.size() && k < LIGHTS_PER_TILE; ++k)
                {
                    tiles[(static_cast<size_t>(z) * tx + x) * LIGHTS_PER_TILE + k] = static_cast<uint8_t>(MAX_DYN_LIGHTS + found[k].second);
                }
            }
        }
        gl::PixelStorei(GL_UNPACK_ALIGNMENT, 1);
        bindTex(U_TILES, GL_TEXTURE_2D, texTiles);
        gl::TexImage2D(GL_TEXTURE_2D, 0, GL_R8UI, tx * LIGHTS_PER_TILE, tz, 0, GL_RED_INTEGER, GL_UNSIGNED_BYTE, tiles.data());
        setFilter(GL_TEXTURE_2D, GL_NEAREST);
    }

    /// @brief 動く物体の表面ボクセルを格子へ書き込み、影と映り込みに参加させる
    void injectDynamic(const std::vector<ModelInstance>& _models, const Vec3& _center)
    {
        for (const size_t c : dynCells)
        {
            vox[c] = 0;
        }
        for (const size_t c : dynCoarse)
        {
            coarse[c] = coarseStatic[c];
        }
        dynCells.clear();
        dynCoarse.clear();
        std::vector<VoxelBox> boxes;
        std::swap(boxes, dynBoxes);

        const int cw = gw / 4, cd = gd / 4;
        for (const ModelInstance& inst : _models)
        {
            if (!inst.castShadow || !inst.model->castsShadow || inst.dissolve > 0.35f)
            {
                continue;
            }
            VoxelBox box{gw, gh, gd, -1, -1, -1};
            const size_t parts = std::min<size_t>(inst.model->parts.size(), ModelInstance::MAX_PARTS);
            for (size_t p = 0; p < parts; ++p)
            {
                const Vec3 origin = inst.pose[p].point(Vec3());
                if (std::fabs(origin.x - _center.x) > 300.0f || std::fabs(origin.z - _center.z) > 300.0f)
                {
                    break;
                }
                for (const auto& s : inst.model->parts[p].surface)
                {
                    const Vec3 w = inst.pose[p].point(s.pos);
                    const int x = static_cast<int>(std::floor(w.x)), y = static_cast<int>(std::floor(w.y)), z = static_cast<int>(std::floor(w.z));
                    if (x < 0 || y < 0 || z < 0 || x >= gw || y >= gh || z >= gd)
                    {
                        continue;
                    }
                    const size_t idx = static_cast<size_t>(y) * gw * gd + static_cast<size_t>(z) * gw + x;
                    if (vox[idx] != 0)
                    {
                        continue;
                    }
                    vox[idx] = s.shared;
                    dynCells.push_back(idx);
                    const size_t ci = static_cast<size_t>(y >> 2) * cw * cd + static_cast<size_t>(z >> 2) * cw + (x >> 2);
                    if (coarse[ci] == 0)
                    {
                        coarse[ci] = 1;
                        dynCoarse.push_back(ci);
                    }
                    box.x0 = std::min(box.x0, x); box.x1 = std::max(box.x1, x);
                    box.y0 = std::min(box.y0, y); box.y1 = std::max(box.y1, y);
                    box.z0 = std::min(box.z0, z); box.z1 = std::max(box.z1, z);
                }
            }
            if (box.x1 >= 0)
            {
                dynBoxes.push_back(box);
            }
        }
        boxes.insert(boxes.end(), dynBoxes.begin(), dynBoxes.end());

        gl::PixelStorei(GL_UNPACK_ALIGNMENT, 1);
        for (const VoxelBox& b : boxes)
        {
            gl::PixelStorei(GL_UNPACK_ROW_LENGTH, gw);
            gl::PixelStorei(GL_UNPACK_IMAGE_HEIGHT, gd);
            bindTex(U_VOX, GL_TEXTURE_3D, texVox);
            gl::TexSubImage3D(GL_TEXTURE_3D, 0, b.x0, b.z0, b.y0, b.x1 - b.x0 + 1, b.z1 - b.z0 + 1, b.y1 - b.y0 + 1,
                GL_RED_INTEGER, GL_UNSIGNED_BYTE, vox.data() + static_cast<size_t>(b.y0) * gw * gd + static_cast<size_t>(b.z0) * gw + b.x0);
            gl::PixelStorei(GL_UNPACK_ROW_LENGTH, cw);
            gl::PixelStorei(GL_UNPACK_IMAGE_HEIGHT, cd);
            const int x0 = b.x0 >> 2, y0 = b.y0 >> 2, z0 = b.z0 >> 2;
            bindTex(U_COARSE, GL_TEXTURE_3D, texCoarse);
            gl::TexSubImage3D(GL_TEXTURE_3D, 0, x0, z0, y0, (b.x1 >> 2) - x0 + 1, (b.z1 >> 2) - z0 + 1, (b.y1 >> 2) - y0 + 1,
                GL_RED_INTEGER, GL_UNSIGNED_BYTE, coarse.data() + static_cast<size_t>(y0) * cw * cd + static_cast<size_t>(z0) * cw + x0);
        }
        gl::PixelStorei(GL_UNPACK_ROW_LENGTH, 0);
        gl::PixelStorei(GL_UNPACK_IMAGE_HEIGHT, 0);
    }

    int uploadLights(const VoxelWorld& _w, std::vector<PointLight>& _dyn, const Vec3& _center, float _time)
    {
        if (static_cast<int>(_dyn.size()) > MAX_DYN_LIGHTS)
        {
            std::sort(_dyn.begin(), _dyn.end(), [&](const PointLight& a, const PointLight& b) {
                return dot(a.pos - _center, a.pos - _center) < dot(b.pos - _center, b.pos - _center);
            });
            _dyn.resize(MAX_DYN_LIGHTS);
        }
        std::array<float, 512 * 4> data{};
        const auto put = [&](int _slot, const PointLight& _l, int _seed, float _scale) {
            const float n = valueNoise(_time * 7.0f + _seed * 13.7f, 0.5f, 0.5f, 5) * 0.65f + valueNoise(_time * 17.0f + _seed * 5.1f, 0.5f, 0.5f, 9) * 0.35f;
            const float k = (1.0f + _l.flicker * (n - 0.5f) * 0.75f) * _scale;
            float* d = data.data() + static_cast<size_t>(_slot) * 8;
            d[0] = _l.pos.x; d[1] = _l.pos.y; d[2] = _l.pos.z; d[3] = _l.radius;
            d[4] = _l.color.x * k; d[5] = _l.color.y * k; d[6] = _l.color.z * k; d[7] = 1.6f;
        };
        for (size_t i = 0; i < _dyn.size(); ++i)
        {
            put(static_cast<int>(i), _dyn[i], static_cast<int>(i), 1.0f);
        }
        const int count = std::min(static_cast<int>(_w.lights.size()), MAX_STATIC_LIGHTS);
        for (int i = 0; i < count; ++i)
        {
            put(MAX_DYN_LIGHTS + i, _w.lights[i], i + 50, _w.atmosphere.lamp);
        }
        gl::BindBuffer(GL_UNIFORM_BUFFER, lightUbo);
        gl::BufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(data), data.data());
        return static_cast<int>(_dyn.size());
    }

    void uploadCubes(const std::vector<CubeInstance>& _cubes)
    {
        std::vector<float> data;
        data.reserve(_cubes.size() * 12);
        for (const CubeInstance& c : _cubes)
        {
            const float v[12] = {c.pos.x, c.pos.y, c.pos.z, c.size, c.color.x, c.color.y, c.color.z, c.emissive, c.rotY, c.rotX, c.stretch, c.alpha};
            data.insert(data.end(), v, v + 12);
        }
        gl::BindBuffer(GL_ARRAY_BUFFER, cubeInstances);
        gl::BufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(data.size() * sizeof(float)), data.data(), GL_STREAM_DRAW);
    }

    void uploadUi(SDL_Surface* _ui)
    {
        bindTex(U_B, GL_TEXTURE_2D, texUi);
        gl::PixelStorei(GL_UNPACK_ALIGNMENT, 4);
        gl::PixelStorei(GL_UNPACK_ROW_LENGTH, _ui->pitch / 4);
        if (uiW != _ui->w || uiH != _ui->h)
        {
            uiW = _ui->w;
            uiH = _ui->h;
            gl::TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, uiW, uiH, 0, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, _ui->pixels);
            setFilter(GL_TEXTURE_2D, GL_LINEAR);
        }
        else
        {
            gl::TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, uiW, uiH, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, _ui->pixels);
        }
        gl::PixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    }

    void useCommon(Program& _p, const VoxelWorld& _w, float _time, int _dynLights)
    {
        gl::UseProgram(_p.id);
        const Atmosphere& a = _w.atmosphere;
        _p.v3("uGrid", Vec3(static_cast<float>(gw), static_cast<float>(gh), static_cast<float>(gd)));
        _p.f("uTime", _time);
        _p.i("uDynLights", _dynLights);
        _p.v3("uSunDir", normalize(a.sunDir));
        _p.v3("uSunCol", a.sunColor);
        _p.v3("uSkyTop", a.skyTop);
        _p.v3("uSkyBottom", a.skyBottom);
        _p.v3("uAmbient", a.ambient);
        _p.i("uSkyKind", a.skyKind);
        _p.v3("uFogColor", a.fogColor);
        _p.f("uDistFog", a.distanceFog);
    }

    void uploadRings(std::vector<GroundRing>& _rings, const Vec3& _focus, const Vec3& _facingPos, const Vec3& _facingDir)
    {
        constexpr int ROLES = 6;
        std::array<float, ROLES * 4> colors{};
        for (int i = 0; i < ROLES; ++i)
        {
            const Vec3 c = roleColor(static_cast<FigureRole>(i));
            colors[i * 4] = c.x; colors[i * 4 + 1] = c.y; colors[i * 4 + 2] = c.z;
        }
        gl::Uniform4fv(light.loc("uRoleColor"), ROLES, colors.data());

        // 多すぎるときは、画面の中心に近いものを優先する
        const size_t count = std::min<size_t>(_rings.size(), MAX_RINGS);
        std::partial_sort(_rings.begin(), _rings.begin() + static_cast<std::ptrdiff_t>(count), _rings.end(),
            [&](const GroundRing& _a, const GroundRing& _b) { return length(_a.pos - _focus) < length(_b.pos - _focus); });
        std::array<float, MAX_RINGS * 4> data{};
        for (size_t i = 0; i < count; ++i)
        {
            data[i * 4] = _rings[i].pos.x; data[i * 4 + 1] = _rings[i].pos.z;
            data[i * 4 + 2] = _rings[i].radius; data[i * 4 + 3] = static_cast<float>(_rings[i].role);
        }
        light.i("uRingCount", static_cast<int>(count));
        gl::Uniform4fv(light.loc("uRings"), MAX_RINGS, data.data());
        light.v4("uFacing", Vec3(_facingPos.x, _facingPos.z, _facingDir.x), _facingDir.z);
    }

    void bindWorldTextures()
    {
        bindTex(U_VOX, GL_TEXTURE_3D, texVox);
        bindTex(U_COARSE, GL_TEXTURE_3D, texCoarse);
        bindTex(U_ALB, GL_TEXTURE_3D, texAlb);
        bindTex(U_GI, GL_TEXTURE_3D, texGi[giIndex]);
        bindTex(U_PAL, GL_TEXTURE_2D, texPal);
        bindTex(U_TILES, GL_TEXTURE_2D, texTiles);
        bindTex(U_EMI, GL_TEXTURE_3D, texEmi);
    }

    void updateGi(const VoxelWorld& _w, float _time, int _dyn, float _blend)
    {
        useCommon(gi, _w, _time, _dyn);
        gi.f("uBlend", _blend);
        bindTex(U_GI, GL_TEXTURE_3D, texGi[giIndex]);
        gl::BindFramebuffer(GL_FRAMEBUFFER, giFbo);
        gl::Viewport(0, 0, gw / 4, gd / 4);
        gl::BindVertexArray(emptyVao);
        const GLint layerLoc = gi.loc("uLayer");
        for (int y = 0; y < gh / 4; ++y)
        {
            gl::FramebufferTextureLayer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, texGi[1 - giIndex], 0, y);
            gl::Uniform1i(layerLoc, y);
            gl::DrawArrays(GL_TRIANGLES, 0, 3);
        }
        giIndex = 1 - giIndex;
        bindTex(U_GI, GL_TEXTURE_3D, texGi[giIndex]);
    }

    void drawModels(Program& _program, const std::vector<ModelInstance>& _models, const Mat4& _vp, bool _xray = false)
    {
        _program.m4("uVP", _vp);
        for (const ModelInstance& inst : _models)
        {
            if (_xray && inst.xray <= 0.0f)
            {
                continue;
            }
            // GL側のバッファは最初に使うときに作る
            VoxelModel& m = const_cast<VoxelModel&>(*inst.model);
            if (m.vao == 0)
            {
                gl::GenVertexArrays(1, &m.vao);
                gl::GenBuffers(1, &m.vbo);
                ensureQuads(static_cast<int>(m.vertices.size() / 4));
                gl::BindBuffer(GL_ARRAY_BUFFER, m.vbo);
                gl::BufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(m.vertices.size() * sizeof(ModelVertex)), m.vertices.data(), GL_STATIC_DRAW);
                setupMeshVao(m.vao, m.vbo);
            }
            const Vec3 origin = inst.pose[0].point(Vec3());
            const float reach = std::max(28.0f, m.height * 1.3f);
            const Vec3 r(reach, reach, reach);
            if (!boxVisible(_vp, origin - r, origin + r))
            {
                continue;
            }
            gl::BindVertexArray(m.vao);
            if (_xray)
            {
                _program.v4("uTint", inst.xrayColor, inst.xray);
            }
            else
            {
                _program.v4("uTint", inst.tint, inst.glow);
                _program.v4("uFlash", inst.flashColor, inst.flash);
                _program.f("uDissolve", inst.dissolve);
                _program.i("uPage", m.palettePage);
                _program.f("uObjectId", inst.outline ? 1.0f + static_cast<float>(inst.role) : 0.0f);
            }
            const size_t parts = std::min<size_t>(m.parts.size(), ModelInstance::MAX_PARTS);
            const Mat4 scale = Mat4::scale(Vec3(m.voxelSize, m.voxelSize, m.voxelSize));
            for (size_t p = 0; p < parts; ++p)
            {
                const ModelPart& part = m.parts[p];
                _program.m4("uModel", inst.pose[p] * Mat4::translate(-part.pivot) * scale);
                gl::DrawElements(GL_TRIANGLES, part.quadCount * 6, GL_UNSIGNED_INT,
                    reinterpret_cast<const void*>(static_cast<uintptr_t>(part.firstQuad) * 6 * sizeof(uint32_t)));
            }
        }
    }
};

Vec3 roleColor(FigureRole _role)
{
    switch (_role)
    {
    case FigureRole::HERO:    return {0.35f, 0.85f, 1.0f};
    case FigureRole::PARTNER: return {0.25f, 1.0f, 0.38f};
    case FigureRole::ENEMY:   return {1.0f, 0.16f, 0.10f};
    case FigureRole::LOST:    return {1.0f, 0.78f, 0.16f};
    case FigureRole::ITEM:    return {0.85f, 0.92f, 1.0f};
    default:            return {};
    }
}

Renderer3D::Renderer3D() : mImpl(std::make_unique<Impl>()) {}
Renderer3D::~Renderer3D() = default;

Renderer3D& Renderer3D::Instance()
{
    static Renderer3D instance;
    return instance;
}

bool Renderer3D::Active()
{
    const Renderer3D& r = Instance();
    return r.mReady && r.mStyle != RenderStyle::CLASSIC;
}

void Renderer3D::SetWindowAttributes()
{
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
}

bool Renderer3D::init(SDL_Window* _window)
{
    mWindow = _window;
    Impl& d = *mImpl;
    d.context = SDL_GL_CreateContext(_window);
    if (d.context == nullptr)
    {
        SDL_Log("OpenGL 3.3 is not available, falling back to 2D: %s", SDL_GetError());
        return false;
    }
    if (!gl::loadFunctions() || !d.loadShaders())
    {
        SDL_Log("3D renderer could not start, falling back to 2D");
        SDL_GL_DeleteContext(d.context);
        d.context = nullptr;
        return false;
    }
    SDL_GL_SetSwapInterval(1);
    d.createStatic();
    mReady = true;
    return true;
}

void Renderer3D::shutdown()
{
    mReady = false;
    mWorld.reset();
    mModels.clear();
    if (mImpl->context != nullptr)
    {
        SDL_GL_DeleteContext(mImpl->context);
        mImpl->context = nullptr;
    }
}

void Renderer3D::beginFrame(float _time, float _dt)
{
    mTime = _time;
    mDt = _dt;
    mModels.clear();
    mLights.clear();
    mCubes.clear();
    mGlows.clear();
    mRings.clear();
    mFacingDir = Vec3();
    mHasView = false;
}

void Renderer3D::setView(const View3D& _view)
{
    mView = _view;
    mHasView = true;
}

void Renderer3D::addLight(const PointLight& _light)
{
    if (maxComponent(_light.color) > 0.01f)
    {
        mLights.push_back(_light);
    }
}

void Renderer3D::setWorld(const std::shared_ptr<VoxelWorld>& _world)
{
    mWorld = _world;
}

Mat4 Renderer3D::viewProjection() const
{
    // 横長でない画面では、縦の画角を広げて横の見える範囲を保つ
    const float base = mView.fovDeg * PI_F / 180.0f;
    const float ref = static_cast<float>(SCREEN_WIDTH) / static_cast<float>(SCREEN_HEIGHT);
    const float fov = mAspect >= ref ? base : 2.0f * std::atan(std::tan(base * 0.5f) * ref / mAspect);
    const Mat4 proj = Mat4::perspective(fov, mAspect, 4.0f, 3000.0f);
    return proj * Mat4::rotZ(mView.roll) * Mat4::lookAt(mView.eye, mView.target, Vec3(0.0f, 1.0f, 0.0f));
}

bool Renderer3D::project(const Vec3& _world, float& _x, float& _y) const
{
    const Mat4 vp = viewProjection();
    const float w = vp.w(_world);
    if (w < 1.0f)
    {
        return false;
    }
    const Vec3 c = vp.point(_world) / w;
    // UIは縦横比を保って中央に置かれるので、その分を補正する
    const float ref = static_cast<float>(SCREEN_WIDTH) / static_cast<float>(SCREEN_HEIGHT);
    const float sx = mAspect > ref ? mAspect / ref : 1.0f;
    const float sy = mAspect > ref ? 1.0f : ref / mAspect;
    _x = (c.x * sx * 0.5f + 0.5f) * SCREEN_WIDTH;
    _y = (0.5f - c.y * sy * 0.5f) * SCREEN_HEIGHT;
    return true;
}

void Renderer3D::cycleStyle()
{
    mStyle = static_cast<RenderStyle>((static_cast<int>(mStyle) + 1) % 4);
}

const char* Renderer3D::getStyleName() const
{
    switch (mStyle)
    {
    case RenderStyle::HD: return "HD ボクセル";
    case RenderStyle::DOT: return "ドット";
    case RenderStyle::CRT: return "ブラウン管";
    default: return "クラシック 2D";
    }
}

void Renderer3D::render(SDL_Surface* _ui)
{
    if (!mReady)
    {
        return;
    }
    Impl& d = *mImpl;
    int winW = 0, winH = 0;
    SDL_GL_GetDrawableSize(mWindow, &winW, &winH);
    if (winW < 8 || winH < 8)
    {
        SDL_Delay(16);
        return;
    }
    mAspect = static_cast<float>(winW) / static_cast<float>(winH);
    const bool draw3D = Active() && mWorld && mHasView;

    gl::BindVertexArray(0);
    gl::Disable(GL_BLEND);
    gl::Disable(GL_DEPTH_TEST);
    gl::Disable(GL_CULL_FACE);

    if (draw3D)
    {
        // 前のフレームまでのGPU時間を読み、重ければ内部解像度を下げる
        const int qi = d.queryIndex;
        if (d.queryUsed[qi])
        {
            GLuint ready = 0;
            gl::GetQueryObjectuiv(d.queries[qi], GL_QUERY_RESULT_AVAILABLE, &ready);
            if (ready)
            {
                GLuint ns = 0;
                gl::GetQueryObjectuiv(d.queries[qi], GL_QUERY_RESULT, &ns);
                mGpuMs = lerp(mGpuMs, static_cast<float>(ns) * 1e-6f, 0.1f);
            }
        }
        d.scaleTimer += mDt;
        if (mAdaptive && d.scaleTimer > 1.5f && mStyle == RenderStyle::HD)
        {
            if (mGpuMs > 15.0f && mScale > 0.5f)
            {
                mScale -= 0.1f;
                d.scaleTimer = 0.0f;
            }
            else if (mGpuMs < 8.5f && mScale < 0.99f)
            {
                mScale += 0.1f;
                d.scaleTimer = 0.0f;
            }
        }
        // ドット表示は縦332画素（従来画面の半分）で描いてから拡大する
        float scale = mScale;
        if (mStyle == RenderStyle::DOT)
        {
            scale = 332.0f / static_cast<float>(winH);
        }
        d.resize(std::max(64, static_cast<int>(std::lround(winW * scale))), std::max(64, static_cast<int>(std::lround(winH * scale))));
        const float rw = static_cast<float>(d.rw), rh = static_cast<float>(d.rh);

        if (d.worldRevision != mWorld->revision)
        {
            d.uploadWorld(*mWorld);
        }
        else if (d.modelPaletteCount != Palette::ModelCount())
        {
            d.uploadPalette(*mWorld);
        }

        gl::BeginQuery(GL_TIME_ELAPSED, d.queries[qi]);
        d.injectDynamic(mModels, mView.target);
        const int dyn = d.uploadLights(*mWorld, mLights, mView.target, mTime);
        d.bindWorldTextures();

        const int iterations = d.giWarmup > 0 ? 12 : 1;
        for (int i = 0; i < iterations; ++i)
        {
            d.updateGi(*mWorld, mTime, dyn, d.giWarmup > 0 ? 1.0f : 0.45f);
        }
        d.giWarmup = std::max(0, d.giWarmup - iterations);

        const Mat4 vp = viewProjection();
        const Mat4 invVp = vp.inverse();
        const Atmosphere& atmos = mWorld->atmosphere;

        // ---- 形状 ----
        gl::BindFramebuffer(GL_FRAMEBUFFER, d.gFbo);
        gl::Viewport(0, 0, d.rw, d.rh);
        gl::Enable(GL_DEPTH_TEST);
        gl::Enable(GL_CULL_FACE);
        gl::DepthFunc(GL_LESS);
        gl::DepthMask(GL_TRUE);
        const float zero[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        for (int i = 0; i < 4; ++i)
        {
            gl::ClearBufferfv(GL_COLOR, i, zero);
        }
        const float one = 1.0f;
        gl::ClearBufferfv(GL_DEPTH, 0, &one);

        d.useCommon(d.model, *mWorld, mTime, dyn);
        d.drawModels(d.model, mModels, vp);

        d.useCommon(d.world, *mWorld, mTime, dyn);
        d.world.m4("uVP", vp);
        gl::BindVertexArray(d.worldVao);
        for (const WorldChunk& c : d.chunks)
        {
            if (boxVisible(vp, c.lo, c.hi))
            {
                gl::DrawElements(GL_TRIANGLES, c.quadCount * 6, GL_UNSIGNED_INT,
                    reinterpret_cast<const void*>(static_cast<uintptr_t>(c.firstQuad) * 6 * sizeof(uint32_t)));
            }
        }

        if (!mCubes.empty())
        {
            d.uploadCubes(mCubes);
            d.useCommon(d.particle, *mWorld, mTime, dyn);
            d.particle.m4("uVP", vp);
            gl::BindVertexArray(d.cubeVao);
            gl::DrawElementsInstanced(GL_TRIANGLES, 36, GL_UNSIGNED_INT, nullptr, static_cast<GLsizei>(mCubes.size()));
        }
        gl::Disable(GL_DEPTH_TEST);
        gl::Disable(GL_CULL_FACE);

        // ---- 光 ----
        d.bindTarget(d.scene[0]);
        d.useCommon(d.light, *mWorld, mTime, dyn);
        Impl::bindTex(U_A, GL_TEXTURE_2D, d.gTex[0]);
        Impl::bindTex(U_B, GL_TEXTURE_2D, d.gTex[1]);
        Impl::bindTex(U_C, GL_TEXTURE_2D, d.gTex[2]);
        Impl::bindTex(U_D, GL_TEXTURE_2D, d.gTex[3]);
        Impl::bindTex(U_E, GL_TEXTURE_2D, d.depthTex);
        d.light.i("uG0", U_A); d.light.i("uG1", U_B); d.light.i("uG2", U_C); d.light.i("uG3", U_D);
        d.light.i("uDepth", U_E);
        d.light.m4("uInvVP", invVp);
        d.light.v3("uEye", mView.eye);
        d.light.v2("uRes", rw, rh);
        d.light.f("uOutline", mView.outline);
        d.light.f("uSeparate", mView.separation);
        d.light.f("uGain", 1.0f / std::max(0.05f, atmos.exposure * mView.exposureScale));
        d.uploadRings(mRings, mView.target, mFacingPos, mFacingDir);
        d.fullscreen();
        int cur = 0;

        // ---- 水面（下の景色を読むので写しを取ってから描く） ----
        if (d.waterVertices > 0)
        {
            gl::BindFramebuffer(GL_READ_FRAMEBUFFER, d.scene[0].fbo);
            gl::BindFramebuffer(GL_DRAW_FRAMEBUFFER, d.scene[1].fbo);
            gl::BlitFramebuffer(0, 0, d.rw, d.rh, 0, 0, d.rw, d.rh, GL_COLOR_BUFFER_BIT, GL_NEAREST);
            d.bindTarget(d.scene[1]);
            d.useCommon(d.water, *mWorld, mTime, dyn);
            Impl::bindTex(U_A, GL_TEXTURE_2D, d.scene[0].tex);
            d.water.i("uScene", U_A);
            d.water.i("uDepth", U_E);
            d.water.m4("uVP", vp);
            d.water.m4("uInvVP", invVp);
            d.water.v3("uEye", mView.eye);
            d.water.v2("uRes", rw, rh);
            d.water.v3("uWaterTint", mWorld->waterTint);
            gl::BindVertexArray(d.waterVao);
            gl::DrawArrays(GL_TRIANGLES, 0, d.waterVertices);
            cur = 1;
        }

        // ---- 体積フォグ ----
        d.bindTarget(d.fogTarget);
        d.useCommon(d.fog, *mWorld, mTime, dyn);
        d.fog.i("uDepth", U_E);
        d.fog.m4("uInvVP", invVp);
        d.fog.v3("uEye", mView.eye);
        d.fog.f("uFogDensity", atmos.fogDensity * (1.0f - 0.45f * mView.separation)); // 手前の霧がキャラクターをかすませないように
        d.fog.f("uFogHeight", atmos.fogHeight);
        d.fog.f("uShafts", atmos.shafts);
        d.fullscreen();

        d.bindTarget(d.scene[1 - cur]);
        gl::UseProgram(d.fogMix.id);
        Impl::bindTex(U_A, GL_TEXTURE_2D, d.scene[cur].tex);
        Impl::bindTex(U_B, GL_TEXTURE_2D, d.fogTarget.tex);
        d.fogMix.i("uSrc", U_A);
        d.fogMix.i("uFog", U_B);
        d.fogMix.v2("uTexel", 1.0f / d.fogTarget.w, 1.0f / d.fogTarget.h);
        d.fullscreen();
        cur = 1 - cur;

        // ---- 物に隠れたキャラクター ----
        if (std::any_of(mModels.begin(), mModels.end(), [](const ModelInstance& _m) { return _m.xray > 0.0f; }))
        {
            d.useCommon(d.xray, *mWorld, mTime, dyn);
            Impl::bindTex(U_B, GL_TEXTURE_2D, d.gTex[1]);
            d.xray.i("uDepth", U_E);
            d.xray.i("uG1", U_B);
            d.xray.m4("uInvVP", invVp);
            d.xray.v3("uEye", mView.eye);
            d.xray.v2("uRes", rw, rh);
            gl::Enable(GL_BLEND);
            gl::BlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
            gl::Enable(GL_CULL_FACE);
            d.drawModels(d.xray, mModels, vp, true);
            gl::Disable(GL_CULL_FACE);
            gl::Disable(GL_BLEND);
        }

        // ---- 加算の光 ----
        if (!mGlows.empty())
        {
            d.uploadCubes(mGlows);
            d.useCommon(d.glow, *mWorld, mTime, dyn);
            d.glow.m4("uVP", vp);
            d.glow.m4("uInvVP", invVp);
            d.glow.v3("uEye", mView.eye);
            d.glow.v2("uRes", rw, rh);
            d.glow.i("uDepth", U_E);
            gl::Enable(GL_BLEND);
            gl::BlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
            gl::Enable(GL_CULL_FACE);
            gl::BindVertexArray(d.cubeVao);
            gl::DrawElementsInstanced(GL_TRIANGLES, 36, GL_UNSIGNED_INT, nullptr, static_cast<GLsizei>(mGlows.size()));
            gl::Disable(GL_CULL_FACE);
            gl::Disable(GL_BLEND);
        }

        // ---- ブルーム ----
        gl::UseProgram(d.down.id);
        d.down.i("uSrc", U_A);
        for (int i = 0; i < BLOOM_LEVELS; ++i)
        {
            const Target& src = i == 0 ? d.scene[cur] : d.bloom[i - 1];
            d.bindTarget(d.bloom[i]);
            Impl::bindTex(U_A, GL_TEXTURE_2D, src.tex);
            d.down.v2("uTexel", 1.0f / src.w, 1.0f / src.h);
            d.down.f("uThreshold", i == 0 ? 0.9f : 0.0f);
            d.fullscreen();
        }
        gl::UseProgram(d.up.id);
        d.up.i("uSrc", U_A);
        gl::Enable(GL_BLEND);
        gl::BlendFunc(GL_ONE, GL_ONE);
        for (int i = BLOOM_LEVELS - 1; i > 0; --i)
        {
            d.bindTarget(d.bloom[i - 1]);
            Impl::bindTex(U_A, GL_TEXTURE_2D, d.bloom[i].tex);
            d.up.v2("uTexel", 1.0f / d.bloom[i].w, 1.0f / d.bloom[i].h);
            d.up.f("uGain", 0.85f);
            d.fullscreen();
        }
        gl::Disable(GL_BLEND);

        // ---- 被写界深度 ----
        if (mView.maxBlur > 0.0f && mStyle != RenderStyle::DOT)
        {
            d.bindTarget(d.scene[1 - cur]);
            gl::UseProgram(d.dof.id);
            Impl::bindTex(U_A, GL_TEXTURE_2D, d.scene[cur].tex);
            d.dof.i("uSrc", U_A);
            d.dof.i("uDepth", U_E);
            d.dof.m4("uInvVP", invVp);
            d.dof.v3("uEye", mView.eye);
            d.dof.v2("uTexel", 1.0f / rw, 1.0f / rh);
            d.dof.f("uFocus", mView.focus > 0.0f ? mView.focus : length(mView.target - mView.eye));
            d.dof.f("uFocusRange", mView.focusRange);
            d.dof.f("uMaxBlur", mView.maxBlur * rh / 1000.0f);
            d.fullscreen();
            cur = 1 - cur;
        }

        // ---- 露出と色調 ----
        d.bindTarget(d.ldr);
        gl::UseProgram(d.post.id);
        Impl::bindTex(U_A, GL_TEXTURE_2D, d.scene[cur].tex);
        Impl::bindTex(U_B, GL_TEXTURE_2D, d.bloom[0].tex);
        d.post.i("uSrc", U_A);
        d.post.i("uBloomTex", U_B);
        d.post.f("uExposure", atmos.exposure * mView.exposureScale);
        d.post.f("uBloom", atmos.bloom * (1.0f - 0.35f * mView.separation));
        d.post.f("uSaturation", atmos.saturation);
        d.post.f("uContrast", atmos.contrast);
        d.post.v3("uTint", atmos.tint);
        d.post.f("uFade", clamp01(mView.fade));
        d.post.v3("uFadeColor", mView.fadeColor);
        d.post.v4("uHurt", mView.hurtColor, clamp01(mView.hurt));
        d.post.f("uTime", mTime);
        d.post.v2("uRes", rw, rh);
        d.post.i("uStyle", static_cast<int>(mStyle));
        d.fullscreen();
        gl::EndQuery(GL_TIME_ELAPSED);
        d.queryUsed[qi] = true;
        d.queryIndex = (qi + 1) % QUERY_COUNT;
    }

    // ---- UIと合成して画面へ ----
    if (_ui != nullptr)
    {
        d.uploadUi(_ui);
    }
    const auto compose = [&](GLuint _fbo) {
        gl::BindFramebuffer(GL_FRAMEBUFFER, _fbo);
        gl::Viewport(0, 0, winW, winH);
        gl::ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        gl::Clear(GL_COLOR_BUFFER_BIT);
        gl::UseProgram(d.final.id);
        Impl::bindTex(U_A, GL_TEXTURE_2D, draw3D ? d.ldr.tex : d.texBlack);
        const GLint filter = (draw3D && mStyle == RenderStyle::DOT) ? GL_NEAREST : GL_LINEAR;
        gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
        gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
        Impl::bindTex(U_B, GL_TEXTURE_2D, _ui != nullptr ? d.texUi : 0);
        d.final.i("uSrc", U_A);
        d.final.i("uUI", U_B);
        const float ref = static_cast<float>(SCREEN_WIDTH) / static_cast<float>(SCREEN_HEIGHT);
        const float uw = mAspect > ref ? ref / mAspect : 1.0f;
        const float uh = mAspect > ref ? 1.0f : mAspect / ref;
        // UIが無いときは領域を画面外へ追い出す
        d.final.v4("uUIRect", Vec3(_ui != nullptr ? (1.0f - uw) * 0.5f : 4.0f, (1.0f - uh) * 0.5f, uw), uh);
        d.final.v2("uUISize", static_cast<float>(std::max(1, d.uiW)), static_cast<float>(std::max(1, d.uiH)));
        d.final.v2("uTexel", draw3D ? 1.0f / d.rw : 1.0f, draw3D ? 1.0f / d.rh : 1.0f);
        d.final.v2("uRes", static_cast<float>(winW), static_cast<float>(winH));
        d.final.i("uStyle", draw3D ? static_cast<int>(mStyle) : 1);
        d.final.f("uTime", mTime);
        d.fullscreen();
    };

    if (!mShotPath.empty())
    {
        // 画面ではなく専用の描画先から読むので、ウィンドウが隠れていても撮れる
        Impl::createTarget(d.shot, winW, winH, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE);
        compose(d.shot.fbo);
        SDL_Surface* shot = SDL_CreateRGBSurfaceWithFormat(0, winW, winH, 24, SDL_PIXELFORMAT_RGB24);
        if (shot != nullptr)
        {
            std::vector<uint8_t> px(static_cast<size_t>(winW) * winH * 3);
            gl::PixelStorei(GL_PACK_ALIGNMENT, 1);
            gl::ReadPixels(0, 0, winW, winH, GL_RGB, GL_UNSIGNED_BYTE, px.data());
            for (int y = 0; y < winH; ++y)
            {
                std::memcpy(static_cast<uint8_t*>(shot->pixels) + static_cast<size_t>(y) * shot->pitch,
                    px.data() + static_cast<size_t>(winH - 1 - y) * winW * 3, static_cast<size_t>(winW) * 3);
            }
            if (IMG_SavePNG(shot, mShotPath.c_str()) != 0)
            {
                SDL_Log("Failed to save screenshot: %s", IMG_GetError());
            }
            SDL_FreeSurface(shot);
        }
        mShotPath.clear();
    }
    compose(0);

    const GLenum err = gl::GetError();
    if (err != GL_NO_ERROR)
    {
        SDL_Log("OpenGL error: 0x%04X", err);
    }
    SDL_GL_SwapWindow(mWindow);
}
