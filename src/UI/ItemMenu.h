#pragma once

#include <string>
#include <SDL.h>
#include <SDL_ttf.h>

#include "Gameplay/Items/ItemInventory.h"
#include "GenerateDungeon/Enum.h"

/// @brief スクロール対応のPMD風アイテムメニューウィンドウ
class ItemMenu
{
public:
    enum class Action
    {
        NONE,
        CLOSED,
        USE_ITEM,
        DROP_ITEM
    };

    struct MenuResult
    {
        Action action = Action::NONE;
        ITEM_TYPE itemType = ITEM_HEAL_SMALL;
    };

    ItemMenu();
    ~ItemMenu();

    ItemMenu(const ItemMenu&) = delete;
    ItemMenu& operator=(const ItemMenu&) = delete;

    bool isOpen() const { return mOpen; }
    void open();
    void close();

    /// @brief メニュー表示中の入力処理を行う
    MenuResult handleInput(const SDL_Event& _event, const ItemInventory& _inventory);

    /// @brief アイテムメニューを描画する
    void render(SDL_Renderer* _renderer, const ItemInventory& _inventory);

private:
    static constexpr int MAX_VISIBLE_ROWS = 8;

    void ensureFontLoaded();
    void clampSelection(int _itemCount);
    void drawText(SDL_Renderer* _renderer, const std::string& _text, int _x, int _y, SDL_Color _color);

    bool mOpen = false;
    int mSelectedIndex = 0;
    int mScrollOffset = 0;
    TTF_Font* mFont = nullptr;
    TTF_Font* mSmallFont = nullptr;
    bool mTriedLoadFont = false;
};
