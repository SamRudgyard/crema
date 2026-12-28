#include "user_interface.hpp"

#include "imgui.h"
#include "implot.h"
#include "ImGuizmo.h"

#include "core/profiling/profile_method.hpp"
#include "graphics/material/material.hpp"
#include "graphics/renderer/renderer.hpp"
#include "platforms/platform.hpp"
#include "core/project/scene.hpp"

UserInterface::UserInterface(Platform* platform, Renderer* renderer, GraphicsAPI gfxApi, Time* time, Window* window)
    : platform(platform), renderer(renderer)
{
    entityInspectorWindow = std::make_unique<EntityInspectorWindow>(renderer, window);
#ifndef CREMA_CONSOLE_STDOUT
    consoleWindow = std::make_unique<ConsoleWindow>(window);
#endif
    performanceWindow = std::make_unique<PerformanceWindow>(time);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImPlot::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    ImGui::StyleColorsDark();

    this->platform->initialiseImGui(gfxApi);
    this->renderer->initialiseImGui();

    Material::registerProperties();
}

UserInterface::~UserInterface()
{
    Console::get().log("[UserInterface] Shutting down...");
    
    renderer->shutdownUI();
    platform->shutdownUI();
    ImPlot::DestroyContext();
    ImGui::DestroyContext();
}

void UserInterface::newFrame() const
{
    // Start the UI frame
    renderer->newUIFrame();
    platform->newUIFrame();
    ImGui::NewFrame();
    ImGuizmo::BeginFrame();
}

void UserInterface::update(Scene& scene)
{
    CREMA_PROFILE_METHOD();

#ifndef CREMA_CONSOLE_STDOUT
    consoleWindow->update();
#endif
    entityInspectorWindow->update(scene.getECS());
    performanceWindow->update();
}

void UserInterface::render() const
{
    ImGui::Render();
    renderer->renderUI();
}

bool UserInterface::isMouseOverUI() const
{
    return ImGui::GetIO().WantCaptureMouse || ImGuizmo::IsOver() || ImGuizmo::IsUsingAny();
}
