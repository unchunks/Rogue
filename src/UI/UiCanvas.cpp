#include "UI/UiCanvas.h"

#include <algorithm>
#include <cstring>

#include "GenerateDungeon/Const.h"
#include "Render3D/GL.h"

namespace
{
int openGlDriver()
{
    for (int i = 0; i < SDL_GetNumRenderDrivers(); ++i)
    {
        SDL_RendererInfo info;
        if (SDL_GetRenderDriverInfo(i, &info) == 0 && std::strcmp(info.name, "opengl") == 0)
        {
            return i;
        }
    }
    return -1;
}
} // namespace

bool UiCanvas::create(SDL_Window* _window)
{
    destroy();
    if (createGpu(_window))
    {
        return true;
    }
    SDL_Log("UI is drawn on the CPU: %s", SDL_GetError());
    mSurface = SDL_CreateRGBSurfaceWithFormat(0, SCREEN_WIDTH, SCREEN_HEIGHT, 32, SDL_PIXELFORMAT_ARGB8888);
    mRenderer = mSurface != nullptr ? SDL_CreateSoftwareRenderer(mSurface) : nullptr;
    return mRenderer != nullptr;
}

bool UiCanvas::createGpu(SDL_Window* _window)
{
    const char* wanted = SDL_GetHint(SDL_HINT_RENDER_DRIVER);
    const int driver = openGlDriver();
    if (driver < 0 || (wanted != nullptr && std::strcmp(wanted, "software") == 0))
    {
        SDL_SetError("the OpenGL renderer is not selected");
        return false;
    }
    const SDL_GLContext main = SDL_GL_GetCurrentContext();
    const int interval = SDL_GL_GetSwapInterval();

    // SDLの描画器は 2.1 のコンテキストを使う。先に指定しておかないと、ウィンドウを作り直してしまう
    int major = 0, minor = 0, profile = 0;
    SDL_GL_GetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, &major);
    SDL_GL_GetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, &minor);
    SDL_GL_GetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, &profile);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, 0);
    SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, 1);
    SDL_SetHint(SDL_HINT_RENDER_BATCHING, "1"); // 描画命令をまとめてGPUへ送る
    mRenderer = SDL_CreateRenderer(_window, driver, SDL_RENDERER_ACCELERATED | SDL_RENDERER_TARGETTEXTURE);
    SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, major);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, minor);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, profile);

    if (mRenderer != nullptr)
    {
        mTarget = SDL_CreateTexture(mRenderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, SCREEN_WIDTH, SCREEN_HEIGHT);
        mTextureId = textureId(mTarget);
        // 描いてある色と透け具合に、同じ割合を掛ける
        mFadeMode = SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_ZERO, SDL_BLENDFACTOR_SRC_ALPHA, SDL_BLENDOPERATION_ADD,
            SDL_BLENDFACTOR_ZERO, SDL_BLENDFACTOR_SRC_ALPHA, SDL_BLENDOPERATION_ADD);
    }
    const bool ready = mTextureId != 0 && SDL_SetRenderTarget(mRenderer, mTarget) == 0 &&
                       SDL_SetRenderDrawBlendMode(mRenderer, mFadeMode) == 0 && isShared(_window, main);
    if (!ready)
    {
        destroy();
    }
    SDL_GL_MakeCurrent(_window, main);
    SDL_GL_SetSwapInterval(interval); // 描画器を作ると垂直同期が切られるので、元に戻す
    return ready;
}

bool UiCanvas::isShared(SDL_Window* _window, SDL_GLContext _main)
{
    // 描いた色が3D側から本当に読めるかを、1画素で確かめる
    begin({51, 102, 204, 255});
    end();
    if (SDL_GL_MakeCurrent(_window, _main) != 0)
    {
        return false;
    }
    GLuint fbo = 0;
    GLubyte seen[4] = {};
    gl::GenFramebuffers(1, &fbo);
    gl::BindFramebuffer(GL_FRAMEBUFFER, fbo);
    gl::FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, acquire(), 0);
    const bool complete = gl::CheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    if (complete)
    {
        gl::ReadPixels(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, seen);
    }
    gl::BindFramebuffer(GL_FRAMEBUFFER, 0);
    gl::DeleteFramebuffers(1, &fbo);
    const bool same = complete && gl::GetError() == GL_NO_ERROR && seen[0] == 51 && seen[1] == 102 && seen[2] == 204 && seen[3] == 255;
    if (!same)
    {
        SDL_SetError("textures are not shared between OpenGL contexts");
    }
    return same;
}

void UiCanvas::destroy()
{
    if (mTarget != nullptr)
    {
        SDL_DestroyTexture(mTarget); // ここでSDL側のコンテキストに切り替わる
        mTarget = nullptr;
    }
    if (mFence != nullptr)
    {
        gl::DeleteSync(static_cast<GLsync>(mFence));
        mFence = nullptr;
    }
    mTextureId = 0;
    if (mRenderer != nullptr)
    {
        SDL_DestroyRenderer(mRenderer);
        mRenderer = nullptr;
    }
    SDL_FreeSurface(mSurface);
    mSurface = nullptr;
}

void UiCanvas::begin(SDL_Color _clear)
{
    if (mSurface != nullptr)
    {
        SDL_FillRect(mSurface, nullptr, SDL_MapRGBA(mSurface->format, _clear.r, _clear.g, _clear.b, _clear.a));
        return;
    }
    SDL_SetRenderDrawColor(mRenderer, _clear.r, _clear.g, _clear.b, _clear.a);
    SDL_RenderClear(mRenderer);
}

void UiCanvas::fade(float _keep)
{
    if (mSurface == nullptr)
    {
        SDL_SetRenderDrawBlendMode(mRenderer, mFadeMode);
        SDL_SetRenderDrawColor(mRenderer, 0, 0, 0, static_cast<Uint8>(255.0f * _keep + 0.5f));
        SDL_RenderFillRect(mRenderer, nullptr);
        return;
    }
    SDL_RenderFlush(mRenderer); // 溜まっている描画命令を先に反映する
    const Uint32 keep = static_cast<Uint32>(256.0f * _keep);
    for (int y = 0; y < mSurface->h; ++y)
    {
        Uint32* row = reinterpret_cast<Uint32*>(static_cast<Uint8*>(mSurface->pixels) + y * mSurface->pitch);
        for (int x = 0; x < mSurface->w; ++x)
        {
            const Uint32 rb = ((row[x] & 0x00FF00FFU) * keep >> 8) & 0x00FF00FFU;
            const Uint32 ag = ((row[x] >> 8 & 0x00FF00FFU) * keep) & 0xFF00FF00U;
            row[x] = rb | ag;
        }
    }
}

void UiCanvas::end()
{
    SDL_RenderFlush(mRenderer);
    if (mTarget == nullptr)
    {
        return;
    }
    if (mFence != nullptr)
    {
        gl::DeleteSync(static_cast<GLsync>(mFence)); // 使われなかった前の印
    }
    mFence = gl::FenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
    gl::Flush();
}

unsigned int UiCanvas::acquire()
{
    if (mFence != nullptr)
    {
        gl::WaitSync(static_cast<GLsync>(mFence), 0, GL_TIMEOUT_IGNORED);
        gl::DeleteSync(static_cast<GLsync>(mFence));
        mFence = nullptr;
    }
    return mTextureId;
}

unsigned int UiCanvas::textureId(SDL_Texture* _texture)
{
    float w = 0.0f, h = 0.0f;
    if (_texture == nullptr || SDL_GL_BindTexture(_texture, &w, &h) != 0)
    {
        return 0;
    }
    GLint id = 0;
    gl::GetIntegerv(GL_TEXTURE_BINDING_2D, &id);
    SDL_GL_UnbindTexture(_texture);
    return w <= 1.0f && h <= 1.0f ? static_cast<unsigned int>(id) : 0; // 長方形テクスチャ（座標が画素数）は使えない
}
