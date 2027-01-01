#include <memory>
#include <string>

#include "core/crema.hpp"
#include "core/ecs/components.hpp"
#include "core/project/scene.hpp"
#include "graphics/colour.hpp"
#include "graphics/geometry/geometry_2d.hpp"
#include "graphics/material/material.hpp"
#include "graphics/model_primitive/model_primitive.hpp"
#include "graphics/shader/shader.hpp"
#include "input/input.hpp"
#include "utils.hpp"

class RotateCameraScene : public Scene {
public:
    void onInit() override
    {
        const std::string shadersDirectory = SHADERS_DIR;
        auto& vertexShaderManager = assets.getVertexShaderAssetManager();
        auto& fragmentShaderManager = assets.getFragmentShaderAssetManager();
        auto& shaderManager = assets.getShaderAssetManager();

        Camera camera;
        camera.projectionType = Camera::ProjectionType::ORTHOGRAPHIC;
        camera.nearPlane = -1.0f;
        camera.farPlane = 1.0f;
        cameraEntity = ecs.createEntity();
        ecs.addComponent<Transform>(cameraEntity);
        ecs.addComponent<Camera>(cameraEntity, camera);

        const std::string vertexShaderSource = readFile(shadersDirectory + "/default_vertex_2d.glsl");
        std::shared_ptr<VertexShader> vertexShader = vertexShaderManager.add("default_VertexShader", VertexShader(vertexShaderSource));
        vertexShaderManager.setSourcePath(vertexShader, shadersDirectory + "/default_vertex_2d.glsl");

        const std::string fragmentShaderSource = readFile(shadersDirectory + "/default_fragment_2d.glsl");
        std::shared_ptr<FragmentShader> fragmentShader = fragmentShaderManager.add("default_FragmentShader", FragmentShader(fragmentShaderSource));
        fragmentShaderManager.setSourcePath(fragmentShader, shadersDirectory + "/default_fragment_2d.glsl");

        defaultShader = shaderManager.add("default", Shader(vertexShader, fragmentShader));

        createQuad({-1.25f, 0.0f, 0.0f}, Colour(220, 80, 80));
        createQuad({0.0f, 0.0f, 0.0f}, Colour(240, 200, 90));
        createQuad({1.25f, 0.0f, 0.0f}, Colour(80, 180, 220));
        createQuad({0.0f, 1.15f, 0.0f}, Colour(110, 220, 140));
        createQuad({0.0f, -1.15f, 0.0f}, Colour(170, 120, 230));
    }

    void onUpdate(Input* input, const float deltaTime) override
    {
        Transform& cameraTransform = ecs.getComponent<Transform>(cameraEntity);
        const float rotation = glm::radians(90.0f) * deltaTime;

        if (input->isKeyDown(KeyboardKey::KEY_A)) {
            cameraTransform.rotation.z += rotation;
        }
        if (input->isKeyDown(KeyboardKey::KEY_D)) {
            cameraTransform.rotation.z -= rotation;
        }
    }

private:
    void createQuad(const glm::vec3& position, const Colour& tint)
    {
        auto& materialManager = assets.getMaterialAssetManager();
        auto& meshManager = assets.getMeshAssetManager();

        Mesh mesh = Geometry2D::get()->rect({-0.35f, -0.35f}, {0.35f, 0.35f});

        Material material;
        material.setShader(defaultShader);
        material.setAlbedo(tint);
        std::shared_ptr<Material> materialAsset = materialManager.add("quadMaterial", material);

        std::shared_ptr<Mesh> meshAsset = meshManager.add("quadMesh", mesh);

        Model model;
        model.primitives.emplace_back(meshAsset, materialAsset);

        Transform transform;
        transform.position = position;

        const Entity entity = ecs.createEntity();
        ecs.addComponent<Transform>(entity, transform);
        ecs.addComponent<Model>(entity, model);
    }

    Entity cameraEntity = 0;
    std::shared_ptr<Shader> defaultShader;
};

int main()
{
    Crema crema;
    Engine& engine = crema.getEngine();
    engine.getWindow().title = "2D Example - Custom Rotating Camera";
    engine.getTime().setTargetFPS(60);

    crema.loadScene(std::make_unique<RotateCameraScene>());
    crema.run();
    return 0;
}
