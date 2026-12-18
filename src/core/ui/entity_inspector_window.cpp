#include "entity_inspector_window.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "imgui.h"
#include "imgui_stdlib.h"

#include "core/engine.hpp"
#include "core/ecs/ecs.hpp"
#include "core/ecs/components.hpp"
#include "graphics/model_primitive/model_primitive.hpp"
#include "graphics/renderer/renderer.hpp"
#include "graphics/texture/texture.hpp"

void EntityInspectorWindow::displayComponentAttribute(const char* attribute, bool& value)
{
    ImGui::Separator();

    const std::string attributeStr = std::string(attribute);
    const std::string tableLabel = "Table" + attributeStr;
    if (!ImGui::BeginTable(tableLabel.c_str(), 2)) {
        return;
    }

    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::TextUnformatted(attribute);
    ImGui::TableNextColumn();

    const std::string checkboxLabel = "##Checkbox" + attributeStr;
    ImGui::Checkbox(checkboxLabel.c_str(), &value);

    ImGui::EndTable();
}

void EntityInspectorWindow::displayComponentAttribute(const char* attribute, float& value)
{
    ImGui::Separator();

    const std::string attributeStr = std::string(attribute);
    const std::string tableLabel = "Table" + attributeStr;
    if (!ImGui::BeginTable(tableLabel.c_str(), 2)) {
        return;
    }

    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::TextUnformatted(attribute);
    ImGui::TableNextColumn();

    ImGui::SetNextItemWidth(100.0f);
    const std::string inputLabel = "##Input" + attributeStr;
    ImGui::PushID(inputLabel.c_str());
    ImGui::InputFloat(inputLabel.c_str(), &value, 0.0f, 0.0f, "%.3f");
    ImGui::PopID();

    ImGui::EndTable();
}

void EntityInspectorWindow::displayComponentAttribute(const char* attribute, const std::string& value)
{
    ImGui::Separator();

    const std::string attributeStr = std::string(attribute);
    const std::string tableLabel = "Table" + attributeStr;
    if (!ImGui::BeginTable(tableLabel.c_str(), 2)) {
        return;
    }

    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::TextUnformatted(attribute);
    ImGui::TableNextColumn();

    ImGui::SetNextItemWidth(100.0f);
    const std::string inputLabel = "##Input" + attributeStr;
    ImGui::PushID(inputLabel.c_str());
    ImGui::TextUnformatted(value.c_str());
    ImGui::PopID();

    ImGui::EndTable();
}

void EntityInspectorWindow::displayComponentAttribute(const char* attribute, std::string& value)
{
    ImGui::Separator();

    const std::string attributeStr = std::string(attribute);
    const std::string tableLabel = "Table" + attributeStr;
    if (!ImGui::BeginTable(tableLabel.c_str(), 2)) {
        return;
    }

    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::TextUnformatted(attribute);
    ImGui::TableNextColumn();

    ImGui::SetNextItemWidth(100.0f);
    const std::string inputLabel = "##Input" + attributeStr;
    ImGui::PushID(inputLabel.c_str());
    ImGui::InputText(inputLabel.c_str(), &value);
    ImGui::PopID();

    ImGui::EndTable();
}

void EntityInspectorWindow::displayComponentAttribute(const char* attribute, glm::vec3& value)
{
    ImGui::Separator();

    const std::string tableLabel = "Table" + std::string(attribute);
    if (!ImGui::BeginTable(tableLabel.c_str(), 2)) {
        return;
    }

    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::TextUnformatted(attribute);
    ImGui::TableNextColumn();

    static const char* axes[] = { "X", "Y", "Z" };
    static const ImVec4 colours[] = {
        ImVec4(1.0f, 0.25f, 0.25f, 1.0f),
        ImVec4(0.25f, 1.0f, 0.25f, 1.0f),
        ImVec4(0.35f, 0.55f, 1.0f, 1.0f)
    };
    float values[] = { value.x, value.y, value.z };

    for (unsigned int i = 0; i < 3; i++) {
        ImGui::TextColored(colours[i], "%s", axes[i]);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(100.0f);
        const std::string id = std::string(attribute) + std::string(axes[i]);
        const std::string inputLabel = "##Input" + id;
        ImGui::PushID(id.c_str());
        ImGui::InputFloat(inputLabel.c_str(), &values[i], 0.0f, 0.0f, "%.3f");
        ImGui::PopID();
    }

    ImGui::EndTable();
}
template <typename T>
void EntityInspectorWindow::displayComponentAttribute(const char* attribute, std::vector<T>& value)
{
    ImGui::Separator();

    const std::string tableLabel = "Table" + std::string(attribute);
    if (!ImGui::BeginTable(tableLabel.c_str(), 2)) {
        return;
    }

    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::TextUnformatted(attribute);
    ImGui::TableNextColumn();

    ImGui::Text("Count: %zu", value.size());

    for (unsigned int i = 0; i < value.size(); i++) {
        displayComponentAttribute("Element", value[i]);
    }

    ImGui::EndTable();
}

void EntityInspectorWindow::displayComponentAttribute(const char* attribute, ModelPrimitive& primitive)
{
    const std::string attributeStr = std::string(attribute);
    const std::string meshAttribute = attributeStr + "Mesh";
    displayComponentAttribute(meshAttribute.c_str(), primitive.getMesh());
    const std::string materialAttribute = attributeStr + "Material";
    displayComponentAttribute(materialAttribute.c_str(), primitive.getMaterial());
    const std::string localTransformAttribute = attributeStr + "LocalTransform";

    const glm::mat4 originalTransform = primitive.getLocalTransform();
    glm::mat4 modifiableTransform = primitive.getLocalTransform();
    displayComponentAttribute(localTransformAttribute.c_str(), modifiableTransform);
    // TODO: Set local transform
}

void EntityInspectorWindow::displayComponentAttribute(const char* attribute, glm::mat4& matrix)
{
    ImGui::Separator();

    const std::string tableLabel = "Table" + std::string(attribute);
    if (!ImGui::BeginTable(tableLabel.c_str(), 2)) {
        return;
    }

    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::TextUnformatted(attribute);
    ImGui::TableNextColumn();

    // TODO: Display matrix elements

    ImGui::EndTable();
}

template <typename T>
void EntityInspectorWindow::displayComponentAttribute(const char* attribute, const std::shared_ptr<T>& ptr)
{
    if (!ptr) {
        ImGui::Separator();
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(attribute);
        ImGui::TableNextColumn();

        ImGui::TextColored(ImVec4(1.0f, 0.25f, 0.25f, 1.0f), "nullptr");
        return;
    }

    displayComponentAttribute(attribute, *(ptr.get()));
}

void EntityInspectorWindow::displayComponentAttribute(const char* attribute, Mesh& mesh)
{
    const auto& positions = mesh.getPositions();
    const auto& normals = mesh.getNormals();
    const auto& textureCoords = mesh.getTextureCoords();
    const auto& tangents = mesh.getTangents();
    const std::vector<unsigned int> indices = mesh.getIndices();

    // TODO: Display each of Mesh's members. Offload to the std::vector<T> method, where the values should not be editable for the moment.
}

void EntityInspectorWindow::displayComponentAttribute(const char* attribute, Material& material) {
    Colour modifiableAlbedo = material.getAlbedo();
    displayComponentAttribute("Albedo", modifiableAlbedo);
    if (modifiableAlbedo != material.getAlbedo()) {
        material.setAlbedo(modifiableAlbedo);
    }

    displayComponentAttribute("Albedo Texture", material.getAlbedoTexture());
    displayComponentAttribute("Specular Texture", material.getSpecularTexture());
    displayComponentAttribute("Normal Texture", material.getNormalTexture());
}

void EntityInspectorWindow::displayComponentAttribute(const char* attribute, const std::shared_ptr<Texture>& texture)
{
    displayComponentAttribute("File Path", texture->getPath());
    const std::string resolution = std::to_string(texture->getWidth()) + " x " + std::to_string(texture->getHeight());
    displayComponentAttribute("Resolution", resolution);

    if (renderer) {
        ImTextureData textureData;
        textureData.Create(ImTextureFormat_RGBA32, texture->getWidth(), texture->getHeight());
        textureData.SetTexID(renderer->getTextureID(texture));
        displayComponentAttribute("Image", textureData);
    }
}

void EntityInspectorWindow::displayComponentAttribute(const char* attribute, ImTextureData& textureData)
{
    ImGui::Separator();

    const std::string tableLabel = "Table" + std::string(attribute);
    if (!ImGui::BeginTable(tableLabel.c_str(), 2)) {
        return;
    }

    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::TextUnformatted(attribute);
    ImGui::TableNextColumn();

    const ImVec2 available = ImGui::GetContentRegionAvail();
    const ImGuiID zoomID = ImGui::GetID("##texture_zoom");
    const ImGuiID panXID = ImGui::GetID("##texture_pan_x");
    const ImGuiID panYID = ImGui::GetID("##texture_pan_y");
    ImGuiStorage* state = ImGui::GetStateStorage();
    float zoom = state->GetFloat(zoomID, 1.0f);
    float panX = state->GetFloat(panXID, 0.0f);
    float panY = state->GetFloat(panYID, 0.0f);
    float width = textureData.Width;
    float height = textureData.Height;
    float heightOverWidth = height/width;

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

    const float canvasHeight = available.x * heightOverWidth;
    if (!ImGui::BeginChild("##texture_canvas", ImVec2(available.x, canvasHeight), true, ImGuiWindowFlags_NoScrollbar)) {
        ImGui::TextUnformatted("Unable to create texture canvas!");
        ImGui::EndChild();
        ImGui::EndTable();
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

    const float baseScale = canvasSize.x / width;
    const ImVec2 imageSize(width * baseScale * zoom, height * baseScale * zoom);
    const ImVec2 imageTopLeft(canvasTopLeft.x + (canvasSize.x - imageSize.x) * 0.5f + panX, canvasTopLeft.y + (canvasSize.y - imageSize.y) * 0.5f + panY);
    ImGui::GetWindowDrawList()->AddImage(
        ImTextureRef(textureData.GetTexID()),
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
    ImGui::EndTable();
}

void EntityInspectorWindow::displayComponentAttribute(const char* attribute, Colour& colour)
{
    ImGui::Separator();

    const std::string tableLabel = "Table" + std::string(attribute);
    if (!ImGui::BeginTable(tableLabel.c_str(), 2)) {
        return;
    }

    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::TextUnformatted(attribute);
    ImGui::TableNextColumn();

    const std::string colourPickerLabel = "##ColourPicker" + std::string(attribute);
    const glm::vec4 originalColour = colour.toVec4();
    glm::vec4 modifiableColour = colour.toVec4();
    if (ImGui::ColorPicker4(colourPickerLabel.c_str(), &modifiableColour.x, ImGuiColorEditFlags_AlphaBar)) {
        if (modifiableColour != originalColour) {
            const auto toChannel = [](float value) {
                return (std::uint8_t)(std::clamp(value, 0.0f, 1.0f) * 255.0f);
            };

            colour.r = toChannel(modifiableColour.r);
            colour.g = toChannel(modifiableColour.g);
            colour.b = toChannel(modifiableColour.b);
            colour.a = toChannel(modifiableColour.a);
        };
    }

    ImGui::EndTable();
}

void EntityInspectorWindow::update()
{
    if (!isOpen) {
        return;
    }

    const Entity selectedEntity = Engine::get().selectedEntity;
    Scene& scene = Engine::get().getSceneManager()->getCurrentScene();
    ECS& ecs = scene.getECS();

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
        Transform& transform = ecs.getComponent<Transform>(selectedEntity);
        if (ImGui::CollapsingHeader("Transform")) {
            displayComponentAttribute("Position", transform.position);
            displayComponentAttribute("Rotation", transform.rotation);
            displayComponentAttribute("Scale", transform.scale);
        }
    }

    if (ecs.hasComponent<Velocity>(selectedEntity)) {
        Velocity& velocity = ecs.getComponent<Velocity>(selectedEntity);
        if (ImGui::CollapsingHeader("Velocity")) {
            displayComponentAttribute("Velocity", velocity.velocity);
        }
    }

    if (ecs.hasComponent<Model>(selectedEntity)) {
        Model& model = ecs.getComponent<Model>(selectedEntity);
        if (ImGui::CollapsingHeader("Model")) {
            displayComponentAttribute("Visible", model.visible);
            displayComponentAttribute("Primitives", model.primitives);
        }
    }

    if (ecs.hasComponent<Camera>(selectedEntity)) {
        Camera& camera = ecs.getComponent<Camera>(selectedEntity);
        if (ImGui::CollapsingHeader("Camera")) {
            // displayValue("Projection", camera.projectionType == Camera::ProjectionType::PERSPECTIVE ? "Perspective" : "Orthographic");
            displayComponentAttribute("Field of View (degrees)", camera.fov);
            displayComponentAttribute("Orthographic Height", camera.orthographicHeight);
            displayComponentAttribute("Near Plane", camera.nearPlane);
            displayComponentAttribute("Far Plane", camera.farPlane);
            ImGui::TreePop();
        }
    }

    ImGui::End();
}
