#pragma once

#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>

#include "Functions/Util.h"
#include "Render3D/GL.h"
#include "Render3D/Math3D.h"

/// @brief シェーダーの組。uniform の場所は名前ごとに覚えておく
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

    /// @brief shaders/ の2つのファイルの変換を始める。_vertHead と _fragHead はソースの前に付ける。
    /// 終わりを待たないので、続けて呼ぶとドライバーが並べて変換できる
    void start(const char* _vert, const char* _frag, const std::string& _vertHead, const std::string& _fragHead);
    /// @brief 変換の終わりを待ち、使えるかを返す
    bool finish();

private:
    std::string mNames[2];
    GLuint mStages[2] = {0, 0};
    bool mLinked = false;
};

inline std::string readText(const std::string& _path)
{
    std::ifstream in(_path, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

inline void Program::start(const char* _vert, const char* _frag, const std::string& _vertHead, const std::string& _fragHead)
{
    mNames[0] = _vert;
    mNames[1] = _frag;
    id = gl::CreateProgram();
    for (int s = 0; s < 2; ++s)
    {
        const std::string source = (s == 0 ? _vertHead : _fragHead) + readText(resource_path(("shaders/" + mNames[s]).c_str()));
        const char* text = source.c_str();
        mStages[s] = gl::CreateShader(s == 0 ? GL_VERTEX_SHADER : GL_FRAGMENT_SHADER);
        gl::ShaderSource(mStages[s], 1, &text, nullptr);
        gl::CompileShader(mStages[s]);
        gl::AttachShader(id, mStages[s]);
    }
    gl::LinkProgram(id);
}

inline bool Program::finish()
{
    if (mStages[0] == 0)
    {
        return mLinked; // もう確かめた
    }
    GLint ok = 0;
    gl::GetProgramiv(id, GL_LINK_STATUS, &ok);
    mLinked = ok != 0;
    char log[4096] = {};
    for (int s = 0; s < 2; ++s)
    {
        gl::GetShaderiv(mStages[s], GL_COMPILE_STATUS, &ok);
        if (!ok)
        {
            gl::GetShaderInfoLog(mStages[s], sizeof(log), nullptr, log);
            SDL_Log("Shader compile error (%s): %s", mNames[s].c_str(), log);
        }
        gl::DeleteShader(mStages[s]);
        mStages[s] = 0;
    }
    if (!mLinked)
    {
        gl::GetProgramInfoLog(id, sizeof(log), nullptr, log);
        SDL_Log("Shader link error (%s + %s): %s", mNames[0].c_str(), mNames[1].c_str(), log);
    }
    return mLinked;
}

inline void setFilter(GLenum _target, GLint _filter)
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
