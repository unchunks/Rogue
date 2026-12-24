#pragma once

#include <SDL.h>

/// @brief 文字や枠など、SDLの2D描画の描き先。3D表示の上に重ねる1枚の絵になる。
/// SDLのOpenGL描画器を3D側のコンテキストと共有し、GPU上の画像へ直接描く。共有できない環境ではCPUで描く
class UiCanvas
{
public:
    UiCanvas() = default;
    ~UiCanvas() { destroy(); }
    UiCanvas(const UiCanvas&) = delete;
    UiCanvas& operator=(const UiCanvas&) = delete;

    /// @brief 3D側のコンテキストが有効な状態で呼ぶ
    bool create(SDL_Window* _window);
    void destroy();

    SDL_Renderer* renderer() const { return mRenderer; }
    /// @brief GPU上の画像へ描いているか
    bool onGpu() const { return mTarget != nullptr; }

    void begin(SDL_Color _clear);
    /// @brief ここまでに描いた絵を、色も透け具合もまとめて薄くする（1で元のまま、0で消える）
    void fade(float _keep);
    void end();

    /// @brief GPUに描いた画像。3D側のコンテキストで呼ぶと、描き終わりを待つ命令を積んで返す
    unsigned int acquire();
    /// @brief CPUで描いているときの絵。GPUのときは nullptr
    SDL_Surface* surface() const { return mSurface; }

    /// @brief SDLの描き込み用テクスチャの、OpenGLでの番号。扱えない形なら 0
    static unsigned int textureId(SDL_Texture* _texture);

private:
    bool createGpu(SDL_Window* _window);
    bool isShared(SDL_Window* _window, SDL_GLContext _main);

    SDL_Renderer* mRenderer = nullptr;
    SDL_Texture* mTarget = nullptr;
    unsigned int mTextureId = 0;
    void* mFence = nullptr;
    SDL_BlendMode mFadeMode = SDL_BLENDMODE_INVALID;
    SDL_Surface* mSurface = nullptr;
};
