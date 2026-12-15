#include "entity_inspector_window.hpp"

#include "imgui.h"

#include "core/engine.hpp"
#include "core/ecs/ecs.hpp"
#include "core/ecs/components.hpp"

void EntityInspectorWindow::update()
{
    if (!isOpen) {
        return;
    }

    const Entity selectedEntity = Engine::get().selectedEntity;
    const Scene& scene = Engine::get().getSceneManager()->getCurrentScene();
    const ECS& ecs = scene.getECS();

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const ImVec2 viewportTopLeft = viewport ? viewport->WorkPos : ImVec2(0.0f, 0.0f);
    const ImVec2 viewportSize = viewport ? viewport->WorkSize : ImVec2(1.0f, 1.0f);
    const ImVec2 windowSize = ImVec2(0.2*viewportSize.x, 0.5*viewportSize.y);
    ImGui::SetNextWindowPos(viewportTopLeft, ImGuiCond_Always);
    ImGui::SetNextWindowSize(windowSize, ImGuiCond_Always);

    if (!ImGui::Begin("Entity Inspector", &isOpen)) {
        ImGui::End();
        return;
    }

    if (selectedEntity == INVALID_ENTITY || !ecs.isAlive(selectedEntity)) {
        ImGui::TextUnformatted("No entity selected");
        ImGui::End();
        return;
    }

    ImGui::Text("Entity %u", selectedEntity);

    if (ecs.hasComponent<Transform>(selectedEntity)) {
        const Transform& transform = ecs.getComponent<Transform>(selectedEntity);
        if (ImGui::CollapsingHeader("Transform")) {
            ImGui::Text("Position: %.3f, %.3f, %.3f", transform.position.x, transform.position.y, transform.position.z);
            ImGui::Text("Rotation: %.3f, %.3f, %.3f", transform.rotation.x, transform.rotation.y, transform.rotation.z);
            ImGui::Text("Scale:    %.3f, %.3f, %.3f", transform.scale.x, transform.scale.y, transform.scale.z);
        }
    }

    if (ecs.hasComponent<Velocity>(selectedEntity)) {
        const Velocity& velocity = ecs.getComponent<Velocity>(selectedEntity);
        if (ImGui::CollapsingHeader("Velocity")) {
            ImGui::Text("Velocity: %.3f, %.3f, %.3f", velocity.x, velocity.y, velocity.z);
        }
    }

    if (ecs.hasComponent<Model>(selectedEntity)) {
        const Model& model = ecs.getComponent<Model>(selectedEntity);
        if (ImGui::CollapsingHeader("Model")) {
            ImGui::Text("Visible: %s", model.visible ? "Yes" : "No");
            ImGui::Text("Primitives: %zu", model.primitives.size());
        }
    }

    if (ecs.hasComponent<Camera>(selectedEntity)) {
        const Camera& camera = ecs.getComponent<Camera>(selectedEntity);
        if (ImGui::CollapsingHeader("Camera")) {
            ImGui::Text("Projection: %s", camera.projectionType == Camera::ProjectionType::PERSPECTIVE ? "Perspective" : "Orthographic");
            ImGui::Text("Field of view: %.3f degrees", camera.fov);
            ImGui::Text("Orthographic height: %.3f", camera.orthographicHeight);
            ImGui::Text("Near plane: %.3f", camera.nearPlane);
            ImGui::Text("Far plane: %.3f", camera.farPlane);
        }
    }

    ImGui::End();
}
