#include "UI/Log.h"
#include <algorithm>

constexpr SDL_Rect Log::logRect;

Log::Log()
{
    // なぜか指定したフォントより1大きくなる
    fontN = TTF_OpenFont(resource_path("JF-Dot-K14.ttf").c_str(), FONT_SIZE - 1);
    texts.resize(0);
}

Log::~Log()
{
    TTF_CloseFont(fontN);
}

void Log::addText(std::string _text)
{
    // SDL_Log("%s", _text.c_str());

    texts.push_back(_text);
    if (static_cast<int>(texts.size()) > LINE_NUM)
    {
        texts.erase(texts.begin());
    }
}

SDL_Color Log::darken(SDL_Color c, int amount)
{
    SDL_Color out = c;
    out.r = (Uint8)std::clamp(int(c.r) - amount, 0, 255);
    out.g = (Uint8)std::clamp(int(c.g) - amount, 0, 255);
    out.b = (Uint8)std::clamp(int(c.b) - amount, 0, 255);
    return out;
}

SDL_Color Log::lighten(SDL_Color c, int amount)
{
    SDL_Color out = c;
    out.r = (Uint8)std::clamp(int(c.r) + amount, 0, 255);
    out.g = (Uint8)std::clamp(int(c.g) + amount, 0, 255);
    out.b = (Uint8)std::clamp(int(c.b) + amount, 0, 255);
    return out;
}

// 角を階段状に落として四角を塗る（ドット絵風の角欠け表現）
void Log::drawPixelBlock(SDL_Renderer *renderer, SDL_Rect r, SDL_Color color, int cut)
{
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_SetRenderDrawBlendMode(renderer, color.a < 255 ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE);

    if (cut <= 0 || r.w <= cut * 2 || r.h <= cut * 2)
    {
        SDL_RenderFillRect(renderer, &r);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        return;
    }

    SDL_Rect center = {r.x + cut, r.y, r.w - cut * 2, r.h};
    SDL_RenderFillRect(renderer, &center);

    for (int i = 0; i < cut; i++)
    {
        SDL_Rect bandTop = {r.x + i, r.y + cut - i, r.w - i * 2, 1};
        SDL_RenderFillRect(renderer, &bandTop);
        SDL_Rect bandBottom = {r.x + i, r.y + r.h - 1 - (cut - i), r.w - i * 2, 1};
        SDL_RenderFillRect(renderer, &bandBottom);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

// RPG風ログウィンドウの角飾り（小さな階段状のドット）
void Log::drawCornerOrnaments(SDL_Renderer *renderer, SDL_Rect r, SDL_Color color, int size)
{
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_SetRenderDrawBlendMode(renderer, color.a < 255 ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE);

    auto drawCorner = [&](int cx, int cy, int dx, int dy)
    {
        for (int i = 0; i < size; i++)
        {
            SDL_Rect px = {cx + dx * i * 2, cy + dy * i * 2, 2, 2};
            SDL_RenderFillRect(renderer, &px);
        }
    };
    drawCorner(r.x + 2, r.y + 2, 1, 0);
    drawCorner(r.x + 2, r.y + 2, 0, 1);
    drawCorner(r.x + r.w - 4, r.y + 2, -1, 0);
    drawCorner(r.x + r.w - 4, r.y + 2, 0, 1);
    drawCorner(r.x + 2, r.y + r.h - 4, 1, 0);
    drawCorner(r.x + 2, r.y + r.h - 4, 0, -1);
    drawCorner(r.x + r.w - 4, r.y + r.h - 4, -1, 0);
    drawCorner(r.x + r.w - 4, r.y + r.h - 4, 0, -1);

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

void Log::drawPanel(SDL_Renderer *renderer)
{
    SDL_Rect r = logRect;

    // 1. 外側アウトライン（濃色）
    SDL_Color outline = {16, 14, 20, 220};
    drawPixelBlock(renderer, r, outline, CORNER_CUT);

    // 2. ベベル層（上辺だけ明るくして立体感を出す）
    SDL_Rect bevelRect = {r.x + OUTLINE_THICKNESS, r.y + OUTLINE_THICKNESS,
                           r.w - OUTLINE_THICKNESS * 2, r.h - OUTLINE_THICKNESS * 2};
    SDL_Color baseColor = {20, 18, 26, 190};
    SDL_Color bevelLight = lighten(baseColor, 45);
    SDL_Color bevelDark = darken(baseColor, 10);

    drawPixelBlock(renderer, bevelRect, bevelDark, std::max(0, CORNER_CUT - 1));

    SDL_SetRenderDrawColor(renderer, bevelLight.r, bevelLight.g, bevelLight.b, bevelLight.a);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_Rect topLine = {bevelRect.x + CORNER_CUT, bevelRect.y,
                         bevelRect.w - CORNER_CUT * 2, BEVEL_THICKNESS};
    SDL_RenderFillRect(renderer, &topLine);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    // 3. 本体の塗り（元の黒半透明の代わりに、少し色味を持たせた半透明パネル）
    SDL_Rect fillRect = {bevelRect.x + BEVEL_THICKNESS, bevelRect.y + BEVEL_THICKNESS,
                          bevelRect.w - BEVEL_THICKNESS * 2, bevelRect.h - BEVEL_THICKNESS * 2};
    drawPixelBlock(renderer, fillRect, baseColor, std::max(0, CORNER_CUT - 2));

    // 4. 四隅の飾りドット
    drawCornerOrnaments(renderer, r, lighten(baseColor, 110), CORNER_ORNAMENT / 2);
}

void Log::render(SDL_Renderer *renderer)
{
    drawPanel(renderer);

    if (texts.empty())
        return;

    // パネルの縁（アウトライン+ベベル）の分だけ内側にオフセットしてテキストを描く
    const int panelInset = OUTLINE_THICKNESS + BEVEL_THICKNESS;

    SDL_Rect rect = {
        logRect.x + panelInset + LOG_SIDE_PADDIG,
        logRect.y + panelInset,
        0,
        0};

    int index = 0;
    int count = static_cast<int>(texts.size());
    for (const auto &text : texts)
    {
        // SDL_Log("%s", text.c_str());
        SDL_Surface *surface = TTF_RenderUTF8_Blended(fontN, text.c_str(), {255, 255, 255, 255});
        if (surface == NULL)
        {
            SDL_Log("TTF_RenderUTF8_Blended failed: %s", TTF_GetError());
            index++;
            continue;
        }
        SDL_Surface *shadowSurface = TTF_RenderUTF8_Blended(fontN, text.c_str(), {0, 0, 0, 255});

        SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
        SDL_Texture *shadowTexture = SDL_CreateTextureFromSurface(renderer, shadowSurface);

        rect.y += LINE_PADDING;
        rect.w = surface->w;
        rect.h = surface->h;

        // 古い行ほど薄く、新しい行ほどはっきり見えるようにフェードさせる
        int distFromNewest = count - 1 - index;
        Uint8 alpha = static_cast<Uint8>(std::clamp(255 - distFromNewest * 35, 90, 255));

        SDL_Rect shadowRect = rect;
        shadowRect.x += 1;
        shadowRect.y += 1;

        SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
        SDL_SetTextureBlendMode(shadowTexture, SDL_BLENDMODE_BLEND);
        SDL_SetTextureAlphaMod(texture, alpha);
        SDL_SetTextureAlphaMod(shadowTexture, alpha);

        SDL_RenderCopy(renderer, shadowTexture, NULL, &shadowRect);
        SDL_RenderCopy(renderer, texture, NULL, &rect);

        SDL_FreeSurface(surface);
        SDL_FreeSurface(shadowSurface);
        SDL_DestroyTexture(texture);
        SDL_DestroyTexture(shadowTexture);

        rect.y += rect.h;
        index++;
    }
}

void Log::reset()
{
    texts.clear();
}

void Log::SubscribeTo(EventBus& bus)
{
    bus.Subscribe<LogMessageEvent>([this](const LogMessageEvent& evt) {
        this->addText(evt.message);
    });
}
