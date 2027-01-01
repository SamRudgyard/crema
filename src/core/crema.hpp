#pragma once

#include <memory>

#include "core/console/console.hpp"
#include "core/engine.hpp"
#include "core/project/scene.hpp"
#include "platforms/platform.hpp"
#include "graphics/renderer/renderer.hpp"

#ifdef CREMA_EDITOR
#include "core/ui/user_interface.hpp"
#endif

class Crema
{
public:
    Crema() = default;

    ~Crema();

    /**
     * Runs the Crema application. Initialises a scene,
     * and updates the scene each frame.
     */
    void run();

    /**
     * Gets the renderer instance.
     * @returns Reference to the renderer.
    */
    Renderer& getRenderer() { return *renderer; }

    Engine& getEngine() { return runtime; }

    /**
     * Loads a scene. Ownership is transferred to the engine.
     * The previous scene (if any) will be shut down.
     */
    void loadScene(std::unique_ptr<Scene> newScene);

private:
    Engine runtime;

    Console& console = Console::get();

    std::unique_ptr<Platform> platform;
    std::unique_ptr<Renderer> renderer;
#ifdef CREMA_EDITOR
    std::unique_ptr<UserInterface> ui;
#endif
    
    bool close = false;


    void initialiseApplication();
    void initialiseWindow(PlatformType platformType);
    void initialiseRenderer(GraphicsAPI gfxApi);

    void beginTick();
    void endTick();
};
