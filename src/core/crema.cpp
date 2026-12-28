#include "crema.hpp"

#include <memory>
#include <utility>

#include "platforms/platform_glfw.hpp"
#include "graphics/renderer/opengl/opengl_renderer.hpp"
#include "utils.hpp"
#include "core/profiling/profile_method.hpp"

void Crema::initialiseApplication()
{
    // Prepare console
    console.clearLog();
    console.log("---- CREMA ----");

    console.log("[Crema] Initialising Crema...");
    initialiseWindow(PlatformType::GLFW);
    console.log("[Crema] Windowing platform initialised.");

    GraphicsAPI gfxApi = GraphicsAPI::OpenGL;
    initialiseRenderer(gfxApi);
    platform->initialiseGraphics(*renderer);
    console.log("[Crema] Graphics renderer initialised.");

    ui = std::make_unique<UserInterface>(platform.get(), renderer.get(), gfxApi, &runtime.time, &runtime.window);
    console.log("[Crema] ImGui initialised.");

    runtime.time.previousTime = platform->getTime();
    runtime.time.currentTime = runtime.time.previousTime;
    runtime.time.deltaTime = runtime.time.targetFrameTime;
}

void Crema::initialiseWindow(PlatformType platformType)
{
    switch (platformType) {
        case PlatformType::GLFW:
            platform = std::make_unique<PlatformGLFW>(&runtime.input, &runtime.window);
            break;
        default:
            console.error("[Crema] Unknown windowing platform!");
            break;
    }

    if (!platform) {
        console.error("[Crema] Failed to create windowing platform!");
        return;
    }

    platform->initialiseWindow();
}

void Crema::initialiseRenderer(GraphicsAPI gfxApi)
{
    switch (gfxApi) {
        case GraphicsAPI::OpenGL:
            renderer = std::make_unique<OpenGLRenderer>(&runtime.window, &runtime.input);
            break;
        default:
            console.error("[Crema] Unknown graphics API!");
            break;
    }
}

Crema::~Crema()
{
    console.log("[Crema] Shutting down Game Engine...");

    SceneManager* sceneManager = runtime.getSceneManager();

    if (sceneManager) {
        sceneManager->shutdown();
    }

    ui.reset();
    console.log("[Crema] ImGui terminated.");

    renderer.reset();
    platform.reset();

    console.log("[Crema] Windowing platform terminated.");

    console.log("[Crema] Shutdown complete.");
}

void Crema::loadScene(std::unique_ptr<Scene> newScene)
{
    CREMA_PROFILE_METHOD();

    SceneManager* sceneManager = runtime.getSceneManager();

    if (!sceneManager) {
        console.error("[Crema::loadScene] Cannot load scene - scene manager is not initialised!");
        return;
    }

    if (sceneManager->hasScene()) {
        sceneManager->unloadScene();
    }
    renderer->releaseExpiredResources();
    sceneManager->loadScene(std::move(newScene));
}

void Crema::run()
{
    while (!close) {
        beginTick();
        runtime.getSceneManager()->update(&runtime.input, runtime.time.deltaTime);
        endTick();

        close = runtime.window.shouldClose && platform->shouldClose();
    }
}

void Crema::beginTick()
{
    Time& time = runtime.time;
    Profiler::get()->beginFrame((float)(time.deltaTime));
    CREMA_PROFILE_METHOD();

    time.currentTime = platform->getTime();
    time.renderTime = time.currentTime - time.previousTime;
    time.previousTime = time.currentTime;

    renderer->clearBackground(glm::vec4(0.f, 0.f, 0.f, 1.f));
    renderer->setViewport(0, 0, (int)runtime.window.framebufferSize.x, (int)runtime.window.framebufferSize.y);

    runtime.input.beginTick();
    platform->pollEvents();
}

void Crema::endTick()
{
    CREMA_PROFILE_METHOD();

    Scene& currentScene = runtime.getSceneManager()->getCurrentScene();

    // Release from CPU
    currentScene.getAssets().removeExpiredAssets();
    // Release from GPU
    renderer->releaseExpiredResources();

    runtime.window.shouldClose = platform->shouldClose();
    runtime.input.endTick();

    Time& time = runtime.time;

    time.currentTime = platform->getTime();
    time.updateTime = time.currentTime - time.previousTime;
    time.previousTime = time.currentTime;

    time.deltaTime = time.updateTime + time.renderTime;

    if (time.deltaTime < time.targetFrameTime) {
        time.previousTime = platform->getTime();
        waitTime(time.targetFrameTime - time.deltaTime);
        time.currentTime = platform->getTime();
        time.deltaTime += time.currentTime - time.previousTime;
    }
    time.previousTime = time.currentTime;
    time.frameCount++;

    ui->newFrame();

    // Mouse picking
    if (runtime.input.isMouseButtonPressed(MouseButton::BUTTON_LEFT) && !ui->isMouseOverUI()) {
        Entity selectedEntity = renderer->getSelectedEntity(currentScene);
        ui->getEntityInspectorWindow().setSelectedEntity(selectedEntity);
    }

    // Rendering
    renderer->render(currentScene);

    ui->update(currentScene);
    ui->render();

    platform->swapBuffers();
}

void Crema::syncAssets()
{
    CREMA_PROFILE_METHOD();

    Scene& currentScene = runtime.getSceneManager()->getCurrentScene();
    currentScene.getAssets().removeExpiredAssets();
}
