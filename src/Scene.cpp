// ====================================================================================
//  Scene.cpp  —  SHARED SCENE SYSTEM                              (Mostafa / Mohamed)
//  [DRAW] drawObject = model matrix (translate, rotate, scale) for every object
//  [PLAYER] loadPlayerModel = Detective player model   [SCENE1] [SCENE2] spawn points + walk bounds
// ====================================================================================
#include "Scene.h"

#include <glm/gtc/matrix_transform.hpp>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>

namespace {
    // Single storage for both scenes. Callers MUST pass scene1()/scene2() into init*.
    LoadedScene g_scene1;
    LoadedScene g_scene2;
    SceneId g_active = SceneId::Scene1;
}

namespace SceneSystem {

LoadedScene& scene1() { return g_scene1; }
LoadedScene& scene2() { return g_scene2; }

// ====================================================================================
//  [DRAW] [ANIM] DRAW ONE OBJECT
//  Model matrix = base transform + animation offsets (+ fan spin). Order: translate, rotate Y, X, Z, scale.
// ====================================================================================
void drawObject(Shader& shader, Model& model, const SceneObject& object)
{
    glm::mat4 m(1.0f);
    const glm::vec3 pos = object.basePosition + object.animPositionOffset;
    // spinAngleDeg = continuous fan spin (Yousef); zero for every other object.
    const glm::vec3 rot = object.baseRotationDeg + object.animRotationOffsetDeg
        + glm::vec3(0.0f, object.spinAngleDeg, 0.0f);
    const glm::vec3 scl = object.baseScale + object.animScaleOffset;

    m = glm::translate(m, pos);
    m = glm::rotate(m, glm::radians(rot.y), glm::vec3(0.0f, 1.0f, 0.0f));
    m = glm::rotate(m, glm::radians(rot.x), glm::vec3(1.0f, 0.0f, 0.0f));
    m = glm::rotate(m, glm::radians(rot.z), glm::vec3(0.0f, 0.0f, 1.0f));
    m = glm::scale(m, scl);
    shader.setMat4("model", m);

    // Kol object by7ot objectTint beta3o abl el draw — default (1,1,1) = no tint change.
    // Uniform name is objectTint; C++ field is SceneObject::animColor.
    shader.setVec3("objectTint", object.animColor);

    model.Draw(shader);
}

LoadedScene& activeScene()
{
    return (g_active == SceneId::Scene2) ? g_scene2 : g_scene1;
}

void setActiveScene(SceneId id)
{
    g_active = id;
}

// ====================================================================================
//  [PLAYER] DETECTIVE PLAYER MODEL
//  Loads Detective.fbx, centres it, puts its feet at the origin and scales it to 1.8 units tall.
// ====================================================================================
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
    // Center the model, put its feet at the player origin, and scale it to human height.
    for (Mesh& mesh : playerModel->meshes) {
        for (Vertex& vertex : mesh.vertices) {
            const glm::vec3 centeredPosition = vertex.Position - modelCenter;
            const glm::vec3 centeredNormal = vertex.Normal;
            // Flip X and Z so the character faces the same direction as the player.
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

// [SCENE1] Spawn point + walk bounds of the waiting room.
bool initScene1(LoadedScene& out)
{
    // Fill the caller's LoadedScene (must be scene1()). No second hidden copy.
    out = LoadedScene{};
    out.info.id = SceneId::Scene1;
    out.info.playerSpawn = glm::vec3(0.0f, -1.0f, 7.0f);
    out.info.bounds = SceneBounds{-9.5f, 7.0f, -8.7f, 9.5f};
    // Distinct baseline lights per scene so horror tests can detect cross-scene bugs.
    out.info.lights = SceneLighting{};
    out.info.lights.point.diffuse = glm::vec3(0.8f, 0.7f, 0.6f);

    return true;
}

// [SCENE2] Defaults for the Dr Room (Scene2.cpp sets the real spawn + bounds).
bool initScene2(LoadedScene& out)
{
    out = LoadedScene{};
    out.info.id = SceneId::Scene2;
    out.info.playerSpawn = glm::vec3(0.0f, 0.0f, 7.0f);
    out.info.bounds = SceneBounds{-10.0f, 10.0f, -10.0f, 10.0f};
    out.info.lights = SceneLighting{};
    out.info.lights.point.diffuse = glm::vec3(0.4f, 0.6f, 0.9f); // different from Scene 1
    // Scene2.cpp loads the selected room after this shared scene setup.
    return true;
}

void shutdownScenes()
{
    g_scene1 = LoadedScene{};
    g_scene2 = LoadedScene{};
}

} // namespace SceneSystem
