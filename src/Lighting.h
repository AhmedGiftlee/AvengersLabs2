#ifndef AVENGERS_LIGHTING_H  
#define AVENGERS_LIGHTING_H 

#include "Common.h"  // Share the same record definitions between game systems.
#include "shader.h"  // Send named values to the active OpenGL shader.

#include <glm/glm.hpp>  // Use GLM vectors for positions, directions and RGB colours.

namespace Lighting {  
    struct VisibleSource {  // describes how the lamp or bulb object looks when it is glowing.
        glm::vec3 color{0.0f};  // sets the glow’s color.
        glm::vec3 position{0.0f};  // sets where the glow appears on the lamp or bulb.
        float radius = 0.0f;  //sets how much of the lamp or bulb glows.Zero means the whole object can glow.
    };

    void applyUniforms(Shader& shader, const SceneLighting& lights, const glm::vec3& viewPos);  // takes the shader, read-only light settings, and camera position, then sends them to the shader.
    
    void configureSceneSources(SceneInfo& scene);  //takes a scene it can change and sets up that room’s lights.
    
    void updateRoomSources(Shader& shader, const SceneInfo& scene);  // takes the shader and read-only scene information, then tells the shader where the window or vent is.
    
    VisibleSource visibleSource(const SceneObject& object, const SceneLighting& lights);  // takes a read-only object and light settings, then returns how that object should glow.

  
    void applyIntensity(SceneLighting& frame, bool strong);  //takes lighting it can change and a true/false strong-light choice, then adjusts the brightness.


    SceneLighting evaluateForFrame(const SceneLighting& normalLights, bool horrorEnabled, float timeSec);  // takes read-only saved lights, a true/false horror-mode value, and time in seconds, then returns lighting for this frame.
}

#endif  
