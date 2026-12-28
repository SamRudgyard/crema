#pragma once

#include "ui_window.hpp"
#include "core/console/console.hpp"

struct Window;

class ConsoleWindow : public UIWindow
{
public:
    ConsoleWindow(Window* window) : window(window) {}

    void update() override;

private:
    Window* window;

    bool isOpen = true;
    bool autoScroll = true;
    bool scrollToBottom = false;
    Console& console = Console::get();
};
