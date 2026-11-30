#include <cmath>
#include <memory>

#include "core/crema.hpp"
#include "core/ecs/components.hpp"
#include "core/engine.hpp"
#include "core/project/scene.hpp"
#include "graphics/geometry/geometry_3d.hpp"
#include "graphics/material/material.hpp"
#include "graphics/model_primitive/model_primitive.hpp"
#include "maths/unit_conversions.hpp"

class TexturedCubeScene : public Scene
{
public:
    void onInit() override
    {
        ECS& ecs = getECS();
        Geometry3D* geometry = Geometry3D::get();

        cameraEntity = ecs.createEntity();
        Transform cameraTransform;
        cameraTransform.position = {5.0f, 5.0f, 5.0f};
        cameraTransform.rotation = {-30.0f*DEG_TO_RAD, 45.0f*DEG_TO_RAD, 0.0f};
        ecs.addComponent<Transform>(cameraEntity, cameraTransform);
        Camera camera;
        camera.fov = 45.0f;
        camera.farPlane = 1000.0f;
        ecs.addComponent<Camera>(cameraEntity, camera);

        cubeEntity = ecs.createEntity();
        ecs.addComponent<Transform>(cubeEntity);
        std::shared_ptr<Material> cubeMaterial = std::make_shared<Material>();
        const std::string assetsDirectory = ASSETS_DIR;
        std::shared_ptr<Texture> albedoTexture = std::make_shared<Texture>(assetsDirectory + "/chequerboard/chequerboard.png", TextureType::DIFFUSE);
        cubeMaterial->setAlbedoTexture(albedoTexture);
        std::shared_ptr<Mesh> cubeMesh = std::make_shared<Mesh>(geometry->cube(2.0f));
        Model cube;
        cube.primitives.emplace_back(cubeMesh, cubeMaterial);
        ecs.addComponent<Model>(cubeEntity, cube);
    }

    void onUpdate() override
    {
        Engine& engine = Engine::get();
        InputSystem& input = engine.inputSystem;
        Transform& cameraTransform = getECS().getComponent<Transform>(cameraEntity);
        const float deltaTime = engine.time.deltaTime;

        Transform& cubeTransform = getECS().getComponent<Transform>(cubeEntity);
        cubeTransform.rotation.y += glm::radians(360.0f) * deltaTime / timePeriod;

        const float pitch = cameraTransform.rotation.x;
        const float yaw = cameraTransform.rotation.y;
        const glm::vec3 forward = glm::normalize(glm::vec3(
            -std::sin(yaw) * std::cos(pitch),
            std::sin(pitch),
            -std::cos(yaw) * std::cos(pitch)));
        const glm::vec3 right = glm::normalize(glm::cross(forward, Y_AXIS));
        const float movementSpeed = input.isKeyDown(KeyboardKey::KEY_LEFT_SHIFT) ? 10.0f : 5.0f;
        const float movement = movementSpeed * deltaTime;

        if (input.isKeyDown(KeyboardKey::KEY_W)) cameraTransform.position += forward * movement;
        if (input.isKeyDown(KeyboardKey::KEY_A)) cameraTransform.position -= right * movement;
        if (input.isKeyDown(KeyboardKey::KEY_S)) cameraTransform.position -= forward * movement;
        if (input.isKeyDown(KeyboardKey::KEY_D)) cameraTransform.position += right * movement;
        if (input.isKeyDown(KeyboardKey::KEY_SPACE)) cameraTransform.position += Y_AXIS * movement;
        if (input.isKeyDown(KeyboardKey::KEY_LEFT_CONTROL)) cameraTransform.position -= Y_AXIS * movement;

        if (input.isMouseButtonDown(MouseButton::BUTTON_RIGHT)) {
            input.setMouseVisibility(false);
            const glm::vec2 mouseDelta = input.getMousePosition() - input.getPreviousMousePosition();
            constexpr float mouseSensitivity = 0.1f;
            cameraTransform.rotation.x -= mouseDelta.y*mouseSensitivity*DEG_TO_RAD;
            cameraTransform.rotation.y -= mouseDelta.x*mouseSensitivity*DEG_TO_RAD;
        } else {
            input.setMouseVisibility(true);
        }
    }

private:
    Entity cameraEntity = 0;
    Entity cubeEntity = 0;
    float timePeriod = 5.0f;
};

int main()
{
    Window window;
    window.title = "3D Example - Textured Cube";
    window.windowSize = glm::vec2(1280.0f, 720.0f);

    Crema crema(window);
    crema.setTargetFPS(60);
    crema.loadScene(std::make_unique<TexturedCubeScene>());
    crema.run();
    return 0;
}
