#pragma once

#include <memory>

#include "core/project/scene.hpp"

class Engine;
class Renderer;
class Input;

class SceneManager
{
public:
    SceneManager() = default;
    ~SceneManager() = default;

    void loadScene(std::unique_ptr<Scene> newScene);
    void unloadScene();
    bool hasScene() const { return currentScene != nullptr; }
    const Scene& getCurrentScene() const { return *currentScene; }
    Scene& getCurrentScene() { return *currentScene; }


    void update(Input* input, const float deltaTime);
    void shutdown();

private:
    std::unique_ptr<Scene> currentScene;
};
