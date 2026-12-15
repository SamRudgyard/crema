#include "crema.hpp"

#include <memory>
#include <utility>

#include "platforms/platform_glfw.hpp"
#include "graphics/renderer/opengl/opengl_renderer.hpp"
#include "utils.hpp"
#include "core/profiling/profile_method.hpp"

void Crema::initialiseEngine()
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

    ui = std::make_unique<UserInterface>(*platform, *renderer, gfxApi);
    console.log("[Crema] ImGui initialised.");

    engine.time.previousTime = platform->getTime();
    engine.time.currentTime = engine.time.previousTime;
    engine.time.deltaTime = engine.time.targetFrameTime;
}

void Crema::initialiseWindow(PlatformType platformType)
{
    switch (platformType) {
        case PlatformType::GLFW:
            platform = std::make_unique<PlatformGLFW>();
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
            renderer = std::make_unique<OpenGLRenderer>();
            break;
        default:
            console.error("[Crema] Unknown graphics API!");
            break;
    }
}

Crema::~Crema()
{
    console.log("[Crema] Shutting down Game Engine...");

    SceneManager* sceneManager = engine.getSceneManager();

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

    SceneManager* sceneManager = engine.getSceneManager();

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
        Time& time = engine.time;
        engine.getSceneManager()->update();
        endTick();

        close = engine.window.shouldClose && platform->shouldClose();
    }
}

void Crema::beginTick()
{
    Time& time = engine.time;
    engine.profiler.beginFrame((float)(time.deltaTime));
    CREMA_PROFILE_METHOD();

    time.currentTime = platform->getTime();
    time.renderTime = time.currentTime - time.previousTime;
    time.previousTime = time.currentTime;

    renderer->clearBackground(glm::vec4(0.f, 0.f, 0.f, 1.f));
    renderer->setViewport(0, 0, (int)engine.window.framebufferSize.x, (int)engine.window.framebufferSize.y);

    engine.inputSystem.beginTick();
    platform->pollEvents();
}

void Crema::endTick()
{
    CREMA_PROFILE_METHOD();

    // Check for expired assets and release them from CPU
    engine.getMeshAssetManager()->removeExpiredAssets();
    engine.getModelAssetManager()->removeExpiredAssets();
    engine.getMaterialAssetManager()->removeExpiredAssets();
    engine.getTextureAssetManager()->removeExpiredAssets();
    engine.getShaderAssetManager()->removeExpiredAssets();
    engine.getVertexShaderAssetManager()->removeExpiredAssets();
    engine.getFragmentShaderAssetManager()->removeExpiredAssets();
    renderer->releaseExpiredResources(); // Release from GPU

    engine.window.shouldClose = platform->shouldClose();
    engine.inputSystem.endTick();

    Time& time = engine.time;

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

    const Scene& currentScene = engine.getSceneManager()->getCurrentScene();

    ui->newFrame();

    // Mouse picking
    if (engine.inputSystem.isMouseButtonPressed(MouseButton::BUTTON_LEFT) && !ui->isMouseOverUI()) {
        engine.selectedEntity = renderer->getSelectedEntity(currentScene);
        if (engine.selectedEntity != INVALID_ENTITY) {
            console.log("[Crema] Selected entity " + std::to_string(engine.selectedEntity));
        } else {
            console.log("[Crema] Entity deselected.");
        }
    }

    // Rendering
    renderer->render(currentScene);

    ui->update();
    ui->render();

    platform->swapBuffers();
}

void Crema::syncAssets()
{
    CREMA_PROFILE_METHOD();

    engine.getMeshAssetManager()->removeExpiredAssets();
    engine.getModelAssetManager()->removeExpiredAssets();
    engine.getMaterialAssetManager()->removeExpiredAssets();
    engine.getTextureAssetManager()->removeExpiredAssets();
    engine.getShaderAssetManager()->removeExpiredAssets();
    engine.getVertexShaderAssetManager()->removeExpiredAssets();
    engine.getFragmentShaderAssetManager()->removeExpiredAssets();
}
