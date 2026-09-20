<<<<<<< HEAD
#pragma once

#include <string>
#include <functional>
#include <algorithm>
#include <SDL.h>
#include <SDL_ttf.h>
#include <SDL_mixer.h>

#include "../Functions/Color.h"

class Button
{
public:
    // ※ create / Draw / press / release / onClick / isPressed の
    //   シグネチャ・インターフェースは元コードから一切変更していません。
    void create(
        SDL_Renderer *renderer,
        int x, int y, int w, int h, std::string text, TTF_Font *font,
        SDL_Color buttonColor, SDL_Color textColor)
    {
        mRenderer = renderer;
        mBaseRect = {x, y, w, h};
        mButtonColor = buttonColor;
        mTextColor = textColor;

        // ふちどり（アウトライン）用に少し縁取りした文字テクスチャも作る
        SDL_Surface *shadowSurface = TTF_RenderUTF8_Blended(
            font, text.c_str(), makeColor(0, 0, 0, 200));
        mShadowTexture = SDL_CreateTextureFromSurface(mRenderer, shadowSurface);
        mTextW = shadowSurface->w;
        mTextH = shadowSurface->h;
        SDL_FreeSurface(shadowSurface);

        SDL_Surface *surface = TTF_RenderUTF8_Blended(font, text.c_str(), textColor);
        mTexture = SDL_CreateTextureFromSurface(mRenderer, surface);
        SDL_FreeSurface(surface);

        mButtonRect = {x, y + diffLevel * hierarchy, w - diffLevel * hierarchy * 2,
                        h - diffLevel * hierarchy * 2};
    }

    ~Button()
    {
        if (mTexture) SDL_DestroyTexture(mTexture);
        if (mShadowTexture) SDL_DestroyTexture(mShadowTexture);
    }

    void Draw()
    {
        // hierarchy(0〜5) がボタンの「浮き上がり量」。押されているほど 0 に近づく。
        mButtonRect = {mBaseRect.x, mBaseRect.y + diffLevel * hierarchy,
                        mBaseRect.w - diffLevel * hierarchy * 2,
                        mBaseRect.h - diffLevel * hierarchy * 2};

        SDL_Rect faceRect = mButtonRect;

        // 1. 落ち影（浮いている時だけ、床に落ちる影っぽいドット）
        if (hierarchy > 0)
        {
            SDL_Rect dropShadow = faceRect;
            dropShadow.x += hierarchy + 1;
            dropShadow.y += hierarchy + 1;
            drawPixelBlock(dropShadow, makeColor(0, 0, 0, 90), cornerCut);
        }

        // 2. 階段状の側面（ドットゲームらしいブロック積みの厚み）
        SDL_Color sideDark = darken(mButtonColor, 90);
        SDL_Color sideLight = darken(mButtonColor, 40);
        SDL_Rect stepRect = faceRect;
        for (int i = hierarchy; i > 0; i--)
        {
            SDL_Color stepColor = (i % 2 == 0) ? sideDark : sideLight;
            SDL_Rect block = stepRect;
            block.y += i; // 下方向に積み上げて厚みを表現
            drawPixelBlock(block, stepColor, cornerCut);
        }

        // 3. 黒い外枠（アウトライン）
        SDL_Rect outlineRect = faceRect;
        drawPixelBlock(outlineRect, makeColor(20, 16, 24, 255), cornerCut);

        // 4. ベベル（立体感の縁）。押している時は凹み、離している時は凸る。
        SDL_Rect bevelRect = inset(outlineRect, outlineThickness);
        SDL_Color bevelTopLeft = isPressed ? darken(mButtonColor, 70) : lighten(mButtonColor, 70);
        SDL_Color bevelBotRight = isPressed ? lighten(mButtonColor, 40) : darken(mButtonColor, 70);
        drawBevel(bevelRect, bevelTopLeft, bevelBotRight, bevelThickness, cornerCut);

        // 5. 本体の塗り
        SDL_Rect fillRect = inset(bevelRect, bevelThickness);
        drawPixelBlock(fillRect, mButtonColor, std::max(0, cornerCut - 1));

        // 6. 上部のドット状ハイライト（光沢）。押されている時は消す。
        if (!isPressed)
        {
            SDL_Rect shine = fillRect;
            shine.x += cornerCut + 1;
            shine.y += 1;
            shine.w -= (cornerCut + 1) * 2;
            shine.h = std::max(1, fillRect.h / 6);
            drawPixelBlock(shine, lighten(mButtonColor, 100), 0);
        }

        // 7. テキスト（影付き）
        SDL_Rect textDst;
        textDst.w = mTextW;
        textDst.h = mTextH;
        textDst.x = fillRect.x + (fillRect.w - mTextW) / 2;
        textDst.y = fillRect.y + (fillRect.h - mTextH) / 2;

        SDL_Rect shadowDst = textDst;
        shadowDst.x += 1;
        shadowDst.y += 1;
        SDL_RenderCopy(mRenderer, mShadowTexture, NULL, &shadowDst);
        SDL_RenderCopy(mRenderer, mTexture, NULL, &textDst);
    }

    void press()
    {
        isPressed = true;
        hierarchy = 0;
    }
    void release()
    {
        isPressed = false;
        hierarchy = 5;
    }

    // 関数へのポインタ
    void (*onClick)();

    bool isPressed = false;

private:
    // ---- 見た目パラメータ ----
    const int diffLevel = 1;
    const int outlineThickness = 2;
    const int bevelThickness = 2;
    const int cornerCut = 2; // 角を落としてドット感を出す量
    int hierarchy = 5;

    SDL_Renderer *mRenderer = nullptr;
    SDL_Texture *mTexture = nullptr;
    SDL_Texture *mShadowTexture = nullptr;
    int mTextW = 0, mTextH = 0;

    SDL_Rect mBaseRect{};
    SDL_Rect mButtonRect{};
    SDL_Color mButtonColor{};
    SDL_Color mTextColor{};

    // ---- ユーティリティ ----
    static SDL_Color makeColor(Uint8 r, Uint8 g, Uint8 b, Uint8 a)
    {
        SDL_Color c;
        c.r = r; c.g = g; c.b = b; c.a = a;
        return c;
    }

    static SDL_Color darken(SDL_Color c, int amount)
    {
        SDL_Color out = c;
        out.r = (Uint8)std::clamp(int(c.r) - amount, 0, 255);
        out.g = (Uint8)std::clamp(int(c.g) - amount, 0, 255);
        out.b = (Uint8)std::clamp(int(c.b) - amount, 0, 255);
        return out;
    }

    static SDL_Color lighten(SDL_Color c, int amount)
    {
        SDL_Color out = c;
        out.r = (Uint8)std::clamp(int(c.r) + amount, 0, 255);
        out.g = (Uint8)std::clamp(int(c.g) + amount, 0, 255);
        out.b = (Uint8)std::clamp(int(c.b) + amount, 0, 255);
        return out;
    }

    static SDL_Rect inset(SDL_Rect r, int amount)
    {
        return {r.x + amount, r.y + amount,
                std::max(0, r.w - amount * 2), std::max(0, r.h - amount * 2)};
    }

    // 角を階段状に落として四角を描く（ドット絵の角丸っぽい表現）
    void drawPixelBlock(SDL_Rect r, SDL_Color color, int cut)
    {
        SDL_SetRenderDrawColor(mRenderer, color.r, color.g, color.b, color.a);
        SDL_SetRenderDrawBlendMode(mRenderer,
            color.a < 255 ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE);

        if (cut <= 0 || r.w <= cut * 2 || r.h <= cut * 2)
        {
            SDL_RenderFillRect(mRenderer, &r);
            SDL_SetRenderDrawBlendMode(mRenderer, SDL_BLENDMODE_NONE);
            return;
        }

        // 中央の縦長部分
        SDL_Rect center = {r.x + cut, r.y, r.w - cut * 2, r.h};
        SDL_RenderFillRect(mRenderer, &center);

        // 段々に狭くなる横帯（左右）で角を落とす
        for (int i = 0; i < cut; i++)
        {
            SDL_Rect band = {r.x + i, r.y + cut - i, r.w - i * 2, 1};
            SDL_RenderFillRect(mRenderer, &band);
            SDL_Rect bandBottom = {r.x + i, r.y + r.h - 1 - (cut - i), r.w - i * 2, 1};
            SDL_RenderFillRect(mRenderer, &bandBottom);
        }
        SDL_SetRenderDrawBlendMode(mRenderer, SDL_BLENDMODE_NONE);
    }

    // 左上・右下で色を変えたベベル枠（凸/凹の立体感）
    void drawBevel(SDL_Rect r, SDL_Color topLeft, SDL_Color botRight, int thickness, int cut)
    {
        // まず全体を botRight 色のブロックとして下敷きにする
        drawPixelBlock(r, botRight, cut);

        // 上辺・左辺だけ topLeft 色で上書き（L字型）
        SDL_SetRenderDrawColor(mRenderer, topLeft.r, topLeft.g, topLeft.b, topLeft.a);
        SDL_Rect top = {r.x + cut, r.y, r.w - cut * 2, thickness};
        SDL_RenderFillRect(mRenderer, &top);
        SDL_Rect left = {r.x, r.y + cut, thickness, r.h - cut * 2};
        SDL_RenderFillRect(mRenderer, &left);
    }
};
=======
#pragma once

#include <string>
#include <functional>
#include <SDL.h>
#include <SDL_ttf.h>
#include <SDL_mixer.h>

#include "../Functions/Color.h"

class Button
{
public:
    Button() = default;

    ~Button()
    {
        cleanupTexture();
    }

    Button(const Button&) = delete;
    Button& operator=(const Button&) = delete;

    Button(Button&& other) noexcept
    {
        moveFrom(std::move(other));
    }

    Button& operator=(Button&& other) noexcept
    {
        if (this != &other)
        {
            cleanupTexture();
            moveFrom(std::move(other));
        }
        return *this;
    }

    void create(
        SDL_Renderer *renderer, 
        int x, int y, int w, int h, const std::string& text, TTF_Font *font, 
        SDL_Color buttonColor, SDL_Color textColor)
    {
        cleanupTexture();

        mRenderer = renderer;
        mButtonColor = buttonColor;
        mButtonRect = {x, y + diffLevel * hierarchy, w - diffLevel * hierarchy * 2, h - diffLevel * hierarchy * 2};

        if (mRenderer && font && !text.empty())
        {
            SDL_Surface *surface = TTF_RenderUTF8_Blended(font, text.c_str(), textColor);
            if (surface)
            {
                mTexture = SDL_CreateTextureFromSurface(mRenderer, surface);
                SDL_FreeSurface(surface);
            }
        }
    }

    void Draw()
    {
        if (!mRenderer) return;

        SDL_Color buffColor;
        buffColor.r = 100;
        buffColor.g = 100;
        buffColor.b = 100;
        buffColor.a = 255;
        SDL_Color diffColor;
        diffColor.r = (mButtonColor.r - buffColor.r) / (hierarchy + 2);
        diffColor.g = (mButtonColor.g - buffColor.g) / (hierarchy + 2);
        diffColor.b = (mButtonColor.b - buffColor.b) / (hierarchy + 2);
        SDL_Rect buffRect = mButtonRect;

        for (int i = 0; i < hierarchy; i++)
        {
            buffColor.r += diffColor.r;
            buffColor.g += diffColor.g;
            buffColor.b += diffColor.b;
            SDL_SetRenderDrawColor(mRenderer, buffColor.r, buffColor.g, buffColor.b, buffColor.a);
            SDL_RenderFillRect(mRenderer, &buffRect);
            buffRect.x += diffLevel;
            buffRect.y -= diffLevel;
        }
        buffRect.x += (padding - diffLevel);
        buffRect.y += (padding + diffLevel);
        buffRect.w -= padding * 2;
        buffRect.h -= padding * 2;
        SDL_SetRenderDrawColor(mRenderer, mButtonColor.r, mButtonColor.g, mButtonColor.b, mButtonColor.a);
        SDL_RenderFillRect(mRenderer, &buffRect);

        // 基準点からの開始位置, 貼り付ける基準点
        if (mTexture)
        {
            buffRect.x += padding;
            buffRect.y += padding;
            buffRect.w -= padding * 2;
            buffRect.h -= padding * 2;
            SDL_RenderCopy(mRenderer, mTexture, NULL, &buffRect);
        }
    }

    void press()
    {
        isPressed = true;
        hierarchy = 0;
    }

    void release()
    {
        isPressed = false;
        hierarchy = 5;
    }

    void trigger()
    {
        if (callback)
        {
            callback();
        }
        else if (onClick)
        {
            onClick();
        }
    }

    void setCallback(std::function<void()> cb)
    {
        callback = std::move(cb);
    }

    // 後方互換用関数ポインタ
    void (*onClick)() = nullptr;
    std::function<void()> callback;

    bool isPressed = false;

private:
    void cleanupTexture()
    {
        if (mTexture)
        {
            SDL_DestroyTexture(mTexture);
            mTexture = nullptr;
        }
    }

    void moveFrom(Button&& other) noexcept
    {
        mRenderer = other.mRenderer;
        mTexture = other.mTexture;
        mButtonRect = other.mButtonRect;
        mButtonColor = other.mButtonColor;
        isPressed = other.isPressed;
        hierarchy = other.hierarchy;
        onClick = other.onClick;
        callback = std::move(other.callback);

        other.mTexture = nullptr;
        other.mRenderer = nullptr;
    }

    const int padding = 5;
    const int diffLevel = 1;
    int hierarchy = 5;

    SDL_Renderer *mRenderer = nullptr;
    SDL_Texture *mTexture = nullptr;
    SDL_Rect mButtonRect{};
    SDL_Color mButtonColor{};
};
>>>>>>> unchunks/Rogueをポケダンに
