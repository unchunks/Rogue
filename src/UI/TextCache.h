#pragma once

#include <map>
#include <string>
#include <tuple>
#include <vector>

#include <SDL.h>
#include <SDL_ttf.h>

/// @brief 文字列の描画結果を使い回す。毎フレームのラスタライズを避けるためのキャッシュ
class TextCache
{
public:
    enum Align { LEFT, CENTER, RIGHT };

    static TextCache& Instance();

    /// @brief ドットフォント（通常・太字）を大きさ別に得る
    TTF_Font* font(int _size, bool _bold = false);

    /// @brief 縁取り付きで描き、横幅を返す
    int draw(SDL_Renderer* _renderer, const std::string& _text, int _x, int _y, SDL_Color _color,
             int _size = 14, bool _bold = false, Align _align = LEFT, Uint8 _alpha = 255);
    int width(const std::string& _text, int _size = 14, bool _bold = false);
    /// @brief 横幅で折り返して描き、行数を返す
    int drawWrapped(SDL_Renderer* _renderer, const std::string& _text, int _x, int _y, SDL_Color _color, int _size, int _maxWidth, int _lineHeight);

    /// @brief レンダラーを破棄する前に呼ぶ
    void clear();

private:
    struct Entry
    {
        SDL_Texture* texture = nullptr;
        int w = 0;
        int h = 0;
        Uint32 lastUsed = 0;
    };
    using Key = std::tuple<std::string, Uint32, int>;

    std::map<int, TTF_Font*> mFonts;
    std::map<Key, Entry> mEntries;
    std::map<std::tuple<std::string, int, int>, std::vector<std::string>> mWrapped;
    Uint32 mLastSweep = 0;
};

/// @brief ドット絵風の半透明パネル
void drawGlassPanel(SDL_Renderer* _renderer, const SDL_Rect& _rect, SDL_Color _border = {120, 160, 220, 200}, Uint8 _alpha = 165);
void fillRect(SDL_Renderer* _renderer, int _x, int _y, int _w, int _h, SDL_Color _color);
