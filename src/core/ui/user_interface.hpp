#pragma once

#include <memory>
#include <vector>

#ifndef CREMA_CONSOLE_STDOUT
#include "console_window.hpp"
#endif
#include "entity_inspector_window.hpp"
#include "performance_window.hpp"

class Platform;
class Renderer;
enum class GraphicsAPI;

/**
 * Lightweight ImGui wrapper that manages renderable UI windows.
 */
class UserInterface
{
public:

    /**
     * Creates the UI windows and initialises ImGui and ImPlot.
     *
     * @param platform The platform used to initialise the ImGui input backend.
     * @param renderer The renderer used to initialise the ImGui rendering backend.
     * @param gfxApi The graphics API used by the renderer.
     */
    UserInterface(std::shared_ptr<Platform> platform, std::shared_ptr<Renderer> renderer, GraphicsAPI gfxApi);

    /**
     * Shuts down ImGui and ImPlot.
     */
    ~UserInterface();

    /**
     * Starts a new frame.
     */
    void newFrame() const;
    
    /**
     * Updates all managed UI windows.
     */
    void update();

    /**
     * Renders the current frame.
     */
    void render() const;

    /**
     * Checks whether the UI wants to capture mouse input.
     * I.e., the mouse is located over a UI element.
     *
     * @return True if the UI wants to capture mouse input, otherwise false.
     */
    bool isMouseOverUI() const;

#ifndef CREMA_CONSOLE_STDOUT
    /**
     * Gets the console window.
     *
     * @return A pointer to the console window.
     */
    ConsoleWindow* getConsoleWindow() { return consoleWindow.get(); }
#endif

    /**
     * Gets the entity inspector window.
     *
     * @return A reference to the entity inspector window.
     */
    EntityInspectorWindow& getEntityInspectorWindow() { return entityInspectorWindow; }

    /**
     * Gets the performance window.
     *
     * @return A reference to the performance window.
     */
    PerformanceWindow& getPerformanceWindow() { return performanceWindow; }

private:
    std::shared_ptr<Platform> platform;
    std::shared_ptr<Renderer> renderer;
#ifndef CREMA_CONSOLE_STDOUT
    std::unique_ptr<ConsoleWindow> consoleWindow;
#endif
    EntityInspectorWindow entityInspectorWindow;
    PerformanceWindow performanceWindow;
    std::vector<UIWindow*> windows;
};
