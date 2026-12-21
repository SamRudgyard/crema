#pragma once

#include "ui_window.hpp"

#include <memory>
#include <vector>

#include "glm/glm.hpp"
#include "imgui.h"
#include "ImGuizmo.h"

class Material;
class Mesh;
class ModelPrimitive;
class Renderer;
class Texture;
struct Colour;

class EntityInspectorWindow : public UIWindow
{
public:
    void update() override;
    void setRenderer(const std::shared_ptr<Renderer>& renderer) { this->renderer = renderer; }

private:
    bool isOpen = true;
    ImGuizmo::OPERATION transformGizmoOperation = ImGuizmo::TRANSLATE;
    std::shared_ptr<Renderer> renderer;

    bool beginComponent(const std::string& componentName);

    void displayAttribute(const std::string& attribute);

    void displayBool(const std::string& label, bool& value);

    void displayFloat(const std::string& label, float& value);

    void displayVec3(const std::string& label, glm::vec3& value);

    void displayModelPrimitives(const std::string& label, std::vector<ModelPrimitive>& value);

    void displayMat4(glm::mat4& matrix);
    
    void displayMesh(const std::shared_ptr<Mesh>& mesh);
    
    void displayMaterial(const std::shared_ptr<Material>& material);
    
    void displayTexture(const std::shared_ptr<Texture>& texture);
    
    void displayInteractiveTexture(ImTextureData& textureData);
    
    void displayColour(const std::string& label, Colour& colour);
};
