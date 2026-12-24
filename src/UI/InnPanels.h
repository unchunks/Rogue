#pragma once

#include <string>
#include <vector>

#include <SDL.h>

#include "GenerateDungeon/Enum.h"

/// @brief 灯守の宿で開く画面（よろず屋・灯火の工房・灯守の手帳）
class InnPanels
{
public:
    enum class Page
    {
        NONE,
        SHOP,     // よろず屋
        WORKSHOP, // 灯火の工房
        JOURNAL   // 灯守の手帳
    };

    void open(Page _page);
    void close();
    bool isOpen() const { return mPage != Page::NONE; }
    Page getPage() const { return mPage; }

    void handleKey(SDL_Keycode _key);
    void render(SDL_Renderer* _renderer) const;

private:
    enum Tab { TAB_SHADOW, TAB_PARTNER, TAB_SKILL, TAB_LETTER, TAB_NUMBER };

    int rowCount() const;
    void moveCursor(int _delta);
    void buySelectedItem();
    void buySelectedUpgrade();

    void renderShop(SDL_Renderer* _renderer) const;
    void renderWorkshop(SDL_Renderer* _renderer) const;
    void renderJournal(SDL_Renderer* _renderer) const;
    void renderFooter(SDL_Renderer* _renderer, const std::string& _help) const;

    Page mPage = Page::NONE;
    int mCursor = 0;
    int mScroll = 0;
    int mCount = 1;
    int mTab = TAB_SHADOW;
    std::string mMessage;
    bool mMessageGood = true;
};
