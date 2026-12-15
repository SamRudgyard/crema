#include "user_interface.hpp"

#include "imgui.h"
#include "implot.h"

#include "core/profiling/profile_method.hpp"
#include "graphics/material/material.hpp"
#include "graphics/renderer/renderer.hpp"
#include "platforms/platform.hpp"

UserInterface::UserInterface(std::shared_ptr<Platform> platform, std::shared_ptr<Renderer> renderer, GraphicsAPI gfxApi)
    : platform(platform), renderer(renderer)
#ifndef CREMA_CONSOLE_STDOUT
      , consoleWindow(std::make_unique<ConsoleWindow>()),
      windows{consoleWindow.get(), &entityInspectorWindow, &performanceWindow}
#else
      , windows{&entityInspectorWindow, &performanceWindow}
#endif
{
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
}

void UserInterface::update()
{
    CREMA_PROFILE_METHOD();

    for (UIWindow* window : windows) {
        if (window == nullptr) {
            continue;
        }

        window->update();
    }
}

void UserInterface::render() const
{
    ImGui::Render();
    renderer->renderUI();
}

bool UserInterface::isMouseOverUI() const
{
    return ImGui::GetIO().WantCaptureMouse;
}
