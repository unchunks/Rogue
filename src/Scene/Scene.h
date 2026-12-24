#pragma once

#include <SDL.h>

// すべてのシーン（画面）が実装する共通インターフェース。
// ライフサイクル（OnEnter / OnExit）と、入力・更新・描画の統一契約を提供する。
class Scene
{
public:
    virtual ~Scene() = default;

    /// @brief シーン開始時に呼ばれるライフサイクルメソッド
    virtual void OnEnter() {}

    /// @brief シーン終了時に呼ばれるライフサイクルメソッド
    virtual void OnExit() {}

    virtual void Input(SDL_Event event) = 0;
    virtual void Update() = 0;
    virtual void Output() = 0;

    /// @brief 3D表示の1フレームを登録する。固有の3D世界を持つシーンだけが実装し true を返す
    virtual bool Frame3D(float /*_time*/, float /*_dt*/) { return false; }

    /// @brief マウスホイールによる拡大縮小
    virtual void OnWheel(float /*_steps*/) {}

    /// @brief Escキーをシーン側で使う状態か（false ならゲームを終了する）
    virtual bool HandlesEscape() const { return false; }
};
