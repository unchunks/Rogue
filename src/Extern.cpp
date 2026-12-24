#include <SDL.h>
#include <SDL_ttf.h>

#include <string>

#include "GenerateDungeon/Enum.h"

SDL_Window *gWindow;
SDL_Renderer *gRenderer;

TTF_Font *gFontN, *gFontB;

SCENE gNowScene;

// 任務結果
std::string gDefeatReason;
std::string gLastResult;