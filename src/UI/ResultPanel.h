#pragma once

#include <SDL.h>

/// @brief 3D表示のときの結果画面（任務達成・任務失敗）を描く
/// @param _seconds 画面に入ってからの時間（行を順に出すため）
void renderResultPanel(SDL_Renderer* _renderer, bool _victory, float _seconds);

/// @brief 結果画面の行き先ボタンを描く
void renderResultButtons(SDL_Renderer* _renderer, bool _homePressed, bool _menuPressed);
