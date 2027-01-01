#pragma once

#include "core/project/scene_manager.hpp"
#include "core/time.hpp"
#include "core/window.hpp"
#include "input/input.hpp"

class Engine
{
public:

    Engine() = default;
    ~Engine() = default;

    Engine(const Engine&) = delete; // Delete copy constructor
    Engine& operator=(const Engine&) = delete; // Delete copy assignment operator

    const Window& getWindow() const { return window; }
    Window& getWindow() { return window; }

    const Input& getInput() const { return input; }
    Input& getInput() { return input; }

    const Time& getTime() const { return time; }
    Time& getTime() { return time; }

    void beginTick();

    void endTick();

    void setWindowShouldClose(bool shouldClose) { window.shouldClose = shouldClose; }

    const SceneManager* getSceneManager() const { return &sceneManager; }
    SceneManager* getSceneManager() { return &sceneManager; }

private:
    Window window;
    Time time;
    Input input;

    SceneManager sceneManager;
};
