#include "Scene.h"

#include <glm/gtc/matrix_transform.hpp>
#include <iostream>

namespace {
    // Single storage for both scenes. Callers MUST pass scene1()/scene2() into init*.
    LoadedScene g_scene1;
    LoadedScene g_scene2;
    SceneId g_active = SceneId::Scene1;
}

namespace SceneSystem {

LoadedScene& scene1() { return g_scene1; }
LoadedScene& scene2() { return g_scene2; }

void drawObject(Shader& shader, Model& model, const SceneObject& object)
{
    glm::mat4 m(1.0f);
    const glm::vec3 pos = object.basePosition + object.animPositionOffset;
    const glm::vec3 rot = object.baseRotationDeg + object.animRotationOffsetDeg;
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

bool initScene1(LoadedScene& out)
{
    // Fill the caller's LoadedScene (must be scene1()). No second hidden copy.
    out = LoadedScene{};
    out.info.id = SceneId::Scene1;
    // Spawn farther on +Z so the smoke backpack fits in view at startup (no scroll zoom yet).
    // WASD still moves on XZ; S backs away within bounds.
    out.info.playerSpawn = glm::vec3(0.0f, 0.0f, 7.0f);
    out.info.bounds = SceneBounds{-10.0f, 10.0f, -10.0f, 10.0f};
    // Distinct baseline lights per scene so horror tests can detect cross-scene bugs.
    out.info.lights = SceneLighting{};
    out.info.lights.point.diffuse = glm::vec3(0.8f, 0.7f, 0.6f);

    out.models.push_back(std::make_unique<Model>("assets/models/backpack/backpack.obj"));
    if (out.models.back()->meshes.empty()) {
        std::cerr << "Scene1: backpack model has no meshes — check working directory and asset path\n";
        return false;
    }

    SceneObject backpack;
    backpack.id = "smoke_backpack";
    backpack.modelIndex = 0;
    backpack.basePosition = glm::vec3(0.0f, 0.0f, 0.0f);
    backpack.baseScale = glm::vec3(0.85f); // slight shrink so the whole model reads clearly in FOV
    backpack.animColor = glm::vec3(1.0f); // objectTint identity
    out.info.objects.push_back(backpack);
    return true;
}

bool initScene2(LoadedScene& out)
{
    out = LoadedScene{};
    out.info.id = SceneId::Scene2;
    out.info.playerSpawn = glm::vec3(0.0f, 0.0f, 7.0f);
    out.info.bounds = SceneBounds{-10.0f, 10.0f, -10.0f, 10.0f};
    out.info.lights = SceneLighting{};
    out.info.lights.point.diffuse = glm::vec3(0.4f, 0.6f, 0.9f); // different from Scene 1

    out.models.push_back(std::make_unique<Model>("assets/models/backpack/backpack.obj"));
    if (out.models.back()->meshes.empty()) {
        std::cerr << "Scene2: backpack model has no meshes — check working directory and asset path\n";
        return false;
    }

    SceneObject backpack;
    backpack.id = "smoke_backpack_scene2";
    backpack.modelIndex = 0;
    backpack.basePosition = glm::vec3(0.0f, 0.0f, -1.0f);
    backpack.baseScale = glm::vec3(0.75f);
    backpack.animColor = glm::vec3(1.0f);
    out.info.objects.push_back(backpack);
    return true;
}

void shutdownScenes()
{
    g_scene1 = LoadedScene{};
    g_scene2 = LoadedScene{};
}

} // namespace SceneSystem
