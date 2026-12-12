// [DRAW] [PLAYER] [SCENE1] [SCENE2] Scene storage — see Scene.cpp.
#ifndef AVENGERS_SCENE_H
#define AVENGERS_SCENE_H

#include "Common.h"
#include "model.h"
#include "shader.h"

#include <memory>
#include <vector>

// Mostafa owns Scene.* shared structures and Scene1.
// Mohamed owns Scene2 layout using the same SceneInfo contract.

struct LoadedScene {
    SceneInfo info;
    // Models kept in a vector so SceneObject::modelIndex stays valid.
    std::vector<std::unique_ptr<Model>> models;
    int playerModelIndex = -1;
};

namespace SceneSystem {
    // Canonical storage — pass these into init/load so render loop sees the same instances.
    LoadedScene& scene1();
    LoadedScene& scene2();

    void drawObject(Shader& shader, Model& model, const SceneObject& object);

    LoadedScene& activeScene();
    void setActiveScene(SceneId id);

    // Writes into `out`. Callers must pass scene1() / scene2().
    bool initScene1(LoadedScene& out);
    bool initScene2(LoadedScene& out);
    void loadPlayerModel(LoadedScene& scene);
    void shutdownScenes();
}

#endif
