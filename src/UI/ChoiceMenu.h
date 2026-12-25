#pragma once

#include <string>
#include <vector>

#include <SDL.h>

/// @brief ダンジョンの中で、いくつかのうちから1つを選ばせる画面（もらい火・寄り道の場所）
class ChoiceMenu
{
public:
    struct Option
    {
        std::string title;
        std::string detail;
        std::string note;               // 右端に添える短い字（値段や段階）
        SDL_Color color{255, 222, 105, 255};
        bool enabled = true;
    };

    enum class Style
    {
        LIST,   // 縦に並べる
        CARDS   // もらい火の札を横に並べる
    };

    static constexpr int NONE = -1;
    static constexpr int CANCEL = -2;

    bool isOpen() const { return mOpen; }
    /// @param _cancelable 選ばずに閉じられるか
    void open(Style _style, const std::string& _title, const std::string& _lead, std::vector<Option> _options, bool _cancelable);
    void close() { mOpen = false; }

    /// @brief 選んだ番号を返す。まだなら NONE、選ばずに閉じたら CANCEL
    int handleInput(const SDL_Event& _event);
    void render(SDL_Renderer* _renderer) const;

private:
    void move(int _step);
    void renderCards(SDL_Renderer* _renderer) const;
    void renderList(SDL_Renderer* _renderer) const;

    bool mOpen = false;
    bool mCancelable = false;
    Style mStyle = Style::LIST;
    std::string mTitle;
    std::string mLead;
    std::vector<Option> mOptions;
    int mSelected = 0;
    Uint32 mOpenedAt = 0;
};
