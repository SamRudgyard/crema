#include "entity_inspector_window.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "imgui.h"

#include "core/engine.hpp"
#include "core/ecs/ecs.hpp"
#include "core/ecs/components.hpp"
#include "graphics/model_primitive/model_primitive.hpp"
#include "graphics/renderer/renderer.hpp"
#include "graphics/texture/texture.hpp"

namespace
{
    void displayValue(const char* label, const char* value)
    {
        if (ImGui::TreeNode(label)) {
            ImGui::TextUnformatted(value);
            ImGui::TreePop();
        }
    }

    void displayFloat(const char* label, float value)
    {
        if (ImGui::TreeNode(label)) {
            ImGui::PushID(label);
            ImGui::InputFloat("##value", &value, 0.0f, 0.0f, "%.3f", ImGuiInputTextFlags_ReadOnly);
            ImGui::PopID();
            ImGui::TreePop();
        }
    }

    void displayVec3(const char* label, const glm::vec3& value)
    {
        if (!ImGui::TreeNode(label)) {
            return;
        }

        const char* axes[] = { "X", "Y", "Z" };
        const ImVec4 colours[] = {
            ImVec4(1.0f, 0.25f, 0.25f, 1.0f),
            ImVec4(0.25f, 1.0f, 0.25f, 1.0f),
            ImVec4(0.35f, 0.55f, 1.0f, 1.0f)
        };
        float values[] = { value.x, value.y, value.z };

        ImGui::PushID(label);
        for (int i = 0; i < 3; ++i) {
            ImGui::PushID(i);
            ImGui::TextColored(colours[i], "%s", axes[i]);
            ImGui::SameLine();
            ImGui::SetNextItemWidth(100.0f);
            ImGui::InputFloat("##value", &values[i], 0.0f, 0.0f, "%.3f", ImGuiInputTextFlags_ReadOnly);
            if (i < 2) { // Z
                ImGui::SameLine();
            }
            ImGui::PopID();
        }
        ImGui::PopID();
        ImGui::TreePop();
    }
}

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
            displayVec3("Position", transform.position);
            displayVec3("Rotation", transform.rotation);
            displayVec3("Scale", transform.scale);
        }
    }

    if (ecs.hasComponent<Velocity>(selectedEntity)) {
        const Velocity& velocity = ecs.getComponent<Velocity>(selectedEntity);
        if (ImGui::CollapsingHeader("Velocity")) {
            displayFloat("X", velocity.x);
            displayFloat("Y", velocity.y);
            displayFloat("Z", velocity.z);
        }
    }

    if (ecs.hasComponent<Model>(selectedEntity)) {
        const Model& model = ecs.getComponent<Model>(selectedEntity);
        if (ImGui::CollapsingHeader("Model")) {
            displayValue("Visible", model.visible ? "Yes" : "No");
            if (ImGui::TreeNode("Primitives")) {
                ImGui::Text("Count: %zu", model.primitives.size());

                for (std::size_t i = 0; i < model.primitives.size(); ++i) {
                    const ModelPrimitive& primitive = model.primitives[i];
                    const std::string label = "Primitive " + std::to_string(i);
                    if (ImGui::TreeNode(label.c_str())) {
                        if (ImGui::TreeNode("Mesh")) {
                            displayMesh(primitive.getMesh());
                            ImGui::TreePop();
                        }
                        if (ImGui::TreeNode("Material")) {
                            displayMaterial(primitive.getMaterial());
                            ImGui::TreePop();
                        }
                        ImGui::TreePop();
                    }
                }
                ImGui::TreePop();
            }
        }
    }

    if (ecs.hasComponent<Camera>(selectedEntity)) {
        const Camera& camera = ecs.getComponent<Camera>(selectedEntity);
        if (ImGui::CollapsingHeader("Camera")) {
            displayValue("Projection", camera.projectionType == Camera::ProjectionType::PERSPECTIVE ? "Perspective" : "Orthographic");
            displayFloat("Field of view (degrees)", camera.fov);
            displayFloat("Orthographic height", camera.orthographicHeight);
            displayFloat("Near plane", camera.nearPlane);
            displayFloat("Far plane", camera.farPlane);
            ImGui::TreePop();
        }
    }

    ImGui::End();
}

void EntityInspectorWindow::displayMaterial(const std::shared_ptr<Material>& material)
{
    if (!material) {
        ImGui::TextUnformatted("Material: None");
        return;
    }

    if (ImGui::TreeNode("Albedo")) {
        const glm::vec4 originalAlbedo = material->getAlbedo().toVec4();
        glm::vec4 modifiableAlbedo = material->getAlbedo().toVec4();
        if (ImGui::ColorPicker4("##Albedo", &modifiableAlbedo.x, ImGuiColorEditFlags_AlphaBar)) {
            if (modifiableAlbedo != originalAlbedo) {
                const auto toChannel = [](float value) {
                    return (std::uint8_t)(std::clamp(value, 0.0f, 1.0f) * 255.0f);
                };

                const std::uint8_t red = toChannel(modifiableAlbedo.r);
                const std::uint8_t green = toChannel(modifiableAlbedo.g);
                const std::uint8_t blue = toChannel(modifiableAlbedo.b);
                const std::uint8_t alpha = toChannel(modifiableAlbedo.a);
                material->setAlbedo(Colour(red, green, blue, alpha));
            };
        }
        ImGui::TreePop();
    }

    const auto displayTexture = [this](const char* label, const std::shared_ptr<Texture>& texture) {
        if (!ImGui::TreeNode(label)) {
            return;
        }
        if (!texture) {
            ImGui::TextUnformatted("No texture found");
            return;
        }
        if (!renderer) {
            ImGui::TextUnformatted("No renderer found");
            return;
        }
        ImGui::TextWrapped(texture->getPath().c_str());
        const unsigned int width = texture->getWidth();
        const unsigned int height = texture->getHeight();
        const ImTextureID textureID = renderer->getTextureID(texture);

        const ImVec2 available = ImGui::GetContentRegionAvail();
        const ImGuiID zoomID = ImGui::GetID("##texture_zoom");
        const ImGuiID panXID = ImGui::GetID("##texture_pan_x");
        const ImGuiID panYID = ImGui::GetID("##texture_pan_y");
        ImGuiStorage* state = ImGui::GetStateStorage();
        float zoom = state->GetFloat(zoomID, 1.0f);
        float panX = state->GetFloat(panXID, 0.0f);
        float panY = state->GetFloat(panYID, 0.0f);

        ImGui::Text("%u x %u", width, height);
        ImGui::SameLine();
        ImGui::Text("%.0f%%", zoom * 100.0f);
        ImGui::SameLine();
        if (ImGui::SmallButton("Reset View")) {
            zoom = 1.0f;
            panX = 0.0f;
            panY = 0.0f;
        }
        state->SetFloat(zoomID, zoom);
        state->SetFloat(panXID, panX);
        state->SetFloat(panYID, panY);

        const float canvasHeight = available.x * (float)height / (float)width;
        if (!ImGui::BeginChild("##texture_canvas", ImVec2(available.x, canvasHeight), true, ImGuiWindowFlags_NoScrollbar)) {
            ImGui::TextUnformatted("Unable to create texture canvas!");
            return;
        }

        const ImVec2 canvasSize = ImGui::GetContentRegionAvail();
        const ImVec2 canvasTopLeft = ImGui::GetCursorScreenPos(); // "Cursor" means current output position, not mouse
        ImGui::InvisibleButton("##texture_input", canvasSize); // Define interactive area within which we take control of mouse, etc.
        ImGui::SetItemKeyOwner(ImGuiKey_MouseWheelX);
        ImGui::SetItemKeyOwner(ImGuiKey_MouseWheelY);
        const bool hovered = ImGui::IsItemHovered();
        if (hovered && ImGui::GetIO().MouseWheel != 0.0f) {
            const float previousZoom = zoom;
            zoom *= std::pow(1.1f, ImGui::GetIO().MouseWheel);
            zoom = std::clamp(zoom, 0.1f, 20.0f);
            const float zoomRatio = zoom / previousZoom;
            const ImVec2 mouse = ImGui::GetIO().MousePos;
            const float relativeX = mouse.x - canvasTopLeft.x - canvasSize.x * 0.5f - panX;
            const float relativeY = mouse.y - canvasTopLeft.y - canvasSize.y * 0.5f - panY;
            panX += relativeX * (1.0f - zoomRatio);
            panY += relativeY * (1.0f - zoomRatio);
        }
        if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
            panX += ImGui::GetIO().MouseDelta.x;
            panY += ImGui::GetIO().MouseDelta.y;
        }

        const float baseScale = canvasSize.x / (float)width;
        const ImVec2 imageSize((float)width * baseScale * zoom, (float)height * baseScale * zoom);
        const ImVec2 imageTopLeft(canvasTopLeft.x + (canvasSize.x - imageSize.x) * 0.5f + panX, canvasTopLeft.y + (canvasSize.y - imageSize.y) * 0.5f + panY);
        ImGui::GetWindowDrawList()->AddImage(
            ImTextureRef(textureID),
            imageTopLeft,
            ImVec2(imageTopLeft.x + imageSize.x, imageTopLeft.y + imageSize.y),
            ImVec2(0.0f, 0.0f),
            ImVec2(1.0f, 1.0f)
        );
        if (hovered) {
            ImGui::SetTooltip("Scroll to zoom, drag to pan");
        }

        state->SetFloat(zoomID, zoom);
        state->SetFloat(panXID, panX);
        state->SetFloat(panYID, panY);
        ImGui::EndChild();
        ImGui::TreePop();
    };
    displayTexture("Albedo texture", material->getAlbedoTexture());
    displayTexture("Specular texture", material->getSpecularTexture());
    displayTexture("Normal texture", material->getNormalTexture());
}

void EntityInspectorWindow::displayMesh(const std::shared_ptr<Mesh>& mesh)
{
    if (!mesh) {
        ImGui::TextUnformatted("Mesh: None");
        return;
    }

    const auto& positions = mesh->getPositions();
    const auto& normals = mesh->getNormals();
    const auto& textureCoords = mesh->getTextureCoords();
    const auto& tangents = mesh->getTangents();
    const std::vector<unsigned int> indices = mesh->getIndices();

    if (ImGui::TreeNode("Draw mode")) {
        ImGui::TextUnformatted(mesh->getDrawMode() == DrawMode::TRIANGLES ? "Triangles" : "Lines");
        ImGui::TreePop();
    }
    if (ImGui::TreeNode("Vertex count")) {
        ImGui::Text("%zu", positions.size());
        ImGui::TreePop();
    }
    if (ImGui::TreeNode("Index count")) {
        ImGui::Text("%zu", indices.size());
        ImGui::TreePop();
    }
    if (ImGui::TreeNode("Attribute counts")) {
        ImGui::Text("Normals: %zu", normals.size());
        ImGui::Text("Texture coordinates: %zu", textureCoords.size());
        ImGui::Text("Tangents: %zu", tangents.size());
        ImGui::TreePop();
    }

    if (ImGui::TreeNode("Vertex data")) {
        for (std::size_t i = 0; i < positions.size(); ++i) {
            const glm::vec3& position = positions[i];
            ImGui::Text("%zu: Position (%.3f, %.3f, %.3f)", i, position.x, position.y, position.z);
            if (i < normals.size()) {
                const glm::vec3& normal = normals[i];
                ImGui::Text("   Normal (%.3f, %.3f, %.3f)", normal.x, normal.y, normal.z);
            }
            if (i < textureCoords.size()) {
                const glm::vec2& uv = textureCoords[i];
                ImGui::Text("   UV (%.3f, %.3f)", uv.x, uv.y);
            }
            if (i < tangents.size()) {
                const glm::vec4& tangent = tangents[i];
                ImGui::Text("   Tangent (%.3f, %.3f, %.3f, %.3f)", tangent.x, tangent.y, tangent.z, tangent.w);
            }
        }
        ImGui::TreePop();
    }

    if (ImGui::TreeNode("Indices")) {
        for (std::size_t i = 0; i < indices.size(); ++i) {
            ImGui::Text("%u", indices[i]);
            if (i + 1 < indices.size() && (i + 1) % 12 != 0) {
                ImGui::SameLine();
            }
        }
        ImGui::TreePop();
    }
}
