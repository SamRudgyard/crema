#include "user_interface.hpp"

#include "imgui.h"
#include "implot.h"
#include "ImGuizmo.h"

#include "core/profiling/profile_method.hpp"
#include "graphics/material/material.hpp"
#include "graphics/renderer/renderer.hpp"
#include "platforms/platform.hpp"

UserInterface::UserInterface(std::shared_ptr<Platform> platform, std::shared_ptr<Renderer> renderer, GraphicsAPI gfxApi)
    : platform(platform), renderer(renderer)
{
    entityInspectorWindow.setRenderer(renderer);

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
    ImGuizmo::BeginFrame();
}

void UserInterface::update()
{
    CREMA_PROFILE_METHOD();

#ifndef CREMA_CONSOLE_STDOUT
    consoleWindow.update();
#endif
    entityInspectorWindow.update();
    performanceWindow.update();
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
