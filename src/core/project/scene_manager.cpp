#include "core/project/scene_manager.hpp"

#include <utility>

#include "core/console/console.hpp"
#include "core/profiling/profile_method.hpp"

SceneManager::~SceneManager()
{
    CREMA_PROFILE_METHOD();

    if (currentScene) {
        if (currentScene->isInitialised) {
            currentScene->shutdown();
        }
        currentScene.reset();
    }
}

void SceneManager::loadScene(std::unique_ptr<Scene> scene)
{
    CREMA_PROFILE_METHOD();

    // Close previous scene's assets
    if (currentScene) {
        unloadScene();
    }

    currentScene = std::move(scene);
    if (!currentScene) {
        Console::get().error("[SceneManager::loadScene] Failed to load scene!");
        return;
    }

    currentScene->init();
}

void SceneManager::unloadScene()
{
    CREMA_PROFILE_METHOD();

    if (!currentScene) {
        Console::get().error("[SceneManager::unloadScene] No scene is currently loaded!");
        return;
    }

    if (currentScene->isInitialised) {
        currentScene->shutdown();
    }

    currentScene.reset();
}

void SceneManager::update(Input* input, const float deltaTime)
{
    CREMA_PROFILE_METHOD();

    if (!currentScene) {
        Console::get().error("[SceneManager::update] No scene was loaded!");
        return;
    }
    if (!currentScene->isInitialised) {
        Console::get().error("[SceneManager::update] Current scene is not initialised!");
        return;
    }

    currentScene->update(input, deltaTime);
}
