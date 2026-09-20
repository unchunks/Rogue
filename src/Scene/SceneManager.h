#pragma once

#include <array>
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

    Scene* GetCurrentScene() const;
    SCENE GetCurrentSceneType() const { return mCurrentSceneType; }

    void HandleInput(const SDL_Event& event);
    void Update();
    void Render();

private:
    std::array<std::shared_ptr<Scene>, SCENE_COUNT> mScenes{};
    SCENE mCurrentSceneType = START;
    Scene* mCurrentScene = nullptr;
};
