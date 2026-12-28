#pragma once

#include "asset_manager.hpp"
#include "graphics/material/material.hpp"
#include "graphics/mesh/mesh.hpp"
#include "graphics/shader/shader.hpp"
#include "graphics/texture/texture.hpp"
#include "core/project/importers/gltf_importer.hpp"

class Assets
{
public:
    Assets() = default;
    ~Assets() = default;

    AssetManager<Material>& getMaterialAssetManager() { return materials; }
    AssetManager<Mesh>& getMeshAssetManager() { return meshes; }
    AssetManager<Shader>& getShaderAssetManager() { return shaders; }
    AssetManager<FragmentShader>& getFragmentShaderAssetManager() { return fragmentShaders; }
    AssetManager<Texture>& getTextureAssetManager() { return textures; }
    AssetManager<VertexShader>& getVertexShaderAssetManager() { return vertexShaders; }

    GLTFImporter& getGLTFImporter() { return gltfImporter; }

    void removeExpiredAssets()
    {
        materials.removeExpiredAssets();
        meshes.removeExpiredAssets();
        shaders.removeExpiredAssets();
        fragmentShaders.removeExpiredAssets();
        textures.removeExpiredAssets();
        vertexShaders.removeExpiredAssets();
    }

private:
    AssetManager<Material> materials;
    AssetManager<Mesh> meshes;
    AssetManager<Shader> shaders;
    AssetManager<FragmentShader> fragmentShaders;
    AssetManager<Texture> textures;
    AssetManager<VertexShader> vertexShaders;

    GLTFImporter gltfImporter = GLTFImporter(this);
};