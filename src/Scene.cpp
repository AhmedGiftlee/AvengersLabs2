#include "Scene.h"

#include <glm/gtc/matrix_transform.hpp>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>

namespace {

    // Keep both loaded rooms in one place so scene switching does not reload assets.
    LoadedScene g_scene1;
    LoadedScene g_scene2;
    SceneId g_active = SceneId::Scene1;
}

namespace SceneSystem {

LoadedScene& scene1() { return g_scene1; }
LoadedScene& scene2() { return g_scene2; }

// Combine the object's position, rotation and size with animation, then draw it.
void drawObject(Shader& shader, Model& model, const SceneObject& object)
{
    glm::mat4 matrix(1.0f); // Start with no movement, rotation or resizing.
    const glm::vec3 pos = object.basePosition + object.animPositionOffset; // Add temporary movement.

    const glm::vec3 rot = object.baseRotationDeg + object.animRotationOffsetDeg
        + glm::vec3(0.0f, object.spinAngleDeg, 0.0f);
    const glm::vec3 scl = object.baseScale + object.animScaleOffset; // Add any temporary size change.

    matrix = glm::translate(matrix, pos);
    matrix = glm::rotate(matrix, glm::radians(rot.y), glm::vec3(0.0f, 1.0f, 0.0f));
    matrix = glm::rotate(matrix, glm::radians(rot.x), glm::vec3(1.0f, 0.0f, 0.0f));
    matrix = glm::rotate(matrix, glm::radians(rot.z), glm::vec3(0.0f, 0.0f, 1.0f));
    matrix = glm::scale(matrix, scl);
    shader.setMat4("model", matrix);

    shader.setVec3("objectTint", object.animColor);

    model.Draw(shader);
}

// Return the room currently selected.
LoadedScene& activeScene()
{
    return (g_active == SceneId::Scene2) ? g_scene2 : g_scene1;
}

// Select the room to draw next.
void setActiveScene(SceneId id)
{
    g_active = id;
}

// Load the detective, resize it to person height and save it for either room.
void loadPlayerModel(LoadedScene& scene)
{
    const std::string modelPath =
        "assets/models/player/detective/Detective.fbx";
    const char* sceneName = scene.info.id == SceneId::Scene1 ? "Scene1" : "Scene2";
    std::ifstream modelFile(modelPath, std::ios::binary);
    if (!modelFile) {
        std::cerr << sceneName << ": Detective model is missing; using player proxy.\n";
        return;
    }

    std::unique_ptr<Model> playerModel = std::make_unique<Model>(modelPath);
    if (playerModel->meshes.empty()) {
        std::cerr << sceneName << ": Detective model failed to load; using player proxy.\n";
        return;
    }

    glm::vec3 minimum(std::numeric_limits<float>::max());
    glm::vec3 maximum(std::numeric_limits<float>::lowest());
    for (const Mesh& mesh : playerModel->meshes) {
        for (const Vertex& vertex : mesh.vertices) {
            minimum = glm::min(minimum, vertex.Position);
            maximum = glm::max(maximum, vertex.Position);
        }
    }

    const float modelHeight = maximum.y - minimum.y;
    if (modelHeight <= 0.0001f) {
        std::cerr << sceneName << ": Detective model has invalid height; using player proxy.\n";
        return;
    }

    const float scale = 1.8f / modelHeight;
    const glm::vec3 modelCenter(
        (minimum.x + maximum.x) * 0.5f,
        minimum.y,
        (minimum.z + maximum.z) * 0.5f);

    for (Mesh& mesh : playerModel->meshes) {
        for (Vertex& vertex : mesh.vertices) {
            const glm::vec3 centeredPosition = vertex.Position - modelCenter;
            const glm::vec3 centeredNormal = vertex.Normal;

            vertex.Position = glm::vec3(
                -centeredPosition.x, centeredPosition.y, -centeredPosition.z) * scale;
            vertex.Normal = glm::vec3(
                -centeredNormal.x, centeredNormal.y, -centeredNormal.z);
        }
        mesh.updateVertexData();
    }

    scene.playerModelIndex = static_cast<int>(scene.models.size());
    scene.models.push_back(std::move(playerModel));
    std::cout << sceneName << ": loaded Detective as a static player model.\n";
}

// Prepare the first room's starting settings.
bool initScene1(LoadedScene& out)
{

    out = LoadedScene{};
    out.info.id = SceneId::Scene1;
    out.info.playerSpawn = glm::vec3(0.0f, -1.0f, 7.0f);
    out.info.bounds = SceneBounds{-9.5f, 7.0f, -8.7f, 9.5f};

    out.info.lights = SceneLighting{};
    out.info.lights.point.diffuse = glm::vec3(0.8f, 0.7f, 0.6f);

    return true;
}

// Prepare starting settings that Scene2::load will replace with its room values.
bool initScene2(LoadedScene& out)
{
    out = LoadedScene{};
    out.info.id = SceneId::Scene2;
    out.info.playerSpawn = glm::vec3(0.0f, 0.0f, 7.0f);
    out.info.bounds = SceneBounds{-10.0f, 10.0f, -10.0f, 10.0f};
    out.info.lights = SceneLighting{};
    out.info.lights.point.diffuse = glm::vec3(0.4f, 0.6f, 0.9f);

    return true;
}

// Clear both stored rooms when the game ends.
void shutdownScenes()
{
    g_scene1 = LoadedScene{};
    g_scene2 = LoadedScene{};
}

}
