#include "entity_inspector_window.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "imgui.h"
#include "ImGuizmo.h"
#include "glm/gtc/type_ptr.hpp"

#include "core/engine.hpp"
#include "core/ecs/ecs.hpp"
#include "core/ecs/components.hpp"
#include "graphics/model_primitive/model_primitive.hpp"
#include "graphics/renderer/renderer.hpp"
#include "graphics/texture/texture.hpp"

namespace
{
void displayTransformGizmo(Transform& transform, const ECS& ecs, ImGuizmo::OPERATION operation)
{
    const glm::vec2 framebufferSize = Engine::get().window.framebufferSize;
    const float aspectRatio = framebufferSize.x / std::max(framebufferSize.y, 1.0f);
    glm::mat4 view(1.0f);
    glm::mat4 projection(1.0f);
    bool hasCamera = false;
    bool isOrthographic = false;

    ecs.forEach<Camera, Transform>([&](const Entity&, const Camera& camera, const Transform& cameraTransform) {
        view = camera.getViewMatrix(cameraTransform);
        projection = camera.getProjectionMatrix(aspectRatio);
        isOrthographic = camera.projectionType == Camera::ProjectionType::ORTHOGRAPHIC;
        hasCamera = true;
    });
    if (!hasCamera) {
        return;
    }

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGuizmo::SetRect(viewport->Pos.x, viewport->Pos.y, viewport->Size.x, viewport->Size.y);
    ImGuizmo::SetOrthographic(isOrthographic);

    glm::mat4 matrix = transform.toMatrix();
    if (!ImGuizmo::Manipulate(
        glm::value_ptr(view),
        glm::value_ptr(projection),
        operation,
        ImGuizmo::LOCAL,
        glm::value_ptr(matrix)
    )) {
        return;
    }

    if (operation == ImGuizmo::TRANSLATE) {
        transform.position = glm::vec3(matrix[3]);
    } else {
        float position[3];
        float rotation[3];
        float scale[3];
        ImGuizmo::DecomposeMatrixToComponents(glm::value_ptr(matrix), position, rotation, scale);

        if (operation == ImGuizmo::ROTATE) {
            transform.rotation = glm::radians(glm::vec3(rotation[0], rotation[1], rotation[2]));
        } else if (operation == ImGuizmo::SCALE) {
            transform.scale = glm::vec3(scale[0], scale[1], scale[2]);
        }
    }
}
}

bool EntityInspectorWindow::beginComponent(const std::string& componentName)
{
    if (!ImGui::CollapsingHeader(componentName.c_str())) {
        return false;
    }

    const std::string tableLabel = "Table" + componentName;
    ImGuiTableFlags flags = ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_BordersInnerH;

    if (!ImGui::BeginTable(tableLabel.c_str(), 2, flags)) {
        return false;
    }
    return true;
}

void EntityInspectorWindow::displayAttribute(const std::string& attribute)
{
    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::TextUnformatted(attribute.c_str());
    ImGui::TableNextColumn();
}

void EntityInspectorWindow::displayBool(const std::string& label, bool& value)
{
    displayAttribute(label);
    ImGui::PushID(label.c_str());
    ImGui::Checkbox("##value", &value);
    ImGui::PopID();
}

void EntityInspectorWindow::displayFloat(const std::string& label, float& value)
{
    displayAttribute(label);
    ImGui::PushID(label.c_str());
    ImGui::SetNextItemWidth(100.0f);
    ImGui::InputFloat("##value", &value, 0.0f, 0.0f, "%.3f");
    ImGui::PopID();
}

void EntityInspectorWindow::displayVec3(const std::string& label, glm::vec3& value)
{
    displayAttribute(label);

    static const char* axes[] = { "X", "Y", "Z" };
    static const ImVec4 colours[] = {
        ImVec4(1.0f, 0.25f, 0.25f, 1.0f),
        ImVec4(0.25f, 1.0f, 0.25f, 1.0f),
        ImVec4(0.35f, 0.55f, 1.0f, 1.0f)
    };
    float* values[] = { &value.x, &value.y, &value.z };

    for (unsigned int i = 0; i < 3; i++) {
        ImGui::TextColored(colours[i], "%s", axes[i]);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(100.0f);
        ImGui::PushID(label.c_str());
        ImGui::PushID(axes[i]);
        ImGui::DragFloat("##value", values[i], 0.1f, -100.0f, 100.0f, "%.3f");
        ImGui::PopID();
        ImGui::PopID();
    }
}

void EntityInspectorWindow::displayModelPrimitives(const std::string& label, std::vector<ModelPrimitive>& primitives)
{
    displayAttribute(label);

    ImGui::Text("Number of Primitives: %u", primitives.size());

    if (!ImGui::BeginTabBar("PrimitivesTabBar")) {
        return;
    }

    for (unsigned int i = 0; i < primitives.size(); i++) {
        const std::string tabLabel = "Primitive " + std::to_string(i);
        if (!ImGui::BeginTabItem(tabLabel.c_str())) {
            continue;
        }

        ModelPrimitive& primitive = primitives[i];
        displayMesh(primitive.getMesh());
        displayMaterial(primitive.getMaterial());
        if (ImGui::TreeNodeEx("Local Transform", ImGuiTreeNodeFlags_Framed)) {
            glm::mat4 localTransform = primitive.getLocalTransform();
            displayMat4(localTransform);
            ImGui::TreePop();
        }

        ImGui::EndTabItem();
    }

    ImGui::EndTabBar();
}

void EntityInspectorWindow::displayMat4(glm::mat4& matrix)
{
    ImGui::BeginTable("TableMat4", 4);

    for (unsigned int row = 0; row <= 3; row++) {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::Text("%.3f", matrix[row].x);
        ImGui::TableNextColumn();
        ImGui::Text("%.3f", matrix[row].y);
        ImGui::TableNextColumn();
        ImGui::Text("%.3f", matrix[row].z);
        ImGui::TableNextColumn();
        ImGui::Text("%.3f", matrix[row].w);
    }

    ImGui::EndTable();
}

void EntityInspectorWindow::displayMesh(const std::shared_ptr<Mesh>& mesh)
{
    if (!ImGui::TreeNodeEx("Mesh", ImGuiTreeNodeFlags_Framed)) {
        return;
    }

    const auto& positions = mesh->getPositions();
    const auto& normals = mesh->getNormals();
    const auto& textureCoords = mesh->getTextureCoords();
    const auto& tangents = mesh->getTangents();
    const std::vector<unsigned int> indices = mesh->getIndices();

    ImGui::TextUnformatted("Draw Mode:");
    ImGui::SameLine();
    static DrawMode selectedDrawMode = mesh->getDrawMode();
    if (ImGui::RadioButton("Triangles", selectedDrawMode == DrawMode::TRIANGLES)) {
        mesh->setDrawMode(DrawMode::TRIANGLES);
    }
    ImGui::SameLine();
    if (ImGui::RadioButton("Lines", selectedDrawMode == DrawMode::LINES)) {
        mesh->setDrawMode(DrawMode::LINES);
    }

    ImGui::Text("Number of Positions: %u", positions.size());
    ImGui::Text("Number of Normals: %u", normals.size());
    ImGui::Text("Number of Texture Coords: %u", textureCoords.size());
    ImGui::Text("Number of Tangents: %u", tangents.size());
    ImGui::Text("Number of Indices: %u", indices.size());

    ImGui::TreePop();
}

void EntityInspectorWindow::displayMaterial(const std::shared_ptr<Material>& material) {
    if (!ImGui::TreeNodeEx("Material", ImGuiTreeNodeFlags_Framed)) {
        return;
    }

    Colour modifiableAlbedo = material->getAlbedo();
    if (ImGui::TreeNodeEx("Albedo", ImGuiTreeNodeFlags_Framed)) {
        displayColour("Albedo", modifiableAlbedo);
        ImGui::TreePop();
    }
    if (modifiableAlbedo != material->getAlbedo()) {
        material->setAlbedo(modifiableAlbedo);
    }

    displayTexture(material->getAlbedoTexture());
    displayTexture(material->getSpecularTexture());
    displayTexture(material->getNormalTexture());

    ImGui::TreePop();
}

void EntityInspectorWindow::displayTexture(const std::shared_ptr<Texture>& texture)
{
    if (!texture) {
        ImGui::TextColored(ImVec4(1.0f, 0.25f, 0.25f, 1.0f), "nullptr");
        return;
    }

    std::string label;
    switch (texture->getType()) {
    case TextureType::DIFFUSE:
        label = "Albedo Texture";
        break;
    case TextureType::NORMAL:
        label = "Normal Texture";
        break;
    case TextureType::SPECULAR:
        label = "Specular Texture";
        break;
    default:
        Console::get().error("[EntityInspectorWindow::displayTexture] Unknown texture type!");
    }

    if (!ImGui::TreeNodeEx(label.c_str(), ImGuiTreeNodeFlags_Framed)) {
        return;
    }

    ImGui::TextWrapped("File Path: %s", texture->getPath().c_str());
    const std::string resolution = std::to_string(texture->getWidth()) + " x " + std::to_string(texture->getHeight());
    ImGui::Text("Resolution: %s", resolution.c_str());

    if (renderer) {
        ImTextureData textureData;
        textureData.Create(ImTextureFormat_RGBA32, texture->getWidth(), texture->getHeight());
        textureData.SetTexID(renderer->getTextureID(texture));
        displayInteractiveTexture(textureData);
    }
    ImGui::TreePop();
}

void EntityInspectorWindow::displayInteractiveTexture(ImTextureData& textureData)
{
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
    if (width == 0.0f || height == 0.0f) {
        ImGui::TextUnformatted("No image data");
        return;
    }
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
}

void EntityInspectorWindow::displayColour(const std::string& label, Colour& colour)
{
    ImGui::PushID(label.c_str());
    const glm::vec4 originalColour = colour.toVec4();
    glm::vec4 modifiableColour = colour.toVec4();
    if (ImGui::ColorPicker4("##ColourPicker", &modifiableColour.x, ImGuiColorEditFlags_AlphaBar)) {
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
    ImGui::PopID();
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

    Transform* selectedTransform = nullptr;
    if (ecs.hasComponent<Transform>(selectedEntity)) {
        Transform& transform = ecs.getComponent<Transform>(selectedEntity);
        selectedTransform = &transform;
        if (beginComponent("Transform")) {
            displayAttribute("Gizmo");
            if (ImGui::RadioButton("Move", transformGizmoOperation == ImGuizmo::TRANSLATE)) {
                transformGizmoOperation = ImGuizmo::TRANSLATE;
            }
            ImGui::SameLine();
            if (ImGui::RadioButton("Rotate", transformGizmoOperation == ImGuizmo::ROTATE)) {
                transformGizmoOperation = ImGuizmo::ROTATE;
            }
            ImGui::SameLine();
            if (ImGui::RadioButton("Scale", transformGizmoOperation == ImGuizmo::SCALE)) {
                transformGizmoOperation = ImGuizmo::SCALE;
            }
            displayVec3("Position", transform.position);
            displayVec3("Rotation", transform.rotation);
            displayVec3("Scale", transform.scale);
            ImGui::EndTable();
        }
    }

    if (ecs.hasComponent<Velocity>(selectedEntity)) {
        Velocity& velocity = ecs.getComponent<Velocity>(selectedEntity);
        if (beginComponent("Velocity")) {
            displayVec3("Velocity", velocity.velocity);
            ImGui::EndTable();
        }
    }

    if (ecs.hasComponent<Model>(selectedEntity)) {
        Model& model = ecs.getComponent<Model>(selectedEntity);
        if (beginComponent("Model")) {
            displayBool("Visible", model.visible);
            displayModelPrimitives("Primitives", model.primitives);
            ImGui::EndTable();
        }
    }

    if (ecs.hasComponent<Camera>(selectedEntity)) {
        Camera& camera = ecs.getComponent<Camera>(selectedEntity);
        if (beginComponent("Camera")) {
            // displayValue("Projection", camera.projectionType == Camera::ProjectionType::PERSPECTIVE ? "Perspective" : "Orthographic");
            displayFloat("Field of View (degrees)", camera.fov);
            displayFloat("Orthographic Height", camera.orthographicHeight);
            displayFloat("Near Plane", camera.nearPlane);
            displayFloat("Far Plane", camera.farPlane);
            ImGui::EndTable();
        }
    }

    ImGui::End();

    if (selectedTransform) {
        displayTransformGizmo(*selectedTransform, ecs, transformGizmoOperation);
    }
}
