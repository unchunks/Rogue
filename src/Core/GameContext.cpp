#include "GameContext.h"

GameContext::GameContext(SDL_Window* window, SDL_Renderer* renderer, ResourceManager& resources, EventBus& eventBus, SceneManager& sceneManager)
    : mWindow(window)
    , mRenderer(renderer)
    , mResources(resources)
    , mEventBus(eventBus)
    , mSceneManager(sceneManager)
    , mQuitRequested(false)
{
}
