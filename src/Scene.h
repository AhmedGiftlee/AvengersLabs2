#ifndef AVENGERS_SCENE_H
#define AVENGERS_SCENE_H  

#include "Common.h"  // Share the same record definitions between game systems.
#include "model.h"  // Use the project model loader and its list of meshes.
#include "shader.h"  // Send named values to the active OpenGL shader.

#include <memory>  // Give each imported model one owner through unique_ptr.
#include <vector>  

struct LoadedScene {  // This pairs room settings with the actual geometry needed to draw them.
    SceneInfo info;  // Store the objects, walking area, spawn and original lights together.
    std::vector<std::unique_ptr<Model>> models;  // stores the imported models, each unique pointer owns one Model until the scene is cleared.
    int playerModelIndex = -1;  // A separate slot lets first person hide only the detective.
};

namespace SceneSystem {
    LoadedScene& scene1(); 
    LoadedScene& scene2();

    void drawObject(Shader& shader, Model& model, const SceneObject& object);  // draws a model using that object’s position, rotation, scale, and animation settings.

    LoadedScene& activeScene();  // Get the room that main should draw right now.

    void setActiveScene(SceneId id);  // Change which stored room is selected without reloading assets.

    bool initScene1(LoadedScene& out);  // Prepare the waiting-room defaults before Scene1 adds its objects.

    bool initScene2(LoadedScene& out);  // Prepare temporary defaults that Scene2 replaces during loading.
    
    void loadPlayerModel(LoadedScene& scene);  // Add the same detective to either room.
    
    void shutdownScenes();  // Release both rooms when the game exits.
}

#endif  
