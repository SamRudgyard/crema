#include "opengl_renderer.hpp"

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

#include "glm/gtc/type_ptr.hpp"
#include "imgui_impl_opengl3.h"

#include "core/window.hpp"
#include "core/console/console.hpp"
#include "core/ecs/components.hpp"
#include "core/project/scene.hpp"
#include "core/profiling/profile_method.hpp"
#include "input/input_system.hpp"
#include "graphics/colour.hpp"
#include "graphics/material/material.hpp"
#include "graphics/mesh/mesh.hpp"
#include "graphics/model_primitive/model_primitive.hpp"
#include "graphics/shader/shader.hpp"
#include "graphics/texture/texture.hpp"
#include "utils.hpp"

OpenGLRenderer::~OpenGLRenderer()
{
    Console::get().log("[OpenGLRenderer] Shutting down...");

    for (auto& shaderEntry : shaders) {
        releaseShader(shaderEntry.second);
    }

    for (auto& meshEntry : meshes) {
        releaseMesh(meshEntry.second);
    }

    for (auto& textureEntry : textures) {
        releaseTexture(textureEntry.second);
    }

    releaseMousePickingTexture();

    shaders.clear();
    meshes.clear();
    textures.clear();
}

void OpenGLRenderer::initialiseGraphics(void* loaderFunc)
{
    gladLoadGLLoader((GLADloadproc)loaderFunc);

    const GLubyte* version = glGetString(GL_VERSION);
    if (!version) {
        Console::get().error("[OpenGL] Failed to retrieve OpenGL version");
    } else {
        Console::get().log("[OpenGL] Found OpenGL version " + std::string(reinterpret_cast<const char*>(version)));
    }

    glCheckError();

    glEnable(GL_DEPTH_TEST);                                // Enable depth testing
    glDepthFunc(GL_LESS);                                   // Type of depth testing to apply
    glClearDepth(1.0f);                                     // Clear depth buffer to farthest
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);      // Colour blending, determines how pixel colours are combined
    glEnable(GL_BLEND);                                     // Enable colour blending (required for transparencies)
    glCullFace(GL_BACK);                                    // Cull back faces
    glFrontFace(GL_CCW);                                    // Front faces are counter clockwise
    glEnable(GL_CULL_FACE);                                 // Enable backface culling

    initialiseMousePickingTexture();
}

void OpenGLRenderer::initialiseImGui()
{
    ImGui_ImplOpenGL3_Init("#version 330");
}

void OpenGLRenderer::newUIFrame()
{
    ImGui_ImplOpenGL3_NewFrame();
}

void OpenGLRenderer::renderUI()
{
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void OpenGLRenderer::shutdownUI()
{
    ImGui_ImplOpenGL3_Shutdown();
}

void OpenGLRenderer::clearBackground(const glm::vec4& colour)
{
    CREMA_PROFILE_METHOD();

    glClearColor(colour.r, colour.g, colour.b, colour.a);
    clearScreenBuffer();
}

void OpenGLRenderer::clearScreenBuffer()
{
    CREMA_PROFILE_METHOD();

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void OpenGLRenderer::releaseExpiredResources()
{
    CREMA_PROFILE_METHOD();

    releaseExpiredShaders();
    releaseExpiredMeshes();
    releaseExpiredTextures();
}

void OpenGLRenderer::setViewport(int x, int y, int width, int height)
{
    CREMA_PROFILE_METHOD();

    if (width < 0) {
        Console::get().error("[OpenGLRenderer::setViewport] Viewport width cannot be -ve: " + std::to_string(width));
        return;
    }
    if (height < 0) {
        Console::get().error("[OpenGLRenderer::setViewport] Viewport height cannot be -ve: " + std::to_string(height));
        return;
    }

    glViewport(x, y, width, height);
}

Entity OpenGLRenderer::getSelectedEntity(const Scene& scene)
{
    CREMA_PROFILE_METHOD();

    if (mousePickingTexture.width != window->framebufferSize.x || mousePickingTexture.height != window->framebufferSize.y) {
        // Change in size of the framebuffer - need to regenerate texture!
        initialiseMousePickingTexture();
    }

    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, mousePickingTexture.fbo); // Inform driver that we plan to write
    const GLuint clearValue = INVALID_ENTITY;
    glClearBufferuiv(GL_COLOR, 0, &clearValue); // Clear 0th index of draw buffer with INVALID_ENTITY
    glClear(GL_DEPTH_BUFFER_BIT);

    static const std::string shadersDirectory = SHADERS_DIR;
    static const std::string vertexSource = readFile(shadersDirectory + "/mouse_picking_vertex.glsl");
    static const std::string fragmentSource = readFile(shadersDirectory + "/mouse_picking_fragment.glsl");
    static const std::shared_ptr<VertexShader> vertexShader = std::make_shared<VertexShader>(vertexSource);
    static const std::shared_ptr<FragmentShader> fragmentShader = std::make_shared<FragmentShader>(fragmentSource);
    static const std::shared_ptr<Shader> pickingShader = std::make_shared<Shader>(vertexShader, fragmentShader);
    if (shaders.find(pickingShader) == shaders.end()) {
        uploadShader(pickingShader);
    }
    const ShaderBuffer pickingShaderBuffer = shaders.at(pickingShader);
    glUseProgram(pickingShaderBuffer.id);

    const float framebufferAspectRatio = window->framebufferSize.x / std::max(window->framebufferSize.y, 1.0f);
    const ECS& ecs = scene.getECS();
    ecs.forEach<Camera, Transform>([&](const Entity&, const Camera& camera, const Transform& transform) {
        setUniformMat4(pickingShaderBuffer.id, "cameraMatrix", camera.getCameraMatrix(transform, framebufferAspectRatio));
    });
    ecs.forEach<Model, Transform>([&](const Entity& entity, const Model& model, const Transform& transform) {
        if (!model.visible) {
            return;
        }

        setUniformUInt(pickingShaderBuffer.id, "entity", entity);

        for (const ModelPrimitive& primitive : model.primitives) {
            const std::shared_ptr<Mesh>& mesh = primitive.getMesh();
            if (!mesh) {
                continue;
            }

            setUniformMat4(pickingShaderBuffer.id, "model", transform.toMatrix() * primitive.getLocalTransform());

            uploadMesh(mesh);
            glBindVertexArray(this->meshes[mesh].vao);
            glDrawElements(GL_TRIANGLES, mesh->getNumIndices(), GL_UNSIGNED_INT, NULL);
        }
    });

    glUseProgram(0); // Unbind shader program
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0); // Bind back the default framebuffer

    // Now find the entity that was clicked
    glBindFramebuffer(GL_READ_FRAMEBUFFER, mousePickingTexture.fbo); // Inform driver that we plan to read
    glReadBuffer(GL_COLOR_ATTACHMENT0);

    const glm::vec2 mousePosition = input->getMousePosition();
    const glm::vec2 mousePosInFramebufferSpace = mousePosition * window->framebufferSize / window->windowSize;
    const int framebufferHeight = window->framebufferSize.y;
    const int x = mousePosInFramebufferSpace.x;
    const int y = framebufferHeight - mousePosInFramebufferSpace.y - 1;
    Entity selectedEntity = INVALID_ENTITY;

    glReadPixels(x, y, 1, 1, GL_RED_INTEGER, GL_UNSIGNED_INT, &selectedEntity);

    // Clean up
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    return selectedEntity;
}

void OpenGLRenderer::render(const Scene& scene)
{
    CREMA_PROFILE_METHOD();

    const ECS& ecs = scene.getECS();

    const glm::vec2 framebufferSize = window->framebufferSize;
    const float framebufferAspectRatio = framebufferSize.x / std::max(framebufferSize.y, 1.0f);

    ecs.forEach<Model, Transform>([&](const Entity& entity, const Model& model, const Transform& transform) {
        if (!model.visible) {
            return;
        }

        for (const ModelPrimitive& primitive : model.primitives) {
            const std::shared_ptr<Mesh>& mesh = primitive.getMesh();
            if (!mesh) {
                 Console::get().error("[OpenGLRenderer::render] Invalid mesh.");
                return;
            }

            const std::shared_ptr<Material>& material = primitive.getMaterial();
            if (!material) {
                Console::get().error("[OpenGLRenderer::render] Invalid material.");
                return;
            }

            const std::shared_ptr<Shader>& shader = material->getShader();
            if (!shader) {
                Console::get().error("[OpenGLRenderer::render] Invalid shader.");
                return;
            }

            const glm::mat4& localTransform = primitive.getLocalTransform();

            uploadMesh(mesh);
            uploadMaterial(material);

            const unsigned int shaderProgramID = this->shaders[shader].id;
            glUseProgram(shaderProgramID);
            glCheckError();

            unsigned int textureUnit = 0;
            std::shared_ptr<Texture> albedoTexture = material->getAlbedoTexture();
            std::shared_ptr<Texture> specularTexture = material->getSpecularTexture();

            if (albedoTexture) {
                bindTexture(shaderProgramID, textureUnit++, "diffuse0", albedoTexture);
            }
            if (specularTexture) {
                bindTexture(shaderProgramID, textureUnit++, "specular0", specularTexture);
            }

            ecs.forEach<Camera, Transform>([&](const Entity& entity, const Camera& camera, const Transform& transform) {
                setUniformMat4(shaderProgramID, "cameraMatrix", camera.getCameraMatrix(transform, framebufferAspectRatio));
                setUniformVec3(shaderProgramID, "cameraPosition", transform.position);
            });

            setUniformVec3(shaderProgramID, "lightPosition", glm::vec3(5.0f, 5.0f, 5.0f));
            setUniformVec3(shaderProgramID, "lightColour", glm::vec3(1.0f, 1.0f, 1.0f));
            setUniformVec3(shaderProgramID, "ambientColour", glm::vec3(0.2f, 0.2f, 0.2f));

            for (const ShaderUniform& uniform : material->getUniforms()) {
                const char* uniformName = uniform.name.c_str();
                if (const int* intUniform = std::get_if<int>(&uniform.value)) {
                    setUniformInt(shaderProgramID, uniformName, *intUniform);
                } else if (const float* floatUniform = std::get_if<float>(&uniform.value)) {
                    setUniformFloat(shaderProgramID, uniformName, *floatUniform);
                } else if (const glm::vec2* vec2Uniform = std::get_if<glm::vec2>(&uniform.value)) {
                    setUniformVec2(shaderProgramID, uniformName, *vec2Uniform); 
                } else if (const glm::vec3* vec3Uniform = std::get_if<glm::vec3>(&uniform.value)) {
                    setUniformVec3(shaderProgramID, uniformName, *vec3Uniform);
                } else if (const glm::vec4* vec4Uniform = std::get_if<glm::vec4>(&uniform.value)) {
                    setUniformVec4(shaderProgramID, uniformName, *vec4Uniform);
                } else if (const Colour* colourUniform = std::get_if<Colour>(&uniform.value)) {
                    setUniformVec4(shaderProgramID, uniformName, colourUniform->toVec4());
                } else if (const glm::mat4* mat4Uniform = std::get_if<glm::mat4>(&uniform.value)) {
                    setUniformMat4(shaderProgramID, uniformName, *mat4Uniform);
                } else {
                    Console::get().error("[OpenGLRenderer::render] Unsupported uniform type for uniform '" + uniform.name + "'");
                }
            }

            const glm::mat4 model = transform.toMatrix() * localTransform;
            setUniformMat4(shaderProgramID, "model", model);
            const glm::mat3 normal = glm::transpose(glm::inverse(glm::mat3(model)));
            setUniformMat3(shaderProgramID, "normalMatrix", normal);
            setUniformInt(shaderProgramID, "useLighting", mesh->hasAttribute(AttributeType::NORMAL) ? 1 : 0);

            glBindVertexArray(this->meshes[mesh].vao);
            glDrawElements(
                mesh->getDrawMode() == DrawMode::LINES ? GL_LINES : GL_TRIANGLES,
                (GLsizei)(mesh->getNumIndices()),
                GL_UNSIGNED_INT,
                nullptr
            );

            glCheckError();
        }
    });

    glBindVertexArray(0);
    glActiveTexture(GL_TEXTURE0);
    glUseProgram(0);
    glCheckError();
}

unsigned int OpenGLRenderer::getTextureID(const std::shared_ptr<Texture>& texture)
{
    CREMA_PROFILE_METHOD();

    if (!texture) {
        Console::get().error("[OpenGLRenderer::getTextureBuffer] Attempting to get texture buffer for texture not loaded to GPU");
        return 0;
    }

    if (textures.find(texture) == textures.end()) {
        Console::get().error("[OpenGLRenderer::getTextureBuffer] Attempting to get texture buffer for texture not loaded to GPU");
        return 0;
    }

    std::weak_ptr<Texture> textureKey = texture;
    return textures[textureKey].id;
}


void OpenGLRenderer::uploadShader(const std::shared_ptr<Shader>& shader)
{
    CREMA_PROFILE_METHOD();

    if (!shader) {
        return;
    }

    if (shaders.find(shader) != shaders.end()) {
        // Currently no functionality to adjust Shader vertex/fragment code
        // on the fly, so return if found.
        return;
    }

    std::shared_ptr<VertexShader> vertexShader = shader->getVertexShader();
    std::shared_ptr<FragmentShader> fragmentShader = shader->getFragmentShader();
    if (!vertexShader || !fragmentShader) {
        Console::get().error("[OpenGLRenderer::uploadShader] Shader references a missing vertex or fragment shader asset.");
        return;
    }

    Console& console = Console::get();

    unsigned int vertexID, fragmentID;
    vertexID = glCreateShader(GL_VERTEX_SHADER);
    fragmentID = glCreateShader(GL_FRAGMENT_SHADER);
    glCheckError();

    // Compile vertex shader
    const char* vertexCString = vertexShader->getSource().c_str();
    glShaderSource(vertexID, 1, &vertexCString, NULL);
    glCompileShader(vertexID);
    glCheckError();

    // Check for compilation errors
    int success;
    char infoLog[512];
    glGetShaderiv(vertexID, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(vertexID, 512, NULL, infoLog);
        console.error("[OpenGLRenderer::uploadShader] Vertex shader compilation failed: " + std::string(infoLog));
    }

    console.logOnDebug("[OpenGLRenderer::uploadShader] Vertex shader successfully compiled.");

    // Compile fragment shader
    const char* fragmentCString = fragmentShader->getSource().c_str();
    glShaderSource(fragmentID, 1, &fragmentCString, NULL);
    glCompileShader(fragmentID);
    glCheckError();

    // Check for compilation errors
    glGetShaderiv(fragmentID, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(fragmentID, 512, NULL, infoLog);
        console.error("[OpenGLRenderer::uploadShader] Fragment shader compilation failed: " + std::string(infoLog));
    }

    console.logOnDebug("[OpenGLRenderer::uploadShader] Fragment shader successfully compiled.");

    // Link shaders into a program
    GLuint programID = glCreateProgram();
    glAttachShader(programID, vertexID);
    glAttachShader(programID, fragmentID);
    glLinkProgram(programID);
    glCheckError();

    // Check for linking errors
    glGetProgramiv(programID, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(programID, 512, NULL, infoLog);
        console.error("[OpenGLRenderer::uploadShader] Shader program linking failed: " + std::string(infoLog));
    }

    console.logOnDebug("[OpenGLRenderer::uploadShader] Shader program successfully linked.");

    // Clean up shaders
    glDeleteShader(vertexID);
    glDeleteShader(fragmentID);
    glCheckError();

    // Store the compiled shader directly in the map entry.
    std::weak_ptr<Shader> shaderKey = shader;
    shaders[shaderKey].id = programID;

    Console::get().logOnDebug("[OpenGLRenderer::uploadShader] Successfully uploaded Shader to GPU.");
}

void OpenGLRenderer::uploadMesh(const std::shared_ptr<Mesh>& mesh)
{
    CREMA_PROFILE_METHOD();

    if (!mesh) {
        return;
    }

    if (!mesh->isAnyDirty()) {
        return;
    }

    MeshBuffer meshBuffer;
    glGenVertexArrays(1, &meshBuffer.vao);
    glBindVertexArray(meshBuffer.vao);
    glCheckError();

    const bool uploadPositions = mesh->isDirty(AttributeType::POSITION);
    const bool uploadNormals = mesh->isDirty(AttributeType::NORMAL);
    const bool uploadTexCoords = mesh->isDirty(AttributeType::TEXCOORD);
    const bool uploadTangents = mesh->isDirty(AttributeType::TANGENT);
    const bool uploadIndices = mesh->isDirty(AttributeType::INDICES);

    if (uploadPositions) {
        if (!mesh->hasAttribute(AttributeType::POSITION)) {
            Console::get().error("[OpenGLRenderer::uploadMesh] Provided Mesh has no position data");
            return;
        }

        const bool alreadyHasPositionVBO = meshBuffer.positionVBO != 0;

        if (alreadyHasPositionVBO) {
            // If a position VBO already exists, we need to delete it,
            // otherwise we will have a memory leak.
            glDeleteBuffers(1, &meshBuffer.positionVBO);
            meshBuffer.positionVBO = 0;
        }

        meshBuffer.positionVBO = enableVertexBuffer(mesh->getPositions(), AttributeType::POSITION, false);
        mesh->clean(AttributeType::POSITION);
        glCheckError();
    }
    
    if (uploadNormals) {
        const bool alreadyHasNormalVBO = meshBuffer.normalVBO != 0;

        if (alreadyHasNormalVBO) {
            glDeleteBuffers(1, &meshBuffer.normalVBO);
            meshBuffer.normalVBO = 0;
        }

        if (mesh->hasAttribute(AttributeType::NORMAL)) {
            meshBuffer.normalVBO = enableVertexBuffer(mesh->getNormals(), AttributeType::NORMAL, false);
        } else {
            glDisableVertexAttribArray((unsigned int)(AttributeType::NORMAL));
            glVertexAttrib3fv((unsigned int)(AttributeType::NORMAL), glm::value_ptr(glm::vec3(0.0f, 0.0f, 1.0f)));
        }
        mesh->clean(AttributeType::NORMAL);
        glCheckError();
    }

    if (uploadTexCoords) {
        const bool alreadyHasTexCoordVBO = meshBuffer.texCoordVBO != 0;

        if (alreadyHasTexCoordVBO) {
            glDeleteBuffers(1, &meshBuffer.texCoordVBO);
            meshBuffer.texCoordVBO = 0;
        }
        
        if (mesh->hasAttribute(AttributeType::TEXCOORD)) {
            meshBuffer.texCoordVBO = enableVertexBuffer(mesh->getTextureCoords(), AttributeType::TEXCOORD, false);
        } else {
            glDisableVertexAttribArray((unsigned int)(AttributeType::TEXCOORD));
            glVertexAttrib2fv((unsigned int)(AttributeType::TEXCOORD), glm::value_ptr(glm::vec2(0.0f, 0.0f)));
        }
        mesh->clean(AttributeType::TEXCOORD);
        glCheckError();
    }

    if (uploadTangents) {
        const bool alreadyHasTangentVBO = meshBuffer.tangentVBO != 0;

        if (alreadyHasTangentVBO) {
            glDeleteBuffers(1, &meshBuffer.tangentVBO);
            meshBuffer.tangentVBO = 0;
        }

        if (mesh->hasAttribute(AttributeType::TANGENT)) {
            meshBuffer.tangentVBO = enableVertexBuffer(mesh->getTangents(), AttributeType::TANGENT, false);
        } else {
            glDisableVertexAttribArray((unsigned int)(AttributeType::TANGENT));
            glVertexAttrib4fv((unsigned int)(AttributeType::TANGENT), glm::value_ptr(glm::vec4(1.0f, 0.0f, 0.0f, 1.0f)));
        }
        mesh->clean(AttributeType::TANGENT);
        glCheckError();
    }    

    if (uploadIndices) {
        // Generate element buffer object (EBO) for indices
        std::vector<unsigned int> indices = mesh->getIndices();

        const bool alreadyHasEBO = meshBuffer.ebo != 0;

        if (alreadyHasEBO) {
            glDeleteBuffers(1, &meshBuffer.ebo);
            meshBuffer.ebo = 0;
        }

        glGenBuffers(1, &meshBuffer.ebo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, meshBuffer.ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size()*sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);
        glCheckError();
        mesh->clean(AttributeType::INDICES);
    }

    meshes[mesh] = meshBuffer;

    // Unbind all to prevent accidental modification
    glBindVertexArray(0);                       // Unbind VAO first
    glBindBuffer(GL_ARRAY_BUFFER, 0);           // Then unbind VBO
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);   // Finally unbind EBO
    glCheckError();

    Console::get().logOnDebug("[OpenGLRenderer::uploadMesh] Successfully uploaded Mesh to GPU.");
}

void OpenGLRenderer::uploadMaterial(const std::shared_ptr<Material>& material)
{
    CREMA_PROFILE_METHOD();

    if (!material) {
        return;
    }

    std::shared_ptr<Shader> shader = material->getShader();
    if (!shader) {
        Console::get().error("[OpenGLRenderer::uploadMaterial] Material has no shader.");
        return;
    }
    std::shared_ptr<Texture> albedoTexture = material->getAlbedoTexture();
    if (!albedoTexture) {
        Console::get().error("[OpenGLRenderer::uploadMaterial] Material has no albedo texture.");
        return;
    }
    std::shared_ptr<Texture> specularTexture = material->getSpecularTexture();
    if (!specularTexture) {
        Console::get().error("[OpenGLRenderer::uploadMaterial] Material has no specular texture.");
        return;
    }
    std::shared_ptr<Texture> normalTexture = material->getNormalTexture();
    if (!normalTexture) {
        Console::get().error("[OpenGLRenderer::uploadMaterial] Material has no normal texture.");
        return;
    }
    
    uploadShader(shader);
    uploadTexture(albedoTexture);
    uploadTexture(specularTexture);
    uploadTexture(normalTexture);
}

void OpenGLRenderer::uploadTexture(const std::shared_ptr<Texture>& texture)
{
    CREMA_PROFILE_METHOD();

    if (!texture) {
        return;
    }

    const std::string& texturePath = texture->getPath();

    if (textures.find(texture) != textures.end()) {
        return; // Texture already uploaded, so return
    }

    std::weak_ptr<Texture> textureKey = texture;
    TextureBuffer& textureBuffer = textures[textureKey];

    // By default, OpenGL writes to a default framebuffer
    // provided by the windowing system (index 0). Alternatively,
    // framebuffer objects (fbo) can be used to store content
    // not directly visible.

    glGenTextures(1, &textureBuffer.id);
    glBindTexture(GL_TEXTURE_2D, textureBuffer.id);
    glCheckError();

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glCheckError();

    const unsigned int width = texture->getWidth();
    const unsigned int height = texture->getHeight();
    const unsigned int nColourChannels = texture->getNumberColourChannels();
    const unsigned char* pixelBuffer = texture->getPixelBuffer();

    if (nColourChannels == 4) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixelBuffer);
    } else if (nColourChannels == 3) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, pixelBuffer);
    } else if (nColourChannels == 1) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, width, height, 0, GL_RED, GL_UNSIGNED_BYTE, pixelBuffer);
    } else {
        glBindTexture(GL_TEXTURE_2D, 0);
        releaseTexture(textureBuffer);
        textures.erase(textureKey);
        Console::get().error("[OpenGLRenderer::uploadTexture] Invalid number of colour channels (expected 1, 3, or 4, but got " + std::to_string(nColourChannels) + ")");
        return;
    }
    glCheckError();

    Console::get().logOnDebug("[OpenGLRenderer::uploadTexture] Successfully uploaded Texture '" + texturePath + "' to GPU.");

    glGenerateMipmap(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, 0);
    glCheckError();
}

void OpenGLRenderer::initialiseMousePickingTexture()
{
    CREMA_PROFILE_METHOD();

    // Delete previous textures from GPU if needed
    releaseMousePickingTexture();

    mousePickingTexture.width = window->framebufferSize.x;
    mousePickingTexture.height = window->framebufferSize.y;

    glGenFramebuffers(1, &(mousePickingTexture.fbo));
    glBindFramebuffer(GL_FRAMEBUFFER, mousePickingTexture.fbo);
    glGenTextures(1, &(mousePickingTexture.pickingTextureID));
    glBindTexture(GL_TEXTURE_2D, mousePickingTexture.pickingTextureID);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R32UI, (int)mousePickingTexture.width, (int)mousePickingTexture.height, 0, GL_RED_INTEGER, GL_UNSIGNED_INT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, mousePickingTexture.pickingTextureID, 0);
    glGenTextures(1, &(mousePickingTexture.depthTextureID));
    glBindTexture(GL_TEXTURE_2D, mousePickingTexture.depthTextureID);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, (int)mousePickingTexture.width, (int)mousePickingTexture.height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, mousePickingTexture.depthTextureID, 0);

    glCheckError();

    // Restore to defaults
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    glCheckError();
}

unsigned int OpenGLRenderer::enableVertexBuffer(const std::vector<glm::vec2>& data, AttributeType attribute, bool useDynamicDraw)
{
    CREMA_PROFILE_METHOD();

    unsigned int vbo;
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, data.size()*sizeof(glm::vec2), data.data(), useDynamicDraw ? GL_DYNAMIC_DRAW : GL_STATIC_DRAW);

    glVertexAttribPointer((unsigned int)(attribute), 2, GL_FLOAT, GL_FALSE, 0, (void*)0);
    glEnableVertexAttribArray((unsigned int)(attribute));
    
    glCheckError();

    return vbo;
}


unsigned int OpenGLRenderer::enableVertexBuffer(const std::vector<glm::vec3>& data, AttributeType attribute, bool useDynamicDraw)
{
    CREMA_PROFILE_METHOD();
    
    unsigned int vbo;
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, data.size()*sizeof(glm::vec3), data.data(), useDynamicDraw ? GL_DYNAMIC_DRAW : GL_STATIC_DRAW);

    glVertexAttribPointer((unsigned int)(attribute), 3, GL_FLOAT, GL_FALSE, 0, (void*)0);
    glEnableVertexAttribArray((unsigned int)(attribute));

    glCheckError();

    return vbo;
}

unsigned int OpenGLRenderer::enableVertexBuffer(const std::vector<glm::vec4>& data, AttributeType attribute, bool useDynamicDraw)
{
    CREMA_PROFILE_METHOD();

    unsigned int vbo;
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, data.size()*sizeof(glm::vec4), data.data(), useDynamicDraw ? GL_DYNAMIC_DRAW : GL_STATIC_DRAW);

    glVertexAttribPointer((unsigned int)(attribute), 4, GL_FLOAT, GL_FALSE, 0, (void*)0);
    glEnableVertexAttribArray((unsigned int)(attribute));

    glCheckError();

    return vbo;
}

void OpenGLRenderer::bindTexture(
    GLuint programID,
    GLuint textureUnit,
    const char* uniformName,
    const std::shared_ptr<Texture>& texture
)
{
    CREMA_PROFILE_METHOD();

    auto it = textures.find(texture);
    if (it == textures.end()) {
        Console::get().error("[OpenGLRenderer::bindTexture] Attempting to bind texture that hasn't been uploaded!");
        return;
    }

    glActiveTexture(GL_TEXTURE0 + textureUnit);
    glBindTexture(GL_TEXTURE_2D, it->second.id);
    setUniformInt(programID, uniformName, (int)textureUnit);

    glCheckError();
}

void OpenGLRenderer::releaseExpiredTextures()
{
    for (auto it = textures.begin(); it != textures.end();) {
        if (it->first.expired()) {
            releaseTexture(it->second);
            it = textures.erase(it);
        } else {
            ++it;
        }
    }
}

void OpenGLRenderer::releaseExpiredMeshes()
{
    for (auto it = meshes.begin(); it != meshes.end();) {
        if (it->first.expired()) {
            releaseMesh(it->second);
            it = meshes.erase(it);
        } else {
            ++it;
        }
    }
}

void OpenGLRenderer::releaseExpiredShaders()
{
    for (auto it = shaders.begin(); it != shaders.end();) {
        if (it->first.expired()) {
            releaseShader(it->second);
            it = shaders.erase(it);
        } else {
            ++it;
        }
    }
}

void OpenGLRenderer::setUniformUInt(GLuint programID, const char* uniformName, unsigned int value)
{
    CREMA_PROFILE_METHOD();

    const GLint location = glGetUniformLocation(programID, uniformName);
    if (location >= 0) {
        glUniform1ui(location, value);
    }

    glCheckError();
}

void OpenGLRenderer::setUniformInt(GLuint programID, const char* uniformName, int value)
{
    CREMA_PROFILE_METHOD();

    const GLint location = glGetUniformLocation(programID, uniformName);
    if (location >= 0) {
        glUniform1i(location, value);
    }

    glCheckError();
}

void OpenGLRenderer::setUniformFloat(GLuint programID, const char* uniformName, float value)
{
    CREMA_PROFILE_METHOD();

    const GLint location = glGetUniformLocation(programID, uniformName);
    if (location >= 0) {
        glUniform1f(location, value);
    }

    glCheckError();
}

void OpenGLRenderer::setUniformVec2(GLuint programID, const char* uniformName, const glm::vec2& value)
{
    CREMA_PROFILE_METHOD();

    const GLint location = glGetUniformLocation(programID, uniformName);
    if (location >= 0) {
        glUniform2fv(location, 1, glm::value_ptr(value));
    }

    glCheckError();
}

void OpenGLRenderer::setUniformVec3(GLuint programID, const char* uniformName, const glm::vec3& value)
{
    CREMA_PROFILE_METHOD();

    const GLint location = glGetUniformLocation(programID, uniformName);
    if (location >= 0) {
        glUniform3fv(location, 1, glm::value_ptr(value));
    }

    glCheckError();
}

void OpenGLRenderer::setUniformVec4(GLuint programID, const char* uniformName, const glm::vec4& value)
{
    CREMA_PROFILE_METHOD();

    const GLint location = glGetUniformLocation(programID, uniformName);
    if (location >= 0) {
        glUniform4fv(location, 1, glm::value_ptr(value));
    }

    glCheckError();
}

void OpenGLRenderer::setUniformMat3(GLuint programID, const char* uniformName, const glm::mat3& value)
{
    CREMA_PROFILE_METHOD();

    const GLint location = glGetUniformLocation(programID, uniformName);
    if (location >= 0) {
        glUniformMatrix3fv(location, 1, GL_FALSE, glm::value_ptr(value));
    }
    
    glCheckError();
}

void OpenGLRenderer::setUniformMat4(GLuint programID, const char* uniformName, const glm::mat4& value)
{
    CREMA_PROFILE_METHOD();

    const GLint location = glGetUniformLocation(programID, uniformName);
    if (location >= 0) {
        glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(value));
    }

    glCheckError();
}


void OpenGLRenderer::releaseMesh(MeshBuffer& mesh)
{
    CREMA_PROFILE_METHOD();

    if (mesh.positionVBO != 0) {
        glDeleteBuffers(1, &mesh.positionVBO);
        mesh.positionVBO = 0;
    }

    if (mesh.normalVBO != 0) {
        glDeleteBuffers(1, &mesh.normalVBO);
        mesh.normalVBO = 0;
    }

    if (mesh.texCoordVBO != 0) {
        glDeleteBuffers(1, &mesh.texCoordVBO);
        mesh.texCoordVBO = 0;
    }

    if (mesh.tangentVBO != 0) {
        glDeleteBuffers(1, &mesh.tangentVBO);
        mesh.tangentVBO = 0;
    }

    if (mesh.ebo != 0) {
        glDeleteBuffers(1, &mesh.ebo);
        mesh.ebo = 0;
    }

    if (mesh.vao != 0) {
        glDeleteVertexArrays(1, &mesh.vao);
        mesh.vao = 0;
    }

    glCheckError();
}

void OpenGLRenderer::releaseShader(ShaderBuffer& shader)
{
    CREMA_PROFILE_METHOD();

    if (shader.id != 0) {
        glDeleteProgram(shader.id);
        shader.id = 0;
    }

    glCheckError();
}

void OpenGLRenderer::releaseTexture(TextureBuffer& texture)
{
    CREMA_PROFILE_METHOD();
    
    if (texture.id != 0) {
        glDeleteTextures(1, &texture.id);
        texture.id = 0;
    }

    glCheckError();
}

void OpenGLRenderer::releaseMousePickingTexture()
{
    CREMA_PROFILE_METHOD();

    if (mousePickingTexture.fbo != 0) {
        glDeleteFramebuffers(1, &mousePickingTexture.fbo);
        mousePickingTexture.fbo = 0;
    }
    if (mousePickingTexture.pickingTextureID != 0) {
        glDeleteTextures(1, &mousePickingTexture.pickingTextureID);
        mousePickingTexture.pickingTextureID = 0;
    }
    if (mousePickingTexture.depthTextureID != 0) {
        glDeleteTextures(1, &mousePickingTexture.depthTextureID);
    }

    glCheckError();
}
