#pragma once

#include "ui_window.hpp"

#include <memory>

class Material;
class Mesh;

class EntityInspectorWindow : public UIWindow
{
public:
    void update() override;

private:
    bool isOpen = true;

    void displayMesh(const std::shared_ptr<Mesh>& mesh);
    void displayMaterial(const std::shared_ptr<Material>& material);
};