#pragma once

#include <array>
#include <functional>
#include <memory>
#include <SDL.h>
#include "../GenerateDungeon/Enum.h"
#include "Scene.h"

// GoF State パターン:
// シーン状態の遷移と実行を一元管理する。
class SceneManager
{
public:
    SceneManager();
    ~SceneManager();

    void RegisterScene(SCENE sceneType, std::shared_ptr<Scene> scene);
    void ChangeScene(SCENE nextScene);
    void SetOnSceneChanged(std::function<void(SCENE)> callback);

    /// @brief 全シーンを破棄する。フォントやテクスチャを持つので、SDL の終了より先に呼ぶ
    void Clear();

    Scene* GetCurrentScene() const;
    SCENE GetCurrentSceneType() const { return mCurrentSceneType; }

    void HandleInput(const SDL_Event& event);
    void Update();
    void Render();

private:
    std::array<std::shared_ptr<Scene>, SCENE_COUNT> mScenes{};
    SCENE mCurrentSceneType = START;
    Scene* mCurrentScene = nullptr;
    std::function<void(SCENE)> mOnSceneChanged;
};
