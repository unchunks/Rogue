#include <SDL.h>
#include <SDL_ttf.h>
#include <SDL_mixer.h>

#include <string>

#include "GenerateDungeon/Enum.h"

SDL_Window *gWindow;
SDL_Renderer *gRenderer;

TTF_Font *gFontN, *gFontB;

Mix_Chunk* gClickEffect;

SCENE gNowScene;

// 時の救助隊仕様: 任務結果（P0-2/P1-4）
std::string gDefeatReason;
std::string gLastResult;