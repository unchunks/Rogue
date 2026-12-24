#include "SceneManager.h"
#include <SDL.h>

extern SCENE gNowScene;

SceneManager::SceneManager()
    : mCurrentSceneType(START)
    , mCurrentScene(nullptr)
{
}

SceneManager::~SceneManager()
{
    Clear();
}

void SceneManager::Clear()
{
    if (mCurrentScene)
    {
        mCurrentScene->OnExit();
        mCurrentScene = nullptr;
    }
    for (auto& scene : mScenes)
    {
        scene.reset();
    }
}

void SceneManager::RegisterScene(SCENE sceneType, std::shared_ptr<Scene> scene)
{
    if (sceneType >= 0 && sceneType < SCENE_COUNT)
    {
        mScenes[sceneType] = std::move(scene);
    }
}

void SceneManager::SetOnSceneChanged(std::function<void(SCENE)> callback)
{
    mOnSceneChanged = std::move(callback);
}

void SceneManager::ChangeScene(SCENE nextScene)
{
    if (nextScene < 0 || nextScene >= SCENE_COUNT)
    {
        return;
    }

    if (mCurrentScene)
    {
        mCurrentScene->OnExit();
    }

    mCurrentSceneType = nextScene;
    gNowScene = nextScene; // レガシー互換性の同期

    mCurrentScene = mScenes[nextScene].get();

    if (mCurrentScene)
    {
        mCurrentScene->OnEnter();
    }

    if (mOnSceneChanged)
    {
        mOnSceneChanged(nextScene);
    }
}

Scene* SceneManager::GetCurrentScene() const
{
    return mCurrentScene;
}

void SceneManager::HandleInput(const SDL_Event& event)
{
    if (gNowScene != mCurrentSceneType && gNowScene >= 0 && gNowScene < SCENE_COUNT)
    {
        ChangeScene(gNowScene);
    }

    if (mCurrentScene)
    {
        mCurrentScene->Input(event);
    }
}

void SceneManager::Update()
{
    if (gNowScene != mCurrentSceneType && gNowScene >= 0 && gNowScene < SCENE_COUNT)
    {
        ChangeScene(gNowScene);
    }

    if (mCurrentScene)
    {
        mCurrentScene->Update();
    }
}

void SceneManager::Render()
{
    if (mCurrentScene)
    {
        mCurrentScene->Output();
    }
}
