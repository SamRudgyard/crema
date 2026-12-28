#pragma once

#include "core/ecs/ecs.hpp"
#include "assets/assets.hpp"

class Input;

class Scene
{
public:
    Scene() = default;
    virtual ~Scene() = default;

    bool isInitialised = false;

    void init();
    void update(Input* input, const float deltaTime);
    void shutdown();

    ECS& getECS() { return ecs; }
    const ECS& getECS() const { return ecs; }

    Assets& getAssets() { return assets; }
    const Assets& getAssets() const { return assets; }

protected:
    ECS ecs;
    Assets assets;

    virtual void onInit() {} // User hook for scene-specific initialization logic
    virtual void onUpdate(Input* input, const float deltaTime) {} // User hook for scene-specific update logic
    virtual void onShutdown() {} // User hook for scene-specific shutdown logic
};
