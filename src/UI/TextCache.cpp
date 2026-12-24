#include "UI/TextCache.h"

#include "Functions/Util.h"

TextCache& TextCache::Instance()
{
    static TextCache instance;
    return instance;
}

TTF_Font* TextCache::font(int _size, bool _bold)
{
    const int key = _size * 2 + (_bold ? 1 : 0);
    const auto it = mFonts.find(key);
    if (it != mFonts.end())
    {
        return it->second;
    }
    TTF_Font* loaded = TTF_OpenFont(resource_path(_bold ? "JF-Dot-K14B.ttf" : "JF-Dot-K14.ttf").c_str(), _size);
    mFonts[key] = loaded;
    return loaded;
}

int TextCache::width(const std::string& _text, int _size, bool _bold)
{
    int w = 0;
    if (TTF_Font* f = font(_size, _bold))
    {
        TTF_SizeUTF8(f, _text.c_str(), &w, nullptr);
    }
    return w;
}

int TextCache::draw(SDL_Renderer* _renderer, const std::string& _text, int _x, int _y, SDL_Color _color, int _size, bool _bold, Align _align, Uint8 _alpha)
{
    TTF_Font* f = font(_size, _bold);
    if (_renderer == nullptr || f == nullptr || _text.empty())
    {
        return 0;
    }
    const Uint32 now = SDL_GetTicks();
    const Uint32 rgb = (static_cast<Uint32>(_color.r) << 16) | (static_cast<Uint32>(_color.g) << 8) | _color.b;
    Entry& e = mEntries[Key(_text, rgb, _size * 2 + (_bold ? 1 : 0))];
    if (e.texture == nullptr)
    {
        // 14の倍数の大きさはドットがそろうので、にじませずに描く
        const bool crisp = _size % 14 == 0;
        const auto raster = [&](SDL_Color _c) {
            SDL_Surface* s = crisp ? TTF_RenderUTF8_Solid(f, _text.c_str(), _c) : TTF_RenderUTF8_Blended(f, _text.c_str(), _c);
            SDL_Surface* converted = s != nullptr ? SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0) : nullptr;
            SDL_FreeSurface(s);
            return converted;
        };
        SDL_Surface* face = raster({_color.r, _color.g, _color.b, 255});
        SDL_Surface* edge = raster({10, 12, 24, 255});
        if (face == nullptr || edge == nullptr)
        {
            SDL_FreeSurface(face);
            SDL_FreeSurface(edge);
            return 0;
        }
        const int o = _size >= 28 ? 2 : 1;
        SDL_Surface* out = SDL_CreateRGBSurfaceWithFormat(0, face->w + o * 2, face->h + o * 3, 32, SDL_PIXELFORMAT_ARGB8888);
        SDL_SetSurfaceBlendMode(edge, SDL_BLENDMODE_BLEND);
        SDL_SetSurfaceBlendMode(face, SDL_BLENDMODE_BLEND);
        for (int dy = 0; dy <= 3; ++dy)
        {
            for (int dx = 0; dx <= 2; ++dx)
            {
                SDL_Rect dst = {dx * o, dy * o, edge->w, edge->h};
                SDL_BlitSurface(edge, nullptr, out, &dst);
            }
        }
        SDL_Rect dst = {o, o, face->w, face->h};
        SDL_BlitSurface(face, nullptr, out, &dst);
        e.texture = SDL_CreateTextureFromSurface(_renderer, out);
        SDL_SetTextureBlendMode(e.texture, SDL_BLENDMODE_BLEND);
        e.w = out->w;
        e.h = out->h;
        SDL_FreeSurface(face);
        SDL_FreeSurface(edge);
        SDL_FreeSurface(out);
    }
    e.lastUsed = now;
    SDL_SetTextureAlphaMod(e.texture, _alpha);
    const SDL_Rect dst = {_align == LEFT ? _x : _align == CENTER ? _x - e.w / 2 : _x - e.w, _y, e.w, e.h};
    SDL_RenderCopy(_renderer, e.texture, nullptr, &dst);
    const int drawn = e.w;
    sweep(now);
    return drawn;
}

void TextCache::sweep(Uint32 _now)
{
    if (_now - mLastSweep <= 2000)
    {
        return;
    }
    mLastSweep = _now;
    const auto drop = [_now](auto& _entries) {
        for (auto it = _entries.begin(); it != _entries.end();)
        {
            if (_now - it->second.lastUsed > 4000)
            {
                SDL_DestroyTexture(it->second.texture);
                it = _entries.erase(it);
            }
            else
            {
                ++it;
            }
        }
    };
    drop(mEntries);
    drop(mStamps);
}

const TextCache::Entry& TextCache::stampEntry(SDL_Renderer* _renderer, TTF_Font* _font, const std::string& _text)
{
    const Uint32 now = SDL_GetTicks();
    sweep(now);
    Entry& e = mStamps[StampKey(_font, TTF_FontHeight(_font), _text)];
    e.lastUsed = now;
    if (e.texture == nullptr)
    {
        if (SDL_Surface* surface = TTF_RenderUTF8_Blended(_font, _text.c_str(), {255, 255, 255, 255}))
        {
            e.texture = SDL_CreateTextureFromSurface(_renderer, surface);
            SDL_SetTextureBlendMode(e.texture, SDL_BLENDMODE_BLEND);
            e.w = surface->w;
            e.h = surface->h;
            SDL_FreeSurface(surface);
        }
    }
    return e;
}

SDL_Point TextCache::stampSize(SDL_Renderer* _renderer, TTF_Font* _font, const std::string& _text)
{
    if (_renderer == nullptr || _font == nullptr || _text.empty())
    {
        return {0, 0};
    }
    const Entry& e = stampEntry(_renderer, _font, _text);
    return {e.w, e.h};
}

void TextCache::stamp(SDL_Renderer* _renderer, TTF_Font* _font, const std::string& _text, int _x, int _y, SDL_Color _color, Uint8 _alpha)
{
    if (_renderer == nullptr || _font == nullptr || _text.empty())
    {
        return;
    }
    const Entry& e = stampEntry(_renderer, _font, _text);
    if (e.texture == nullptr)
    {
        return;
    }
    SDL_SetTextureColorMod(e.texture, _color.r, _color.g, _color.b);
    SDL_SetTextureAlphaMod(e.texture, static_cast<Uint8>(_alpha * _color.a / 255));
    const SDL_Rect dst = {_x, _y, e.w, e.h};
    SDL_RenderCopy(_renderer, e.texture, nullptr, &dst);
}

void TextCache::stampShadowed(SDL_Renderer* _renderer, TTF_Font* _font, const std::string& _text, int _x, int _y, SDL_Color _color, Uint8 _alpha, int _offset)
{
    stamp(_renderer, _font, _text, _x + _offset, _y + _offset, {0, 0, 0, 255}, _alpha);
    stamp(_renderer, _font, _text, _x, _y, _color, _alpha);
}

int TextCache::drawWrapped(SDL_Renderer* _renderer, const std::string& _text, int _x, int _y, SDL_Color _color, int _size, int _maxWidth, int _lineHeight)
{
    std::vector<std::string>& lines = mWrapped[std::make_tuple(_text, _size, _maxWidth)];
    if (lines.empty() && !_text.empty())
    {
        std::string line;
        for (size_t i = 0; i < _text.size();)
        {
            const unsigned char head = static_cast<unsigned char>(_text[i]);
            const size_t bytes = head < 0x80 ? 1 : head < 0xE0 ? 2 : head < 0xF0 ? 3 : 4;
            const std::string glyph = _text.substr(i, bytes);
            i += bytes;
            // 句読点や閉じかっこは行頭に置かない
            const bool hanging = glyph == "、" || glyph == "。" || glyph == "」" || glyph == "！" || glyph == "？" || glyph == "…";
            if (glyph == "\n" || (!hanging && width(line + glyph, _size) > _maxWidth))
            {
                lines.push_back(line);
                line.clear();
            }
            if (glyph != "\n" && !(line.empty() && glyph == " "))
            {
                line += glyph;
            }
        }
        lines.push_back(line);
    }
    for (size_t i = 0; i < lines.size(); ++i)
    {
        draw(_renderer, lines[i], _x, _y + static_cast<int>(i) * _lineHeight, _color, _size);
    }
    return static_cast<int>(lines.size());
}

void TextCache::clear()
{
    mWrapped.clear();
    for (auto& entry : mEntries)
    {
        SDL_DestroyTexture(entry.second.texture);
    }
    mEntries.clear();
    for (auto& entry : mStamps)
    {
        SDL_DestroyTexture(entry.second.texture);
    }
    mStamps.clear();
    for (auto& entry : mFonts)
    {
        if (entry.second != nullptr)
        {
            TTF_CloseFont(entry.second);
        }
    }
    mFonts.clear();
}

void fillRect(SDL_Renderer* _renderer, int _x, int _y, int _w, int _h, SDL_Color _color)
{
    if (_w <= 0 || _h <= 0)
    {
        return;
    }
    SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(_renderer, _color.r, _color.g, _color.b, _color.a);
    const SDL_Rect r = {_x, _y, _w, _h};
    SDL_RenderFillRect(_renderer, &r);
}

void drawGlassPanel(SDL_Renderer* _renderer, const SDL_Rect& _rect, SDL_Color _border, Uint8 _alpha)
{
    const int x = _rect.x, y = _rect.y, w = _rect.w, h = _rect.h;
    // 角を1段落としたドット絵風の形
    fillRect(_renderer, x + 2, y, w - 4, h, {12, 16, 32, _alpha});
    fillRect(_renderer, x, y + 2, 2, h - 4, {12, 16, 32, _alpha});
    fillRect(_renderer, x + w - 2, y + 2, 2, h - 4, {12, 16, 32, _alpha});
    fillRect(_renderer, x + 2, y, w - 4, 2, _border);
    fillRect(_renderer, x + 2, y + h - 2, w - 4, 2, {static_cast<Uint8>(_border.r / 2), static_cast<Uint8>(_border.g / 2), static_cast<Uint8>(_border.b / 2), _border.a});
    fillRect(_renderer, x, y + 2, 2, h - 4, _border);
    fillRect(_renderer, x + w - 2, y + 2, 2, h - 4, {static_cast<Uint8>(_border.r / 2), static_cast<Uint8>(_border.g / 2), static_cast<Uint8>(_border.b / 2), _border.a});
    fillRect(_renderer, x + 4, y + 3, w - 8, 1, {255, 255, 255, 34});
}
