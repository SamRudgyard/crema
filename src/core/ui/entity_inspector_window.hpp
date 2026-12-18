#pragma once

#include "ui_window.hpp"

#include <memory>
#include <string>
#include <vector>

#include "glm/glm.hpp"
#include "imgui.h"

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
    std::shared_ptr<Renderer> renderer;

    void displayComponentAttribute(const char* attribute, bool& value);

    void displayComponentAttribute(const char* attribute, float& value);

    void displayComponentAttribute(const char* attribute, const std::string& value);

    void displayComponentAttribute(const char* attribute, std::string& value);

    void displayComponentAttribute(const char* attribute, glm::vec3& value);

    template <typename T>
    void displayComponentAttribute(const char* attribute, std::vector<T>& value);

    void displayComponentAttribute(const char* attribute, ModelPrimitive& primitive);

    void displayComponentAttribute(const char* attribute, glm::mat4& matrix);

    template <typename T>
    void displayComponentAttribute(const char* attribute, const std::shared_ptr<T>& ptr);
    
    void displayComponentAttribute(const char* attribute, Mesh& mesh);
    
    void displayComponentAttribute(const char* attribute, Material& material);
    
    void displayComponentAttribute(const char* attribute, const std::shared_ptr<Texture>& texture);
    
    void displayComponentAttribute(const char* attribute, ImTextureData& textureData);
    
    void displayComponentAttribute(const char* attribute, Colour& colour);
};
