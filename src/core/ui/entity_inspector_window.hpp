#pragma once

#include <memory>
#include <vector>

#include "glm/glm.hpp"
#include "imgui.h"
#include "ImGuizmo.h"
#include "core/ecs/components.hpp"
#include "core/ecs/ecs.hpp"

class Material;
class Mesh;
class ModelPrimitive;
class Renderer;
class Texture;
struct Colour;
struct Window;

class EntityInspectorWindow
{
public:
    EntityInspectorWindow(Renderer* renderer, Window* window) : renderer(renderer), window(window) {}

    void setSelectedEntity(Entity entity) { selectedEntity = entity; }

    void clearSelectedEntity() { selectedEntity = INVALID_ENTITY; }

    void update(ECS& ecs);

private:
    bool isOpen = true;
    Entity selectedEntity = INVALID_ENTITY;
    ImGuizmo::OPERATION transformGizmoOperation = ImGuizmo::TRANSLATE;
    Renderer* renderer;
    Window* window;

    bool beginComponent(const std::string& componentName);

    void displayTransformGizmo(Transform& transform, const ECS& ecs, ImGuizmo::OPERATION operation);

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
