#pragma once

#include <SDL.h>
#include <memory>
#include "EventBus.h"
#include "ResourceManager.h"

class SceneManager;

class GameContext
{
public:
    GameContext(SDL_Window* window, SDL_Renderer* renderer, ResourceManager& resources, EventBus& eventBus, SceneManager& sceneManager);

    SDL_Window* GetWindow() const { return mWindow; }
    SDL_Renderer* GetRenderer() const { return mRenderer; }
    ResourceManager& GetResources() const { return mResources; }
    EventBus& GetEventBus() const { return mEventBus; }
    SceneManager& GetSceneManager() const { return mSceneManager; }

    void RequestQuit() { mQuitRequested = true; }
    bool IsQuitRequested() const { return mQuitRequested; }

private:
    SDL_Window* mWindow;
    SDL_Renderer* mRenderer;
    ResourceManager& mResources;
    EventBus& mEventBus;
    SceneManager& mSceneManager;
    bool mQuitRequested = false;
};
