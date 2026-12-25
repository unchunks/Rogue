#include "UI/ChoiceMenu.h"

#include <algorithm>
#include <cmath>

#include "Core/AudioSystem.h"
#include "GenerateDungeon/Const.h"
#include "UI/TextCache.h"

namespace
{
constexpr Uint32 GUARD_MS = 260;    // 開いた直後の押し間違いを拾わない
constexpr SDL_Color GOLD = {255, 222, 105, 255};
constexpr SDL_Color WHITE = {245, 248, 255, 255};
constexpr SDL_Color SUB = {184, 202, 228, 255};
constexpr SDL_Color DIM = {128, 138, 164, 255};

SDL_Color shade(SDL_Color _c, float _k)
{
    const auto channel = [&](Uint8 _v) { return static_cast<Uint8>(std::clamp(_v * _k, 0.0f, 255.0f)); };
    return {channel(_c.r), channel(_c.g), channel(_c.b), _c.a};
}

/// @brief ゆれる火を、ドットで描く
void drawFlame(SDL_Renderer* _renderer, int _cx, int _bottom, int _dot, SDL_Color _color, float _time)
{
    static const char* const SHAPE[] = {
        "......1......",
        ".....11......",
        ".....111.....",
        "....1121.....",
        "...112211....",
        "...1122211.1.",
        ".1.11222211..",
        "..1122232211.",
        ".11222332211.",
        ".11223332221.",
        ".11223333221.",
        "..122333321..",
        "...1123321...",
    };
    constexpr int ROWS = 13, COLS = 13;
    for (int row = 0; row < ROWS; ++row)
    {
        const float sway = std::sin(_time * 5.0f + row * 0.55f) * (ROWS - row) * 0.09f;
        for (int col = 0; col < COLS; ++col)
        {
            const char c = SHAPE[row][col];
            if (c == '.')
            {
                continue;
            }
            const SDL_Color tone = c == '1' ? shade(_color, 0.78f) : c == '2' ? shade(_color, 1.12f) : SDL_Color{255, 250, 222, 255};
            const int x = _cx + static_cast<int>(std::lround((col - COLS / 2 + sway) * _dot)) - _dot / 2;
            fillRect(_renderer, x, _bottom - (ROWS - row) * _dot, _dot, _dot, tone);
        }
    }
}
} // namespace

void ChoiceMenu::open(Style _style, const std::string& _title, const std::string& _lead, std::vector<Option> _options, bool _cancelable)
{
    mOpen = true;
    mStyle = _style;
    mTitle = _title;
    mLead = _lead;
    mOptions = std::move(_options);
    mCancelable = _cancelable;
    mSelected = 0;
    while (mSelected + 1 < static_cast<int>(mOptions.size()) && !mOptions[static_cast<size_t>(mSelected)].enabled)
    {
        ++mSelected;
    }
    mOpenedAt = SDL_GetTicks();
}

void ChoiceMenu::move(int _step)
{
    const int count = static_cast<int>(mOptions.size());
    if (count > 0)
    {
        mSelected = (mSelected + _step + count) % count;
        AudioSystem::Instance().Play("ui_cursor");
    }
}

int ChoiceMenu::handleInput(const SDL_Event& _event)
{
    // 歩いてきたキーの押しっぱなしで選んでしまわないように、キーリピートは無視する
    if (!mOpen || _event.type != SDL_KEYDOWN || _event.key.repeat != 0)
    {
        return NONE;
    }
    bool decide = false;
    switch (_event.key.keysym.sym)
    {
    case SDLK_UP:
    case SDLK_LEFT:
    case SDLK_w:
    case SDLK_a:
        move(-1);
        return NONE;
    case SDLK_DOWN:
    case SDLK_RIGHT:
    case SDLK_s:
    case SDLK_d:
        move(1);
        return NONE;
    case SDLK_1:
    case SDLK_2:
    case SDLK_3:
    case SDLK_4:
    case SDLK_5:
    {
        const int index = _event.key.keysym.sym - SDLK_1;
        if (index < static_cast<int>(mOptions.size()) && index != mSelected)
        {
            mSelected = index;
            AudioSystem::Instance().Play("ui_cursor");
            return NONE;
        }
        decide = index == mSelected;
        break;
    }
    case SDLK_RETURN:
    case SDLK_KP_ENTER:
    case SDLK_SPACE:
    case SDLK_z:
        decide = true;
        break;
    case SDLK_ESCAPE:
    case SDLK_x:
        if (mCancelable)
        {
            close();
            AudioSystem::Instance().Play("ui_cancel");
            return CANCEL;
        }
        return NONE;
    default:
        return NONE;
    }
    if (!decide || SDL_GetTicks() - mOpenedAt < GUARD_MS)
    {
        return NONE;
    }
    if (!mOptions[static_cast<size_t>(mSelected)].enabled)
    {
        AudioSystem::Instance().Play("ui_denied");
        return NONE;
    }
    close();
    return mSelected;
}

void ChoiceMenu::render(SDL_Renderer* _renderer) const
{
    if (!mOpen || mOptions.empty())
    {
        return;
    }
    fillRect(_renderer, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {4, 7, 18, 120});
    if (mStyle == Style::CARDS)
    {
        renderCards(_renderer);
    }
    else
    {
        renderList(_renderer);
    }
}

void ChoiceMenu::renderCards(SDL_Renderer* _renderer) const
{
    constexpr int W = 276, H = 256, GAP = 16, TOP = 190;
    TextCache& text = TextCache::Instance();
    const int count = static_cast<int>(mOptions.size());
    const int left = (SCREEN_WIDTH - count * W - (count - 1) * GAP) / 2;
    const float time = SDL_GetTicks() * 0.001f;

    text.draw(_renderer, mTitle, SCREEN_WIDTH / 2, TOP - 78, GOLD, 28, true, TextCache::CENTER);
    text.draw(_renderer, mLead, SCREEN_WIDTH / 2, TOP - 34, WHITE, 14, false, TextCache::CENTER);
    for (int i = 0; i < count; ++i)
    {
        const Option& option = mOptions[static_cast<size_t>(i)];
        const bool selected = i == mSelected;
        const int x = left + i * (W + GAP), y = TOP - (selected ? 8 : 0);
        const SDL_Color border = selected ? option.color : shade(option.color, 0.55f);
        drawGlassPanel(_renderer, {x, y, W, H}, {border.r, border.g, border.b, 245}, selected ? 238 : 205);
        fillRect(_renderer, x + 5, y + 5, W - 10, 108, {option.color.r, option.color.g, option.color.b, static_cast<Uint8>(selected ? 46 : 20)});
        drawFlame(_renderer, x + W / 2, y + 104, 7, selected ? option.color : shade(option.color, 0.72f), time + i * 1.7f);
        text.draw(_renderer, std::to_string(i + 1), x + 14, y + 10, selected ? GOLD : SUB, 14, true);
        text.draw(_renderer, option.note, x + W - 14, y + 10, selected ? WHITE : SUB, 14, false, TextCache::RIGHT);
        text.draw(_renderer, option.title, x + W / 2, y + 122, selected ? option.color : WHITE, 28, true, TextCache::CENTER);
        text.drawWrapped(_renderer, option.detail, x + 16, y + 166, selected ? WHITE : SUB, 14, W - 32, 21);
    }
    text.draw(_renderer, "[←][→]えらぶ   [Enter]うけとる", SCREEN_WIDTH / 2, TOP + H + 20, SUB, 14, false, TextCache::CENTER);
}

void ChoiceMenu::renderList(SDL_Renderer* _renderer) const
{
    constexpr int W = 580, ROW_H = 56, HEAD = 78, FOOT = 34;
    TextCache& text = TextCache::Instance();
    const int count = static_cast<int>(mOptions.size());
    const int h = HEAD + count * ROW_H + FOOT;
    const int x = (SCREEN_WIDTH - W) / 2, y = std::max(40, (SCREEN_HEIGHT - h) / 2 - 20);
    drawGlassPanel(_renderer, {x, y, W, h}, {214, 186, 120, 240}, 232);
    text.draw(_renderer, mTitle, x + 20, y + 12, GOLD, 28, true);
    text.draw(_renderer, mLead, x + 22, y + 48, WHITE);
    for (int i = 0; i < count; ++i)
    {
        const Option& option = mOptions[static_cast<size_t>(i)];
        const bool selected = i == mSelected;
        const int top = y + HEAD + i * ROW_H;
        fillRect(_renderer, x + 12, top, W - 24, ROW_H - 6, selected ? SDL_Color{58, 76, 118, 240} : SDL_Color{22, 30, 52, 190});
        if (selected)
        {
            fillRect(_renderer, x + 12, top, 4, ROW_H - 6, option.enabled ? option.color : DIM);
        }
        text.draw(_renderer, std::to_string(i + 1), x + 34, top + 16, option.enabled ? GOLD : DIM, 14, true, TextCache::CENTER);
        text.draw(_renderer, option.title, x + 54, top + 7, !option.enabled ? DIM : selected ? option.color : WHITE, 14, true);
        text.draw(_renderer, option.detail, x + 54, top + 27, option.enabled ? SUB : DIM);
        text.draw(_renderer, option.note, x + W - 26, top + 7, option.enabled ? GOLD : DIM, 14, true, TextCache::RIGHT);
    }
    text.draw(_renderer, mCancelable ? "[↑][↓]えらぶ   [Enter]きめる   [Esc]やめる" : "[↑][↓]えらぶ   [Enter]きめる", x + W / 2, y + h - 26, SUB, 14, false, TextCache::CENTER);
}
