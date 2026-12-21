#pragma once

#include <memory>

#include "core/console/console.hpp"
#include "core/engine.hpp"
#include "core/ui/user_interface.hpp"
#include "core/project/asset_manager.hpp"
#include "core/project/scene.hpp"
#include "core/project/scene_manager.hpp"
#include "platforms/platform.hpp"
#include "graphics/renderer/renderer.hpp"

enum class PlatformType;
class GLTFImporter;

class Crema
{
public:

    /**
     * Initialise a Crema application, using default window configuration.
     */
    Crema() { initialiseEngine(); };

    /**
     * Initialise a Crema application with the given window configuration.
     * @param window Window configuration settings.
     */
    Crema(Window& window) { engine.window = window; initialiseEngine(); };

    ~Crema();

    void initialiseEngine();

    /**
     * Runs the Crema application. Initialises a scene,
     * and updates the scene each frame.
     */
    void run();

    /**
     * Sets the target FPS.
     * @param fps Target frames per second.
     */
    void setTargetFPS(unsigned int fps)
    {
        if (fps <= 0) {
            return;
        }

        engine.time.targetFrameTime = 1.0 / (double)fps;
    }

    /**
     * Gets the renderer instance.
     * @returns Reference to the renderer.
    */
    Renderer& getRenderer() { return *renderer; }

    /**
     * Loads a scene. Ownership is transferred to the engine.
     * The previous scene (if any) will be shut down.
     */
    void loadScene(std::unique_ptr<Scene> newScene);

private:
    Console& console = Console::get();
    Engine& engine = Engine::get();
    std::unique_ptr<UserInterface> ui;
    std::shared_ptr<Platform> platform;
    std::shared_ptr<Renderer> renderer;
    bool close = false;

    void initialiseWindow(PlatformType platformType);
    void initialiseRenderer(GraphicsAPI gfxApi);

    void beginTick();
    void endTick();

    void syncAssets();
};
