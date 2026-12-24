#include "UI/ItemMenu.h"

#include <algorithm>
#include <vector>

#include "Core/AudioSystem.h"
#include "Functions/Util.h"
#include "GenerateDungeon/Const.h"
#include "GenerateDungeon/Item.h"

ItemMenu::ItemMenu() = default;

ItemMenu::~ItemMenu()
{
    if (mFont != nullptr)
    {
        TTF_CloseFont(mFont);
        mFont = nullptr;
    }
    if (mSmallFont != nullptr)
    {
        TTF_CloseFont(mSmallFont);
        mSmallFont = nullptr;
    }
}

void ItemMenu::open()
{
    mOpen = true;
    mSelectedIndex = 0;
    mScrollOffset = 0;
    AudioSystem::Instance().Play("ui_open");
}

void ItemMenu::close()
{
    mOpen = false;
}

void ItemMenu::ensureFontLoaded()
{
    if (mTriedLoadFont)
    {
        return;
    }
    mTriedLoadFont = true;
    mFont = TTF_OpenFont(resource_path("JF-Dot-K14.ttf").c_str(), 18);
    mSmallFont = TTF_OpenFont(resource_path("JF-Dot-K14.ttf").c_str(), 15);
}

void ItemMenu::clampSelection(int _itemCount)
{
    if (_itemCount <= 0)
    {
        mSelectedIndex = 0;
        mScrollOffset = 0;
        return;
    }
    if (mSelectedIndex < 0)
    {
        mSelectedIndex = 0;
    }
    if (mSelectedIndex >= _itemCount)
    {
        mSelectedIndex = _itemCount - 1;
    }
    if (mSelectedIndex < mScrollOffset)
    {
        mScrollOffset = mSelectedIndex;
    }
    if (mSelectedIndex >= mScrollOffset + MAX_VISIBLE_ROWS)
    {
        mScrollOffset = mSelectedIndex - MAX_VISIBLE_ROWS + 1;
    }
    const int maxOffset = std::max(0, _itemCount - MAX_VISIBLE_ROWS);
    mScrollOffset = std::clamp(mScrollOffset, 0, maxOffset);
}

void ItemMenu::drawText(SDL_Renderer* _renderer, const std::string& _text, int _x, int _y, SDL_Color _color)
{
    TTF_Font* font = mFont ? mFont : mSmallFont;
    if (_renderer == nullptr || font == nullptr || _text.empty())
    {
        return;
    }

    SDL_Surface* shadowSurf = TTF_RenderUTF8_Blended(font, _text.c_str(), {0, 0, 0, 255});
    if (shadowSurf != nullptr)
    {
        SDL_Texture* shadowTex = SDL_CreateTextureFromSurface(_renderer, shadowSurf);
        if (shadowTex != nullptr)
        {
            SDL_Rect shadowDst = {_x + 1, _y + 1, shadowSurf->w, shadowSurf->h};
            SDL_RenderCopy(_renderer, shadowTex, nullptr, &shadowDst);
            SDL_DestroyTexture(shadowTex);
        }
        SDL_FreeSurface(shadowSurf);
    }

    SDL_Surface* surface = TTF_RenderUTF8_Blended(font, _text.c_str(), _color);
    if (surface == nullptr)
    {
        return;
    }
    SDL_Texture* tex = SDL_CreateTextureFromSurface(_renderer, surface);
    if (tex != nullptr)
    {
        SDL_Rect dst = {_x, _y, surface->w, surface->h};
        SDL_RenderCopy(_renderer, tex, nullptr, &dst);
        SDL_DestroyTexture(tex);
    }
    SDL_FreeSurface(surface);
}

ItemMenu::MenuResult ItemMenu::handleInput(const SDL_Event& _event, const ItemInventory& _inventory)
{
    MenuResult result;
    if (!mOpen || _event.type != SDL_KEYDOWN)
    {
        return result;
    }

    const std::vector<ITEM_TYPE> owned = _inventory.getOwnedTypes();
    const int count = static_cast<int>(owned.size());
    clampSelection(count);

    switch (_event.key.keysym.sym)
    {
    case SDLK_UP:
    case SDLK_w:
        if (count > 0)
        {
            mSelectedIndex = (mSelectedIndex - 1 + count) % count;
            clampSelection(count);
            AudioSystem::Instance().Play("ui_cursor");
        }
        break;

    case SDLK_DOWN:
    case SDLK_s:
        if (count > 0)
        {
            mSelectedIndex = (mSelectedIndex + 1) % count;
            clampSelection(count);
            AudioSystem::Instance().Play("ui_cursor");
        }
        break;

    case SDLK_RETURN:
    case SDLK_KP_ENTER:
    case SDLK_z:
        if (count > 0)
        {
            result.action = Action::USE_ITEM;
            result.itemType = owned[mSelectedIndex];
        }
        break;

    case SDLK_d:
    case SDLK_BACKSPACE:
    case SDLK_DELETE:
        if (count > 0)
        {
            result.action = Action::DROP_ITEM;
            result.itemType = owned[mSelectedIndex];
        }
        break;

    case SDLK_x:
    case SDLK_ESCAPE:
    case SDLK_i:
        if (_event.key.repeat != 0)
        {
            break; // 開いたキーを押し続けても閉じないようにする
        }
        close();
        AudioSystem::Instance().Play("ui_cancel");
        result.action = Action::CLOSED;
        break;

    default:
        break;
    }

    return result;
}

void ItemMenu::render(SDL_Renderer* _renderer, const ItemInventory& _inventory)
{
    if (!mOpen || _renderer == nullptr)
    {
        return;
    }

    ensureFontLoaded();
    if (mFont == nullptr)
    {
        return;
    }

    const std::vector<ITEM_TYPE> owned = _inventory.getOwnedTypes();
    const int totalTypes = static_cast<int>(owned.size());
    clampSelection(totalTypes);

    // ウィンドウ矩形（上HUDと下SkillHud/Logの間に収まるサイズ）
    constexpr int WIN_X = 118;
    constexpr int WIN_Y = 86;
    constexpr int WIN_W = 760;
    constexpr int WIN_H = 428;
    constexpr int ROW_H = 34;
    constexpr int LIST_TOP = WIN_Y + 52;

    SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_BLEND);

    // 背景パネル
    SDL_Rect outerRect = {WIN_X, WIN_Y, WIN_W, WIN_H};
    SDL_SetRenderDrawColor(_renderer, 18, 24, 42, 240);
    SDL_RenderFillRect(_renderer, &outerRect);

    // 枠線（二重枠）
    SDL_SetRenderDrawColor(_renderer, 130, 175, 245, 255);
    SDL_RenderDrawRect(_renderer, &outerRect);
    SDL_Rect innerBorder = {WIN_X + 3, WIN_Y + 3, WIN_W - 6, WIN_H - 6};
    SDL_SetRenderDrawColor(_renderer, 70, 100, 160, 255);
    SDL_RenderDrawRect(_renderer, &innerBorder);

    const SDL_Color goldColor = {255, 215, 0, 255};
    const SDL_Color whiteColor = {255, 255, 255, 255};
    const SDL_Color dimColor = {175, 190, 215, 255};
    const SDL_Color cyanColor = {135, 225, 255, 255};

    // ヘッダ
    const std::string title =
        "もちもの   (バッグ: " + std::to_string(_inventory.getUsedCapacity()) +
        "/" + std::to_string(_inventory.getCapacity()) + ")";
    drawText(_renderer, title, WIN_X + 20, WIN_Y + 14, goldColor);

    if (mScrollOffset > 0)
    {
        drawText(_renderer, "▲", WIN_X + WIN_W - 36, WIN_Y + 14, cyanColor);
    }

    // 区切り線（ヘッダ下）
    SDL_SetRenderDrawColor(_renderer, 85, 115, 175, 220);
    SDL_Rect headerLine = {WIN_X + 14, LIST_TOP - 8, WIN_W - 28, 2};
    SDL_RenderFillRect(_renderer, &headerLine);

    if (totalTypes == 0)
    {
        drawText(_renderer, "もちものが ありません", WIN_X + 36, LIST_TOP + 24, dimColor);
    }
    else
    {
        const int visibleCount = std::min(MAX_VISIBLE_ROWS, totalTypes - mScrollOffset);
        for (int row = 0; row < visibleCount; ++row)
        {
            const int idx = mScrollOffset + row;
            const ITEM_TYPE type = owned[idx];
            const int itemCount = _inventory.getCount(type);
            const bool selected = (idx == mSelectedIndex);
            const int rowY = LIST_TOP + row * ROW_H;

            if (selected)
            {
                SDL_Rect selRect = {WIN_X + 16, rowY, WIN_W - 32, ROW_H - 2};
                SDL_SetRenderDrawColor(_renderer, 48, 72, 122, 235);
                SDL_RenderFillRect(_renderer, &selRect);
                SDL_SetRenderDrawColor(_renderer, 255, 215, 0, 255);
                SDL_RenderDrawRect(_renderer, &selRect);
            }

            // アイコンバッジ + 名前 + 個数
            const std::string cursor = selected ? "▶" : "  ";
            drawText(_renderer, cursor, WIN_X + 24, rowY + 6, goldColor);

            const SDL_Color iconColor = Item::getColorForType(type);
            drawText(_renderer, Item::getIconForType(type), WIN_X + 54, rowY + 6, iconColor);

            const SDL_Color nameColor = selected ? goldColor : whiteColor;
            drawText(_renderer, Item::getNameForType(type), WIN_X + 86, rowY + 6, nameColor);

            const std::string countText = "x" + std::to_string(itemCount);
            drawText(_renderer, countText, WIN_X + WIN_W - 105, rowY + 6, selected ? cyanColor : whiteColor);
        }

        if (mScrollOffset + MAX_VISIBLE_ROWS < totalTypes)
        {
            drawText(_renderer, "▼", WIN_X + WIN_W - 36, LIST_TOP + MAX_VISIBLE_ROWS * ROW_H - 22, cyanColor);
        }
    }

    // 下部 1行説明欄 + 操作ヒント
    const int descBoxY = WIN_Y + WIN_H - 86;
    SDL_SetRenderDrawColor(_renderer, 12, 16, 30, 235);
    SDL_Rect descBox = {WIN_X + 14, descBoxY, WIN_W - 28, 72};
    SDL_RenderFillRect(_renderer, &descBox);
    SDL_SetRenderDrawColor(_renderer, 85, 115, 175, 220);
    SDL_RenderDrawRect(_renderer, &descBox);

    TTF_Font* oldFont = mFont;
    if (mSmallFont != nullptr)
    {
        mFont = mSmallFont;
    }

    if (totalTypes > 0)
    {
        const ITEM_TYPE selType = owned[mSelectedIndex];
        drawText(_renderer, Item::getDescriptionForType(selType), WIN_X + 26, descBoxY + 10, whiteColor);
    }
    else
    {
        drawText(_renderer, "ダンジョンで 道具を ひろってみよう", WIN_X + 26, descBoxY + 10, dimColor);
    }

    drawText(_renderer, "[↑/↓]えらぶ   [Enter/Z]つかう   [D]すてる   [X/Esc/I]とじる", WIN_X + 26, descBoxY + 40, cyanColor);

    mFont = oldFont;
    SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE);
}
