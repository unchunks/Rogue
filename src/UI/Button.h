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
