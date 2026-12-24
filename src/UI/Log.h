#pragma once

#include <vector>
#include <string>
#include <SDL.h>
#include <SDL_ttf.h>

#include "../GenerateDungeon/Const.h"
#include "../Functions/Util.h"
#include "../Core/EventBus.h"
#include "../Core/GameEvents.h"

class Log
{
public:
    // ※ Log() / ~Log() / addText / render / reset のインターフェースは変更していません
    Log();
    ~Log();

    void addText(std::string _text);
    void render(SDL_Renderer *renderer);
    void reset();
    const std::vector<std::string>& getTexts() const { return texts; }

    void SubscribeTo(EventBus& bus);

private:
    static constexpr int LOG_SIDE_PADDIG = 10;
    static constexpr int LINE_NUM = 5;
    static constexpr int LINE_PADDING = 5;
    static constexpr int FONT_SIZE = 15;
    static constexpr SDL_Rect logRect = {
        0,
        SCREEN_HEIGHT - (FONT_SIZE + LINE_PADDING) * LINE_NUM - LINE_PADDING,
        SCREEN_WIDTH,
        (FONT_SIZE + LINE_PADDING) * LINE_NUM + LINE_PADDING};

    // ---- 見た目パラメータ（ドット絵風パネル） ----
    static constexpr int OUTLINE_THICKNESS = 2;
    static constexpr int BEVEL_THICKNESS = 2;
    static constexpr int CORNER_CUT = 4;
    static constexpr int CORNER_ORNAMENT = 6;

    TTF_Font *fontN;
    std::vector<std::string> texts;

    // ---- 描画ヘルパー（private・呼び出し側には影響なし） ----
    void drawPixelBlock(SDL_Renderer *renderer, SDL_Rect r, SDL_Color color, int cut);
    void drawPanel(SDL_Renderer *renderer);
    void drawCornerOrnaments(SDL_Renderer *renderer, SDL_Rect r, SDL_Color color, int size);
    static SDL_Color darken(SDL_Color c, int amount);
    static SDL_Color lighten(SDL_Color c, int amount);
};
