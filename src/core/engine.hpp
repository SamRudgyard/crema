#pragma once

#include "core/profiling/profiler.hpp"
#include "core/ecs/ecs.hpp"
#include "core/project/asset_manager.hpp"
#include "core/project/importers/gltf_importer.hpp"
#include "core/project/scene_manager.hpp"
#include "core/time.hpp"
#include "core/window.hpp"
#include "input/input_system.hpp"

class AssetDefaults;
class GLTFImporter;

class Engine
{
public:

    static Engine& get()
    {
        static Engine instance;
        return instance;
    }

    Engine(const Engine&) = delete; // Delete copy constructor
    Engine& operator=(const Engine&) = delete; // Delete copy assignment operator

    Window window;
    Time time;
    InputSystem inputSystem;
    Profiler profiler;

    Entity selectedEntity = INVALID_ENTITY;

    MeshAssetManager* getMeshAssetManager() { return &meshManager; }
    ModelAssetManager* getModelAssetManager() { return &modelManager; }
    MaterialAssetManager* getMaterialAssetManager() { return &materialManager; }
    ShaderAssetManager* getShaderAssetManager() { return &shaderManager; }
    VertexShaderAssetManager* getVertexShaderAssetManager() { return &vertexShaderManager; }
    FragmentShaderAssetManager* getFragmentShaderAssetManager() { return &fragmentShaderManager; }
    TextureAssetManager* getTextureAssetManager() { return &textureManager; }

    GLTFImporter& getGLTFImporter() { return gltfImporter; }
    const SceneManager* getSceneManager() const { return &sceneManager; }
    SceneManager* getSceneManager() { return &sceneManager; }

private:
    Engine() = default;
    ~Engine() = default;

    MeshAssetManager meshManager;
    ModelAssetManager modelManager;
    MaterialAssetManager materialManager;
    ShaderAssetManager shaderManager;
    VertexShaderAssetManager vertexShaderManager;
    FragmentShaderAssetManager fragmentShaderManager;
    TextureAssetManager textureManager;

    GLTFImporter gltfImporter = GLTFImporter(meshManager, materialManager, textureManager);

    SceneManager sceneManager;
};
