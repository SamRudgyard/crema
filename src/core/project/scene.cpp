#include "scene.hpp"

#include "core/console/console.hpp"
#include "core/profiling/profile_method.hpp"
#include "input/input_system.hpp"

void Scene::init()
{
    CREMA_PROFILE_METHOD();

    if (!isInitialised) {
        onInit();
        isInitialised = true;
    }
}

void Scene::update(Input* input, const float deltaTime)
{
    CREMA_PROFILE_METHOD();

    onUpdate(input, deltaTime);
}

void Scene::shutdown()
{
    CREMA_PROFILE_METHOD();

    if (!isInitialised) {
        Console::get().error("[Scene::shutdown] Scene is not initialised!");
        return;
    }

    isInitialised = false;
    onShutdown();
}
