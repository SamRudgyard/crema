#include "core/project/scene_manager.hpp"

#include <algorithm>
#include <utility>
#include <vector>

#include "core/console/console.hpp"
#include "core/engine.hpp"
#include "core/ecs/components.hpp"
#include "core/profiling/profile_method.hpp"
#include "graphics/renderer/renderer.hpp"
#include "input/input_system.hpp"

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

void SceneManager::shutdown()
{
    CREMA_PROFILE_METHOD();

    if (!currentScene) {
        return;
    }

    if (currentScene->isInitialised) {
        currentScene->shutdown();
    }

    currentScene.reset();
}
