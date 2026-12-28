#pragma once

#include "core/project/scene_manager.hpp"
#include "core/time.hpp"
#include "core/window.hpp"
#include "input/input_system.hpp"

class AssetDefaults;

class Engine
{
public:

    Engine() = default;
    ~Engine() = default;

    Engine(const Engine&) = delete; // Delete copy constructor
    Engine& operator=(const Engine&) = delete; // Delete copy assignment operator

    Window window;
    Time time;
    Input input;

    const SceneManager* getSceneManager() const { return &sceneManager; }
    SceneManager* getSceneManager() { return &sceneManager; }

private:
    SceneManager sceneManager;
};
