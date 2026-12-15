#pragma once

#include "ui_window.hpp"

class EntityInspectorWindow : public UIWindow
{
public:
    void update() override;

private:
    bool isOpen = true;
};