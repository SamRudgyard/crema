#include "crema.hpp"

#include <memory>
#include <utility>

#include "platforms/platform_glfw.hpp"
#include "graphics/renderer/opengl/opengl_renderer.hpp"
#include "core/project/scene_manager.hpp"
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

#ifdef CREMA_EDITOR
    ui = std::make_unique<UserInterface>(platform.get(), renderer.get(), gfxApi, &runtime.getTime(), &runtime.getWindow());
    console.log("[Crema] UI initialised.");
#endif
}

void Crema::initialiseWindow(PlatformType platformType)
{
    switch (platformType) {
        case PlatformType::GLFW:
            platform = std::make_unique<PlatformGLFW>(&runtime.getInput(), &runtime.getWindow());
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
            renderer = std::make_unique<OpenGLRenderer>(&runtime.getWindow(), &runtime.getInput());
            break;
        default:
            console.error("[Crema] Unknown graphics API!");
            break;
    }
}

Crema::~Crema()
{
    console.log("[Crema] Shutting down...");

    SceneManager* sceneManager = runtime.getSceneManager();
    if (sceneManager->hasScene()) {
        sceneManager->unloadScene();
    }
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
    if (renderer) {
        renderer->releaseExpiredResources();
    }
#ifdef CREMA_EDITOR
    if (ui) {
        ui->getEntityInspectorWindow().clearSelectedEntity();
    }
#endif
    sceneManager->loadScene(std::move(newScene));
}

void Crema::run()
{
    initialiseApplication();

    while (!close) {
        beginTick();
        runtime.getSceneManager()->update(&runtime.getInput(), runtime.getTime().deltaTime);
        endTick();

        close = runtime.getWindow().shouldClose && platform->shouldClose();
    }
}

void Crema::beginTick()
{
    CREMA_PROFILE_METHOD();

    const Time& time = runtime.getTime();
    const Window& window = runtime.getWindow();

    Profiler::get()->beginFrame(time.deltaTime);

    runtime.beginTick();

    renderer->clearBackground(glm::vec4(0.f, 0.f, 0.f, 1.f));
    renderer->setViewport(0, 0, (int)window.framebufferSize.x, (int)window.framebufferSize.y);

    platform->pollEvents();
}

void Crema::endTick()
{
    CREMA_PROFILE_METHOD();

    const Input& input = runtime.getInput();

    Scene& currentScene = runtime.getSceneManager()->getCurrentScene();

    // Release from CPU
    currentScene.getAssets().removeExpiredAssets();
    // Release from GPU
    renderer->releaseExpiredResources();

    runtime.endTick();
    runtime.setWindowShouldClose(platform->shouldClose());

#ifdef CREMA_EDITOR
    ui->newFrame();
#endif

    bool findSelectedEntity = input.isMouseButtonPressed(MouseButton::BUTTON_LEFT);

#ifdef CREMA_EDITOR
    findSelectedEntity &= !ui->isMouseOverUI();
#endif

    if (findSelectedEntity) {
        Entity selectedEntity = renderer->getSelectedEntity(currentScene);
#ifdef CREMA_EDITOR
        ui->getEntityInspectorWindow().setSelectedEntity(selectedEntity);
#endif
    }

    // Rendering
    renderer->render(currentScene);

#ifdef CREMA_EDITOR
    ui->update(currentScene);
    ui->render();
#endif

    platform->swapBuffers();
}
