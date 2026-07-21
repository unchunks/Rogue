#pragma once

#include <SDL.h>

// すべてのシーン（画面）が実装する共通インターフェース。
// Game はこの基底クラス越しにシーンを操作するため、
// シーンごとの switch 分岐が不要になる。
class Scene
{
public:
    virtual ~Scene() = default;

    virtual void Input(SDL_Event event) = 0;
    virtual void Update() = 0;
    virtual void Output() = 0;
};
