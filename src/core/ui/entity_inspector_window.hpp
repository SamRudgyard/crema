#pragma once

#include "ui_window.hpp"

#include <memory>

class Material;
class Mesh;
class Renderer;

class EntityInspectorWindow : public UIWindow
{
public:
    void update() override;
    void setRenderer(const std::shared_ptr<Renderer>& renderer) { this->renderer = renderer; }

private:
    bool isOpen = true;
    std::shared_ptr<Renderer> renderer;

    void displayMesh(const std::shared_ptr<Mesh>& mesh);
    void displayMaterial(const std::shared_ptr<Material>& material);
};
