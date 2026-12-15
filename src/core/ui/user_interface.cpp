#include "user_interface.hpp"

#include "imgui.h"
#include "implot.h"
#include "imgui_impl_opengl3.h"
#include "imgui_impl_glfw.h"

#include "core/profiling/profile_method.hpp"
#include "graphics/material/material.hpp"
#include "graphics/renderer/renderer.hpp"
#include "platforms/platform.hpp"

UserInterface::UserInterface(Platform& platform, Renderer& renderer, GraphicsAPI gfxApi)
#ifndef CREMA_CONSOLE_STDOUT
    : consoleWindow(std::make_unique<ConsoleWindow>()),
      windows{consoleWindow.get(), &entityInspectorWindow, &performanceWindow}
#else
    : windows{&entityInspectorWindow, &performanceWindow}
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

    platform.initialiseImGui(gfxApi);
    renderer.initialiseImGui();

    Material::registerProperties();
}

UserInterface::~UserInterface()
{
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImPlot::DestroyContext();
    ImGui::DestroyContext();
}

void UserInterface::newFrame() const
{
    // Start the ImGui frame
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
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
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

bool UserInterface::isMouseOverUI() const
{
    return ImGui::GetIO().WantCaptureMouse;
}
