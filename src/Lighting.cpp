#include "Lighting.h"

#include <cmath> //provides math tools. Later, this file uses std::cos.

namespace Lighting {

namespace {//private to this file
const char* const SCENE1_DIRECTIONAL_ID = "windows_cube_012";
const char* const CENTRAL_LAMP_ID = "circular_lights_cylinder_005";
const char* const RECEPTION_LIGHT_ID = "cylinder_cylinder_006";
const char* const VENT_ID = "dr_room_node_03";
const char* const BULB_ID = "dr_room_node_06";
const char* const TUBE_ID = "dr_room_node_09";
//these are the labels for each souce of light in 2 scenes
//reminder dt used is a pointer to fixed text that this code cannot change or replace

const SceneObject* findObject(const SceneInfo& scene, const char* id)//helper that searches a scene for one object by its ID.
{
    for (const SceneObject& object : scene.objects) {//scene onject is from common.h btw
        if (object.id == id)
            return &object;
    }
    return nullptr;
}
}
//for me: shader is a program on the graphics card that calculates how objects look. It needs information, such as the light colors and camera position.
// sends the current lighting values from C++ to the shader. It doesn't calculate the lighting itself. The GLSL shader uses these values later when it draws the room.
void applyUniforms(Shader& shader, const SceneLighting& lights, const glm::vec3& viewPos)
{ //setVec3(name, value) sends a three-number value, such as a position, direction, or color, to the shader location named name
  //setFloat(name, value) sends one number, such as shininess or a light cutoff, to the shader location named name. 
    shader.setVec3("viewPos", viewPos);
    shader.setVec3("emissionColor", glm::vec3(0.0f));
    shader.setVec3("emissionPosition", glm::vec3(0.0f));
    shader.setFloat("emissionRadius", 0.0f);

    shader.setVec3("dirLight.direction", lights.directional.direction);
    shader.setVec3("dirLight.ambient", lights.directional.ambient);
    shader.setVec3("dirLight.diffuse", lights.directional.diffuse);
    shader.setVec3("dirLight.specular", lights.directional.specular);

    shader.setVec3("pointLight.position", lights.point.position);
    shader.setFloat("pointLight.constant", lights.point.constant);
    shader.setFloat("pointLight.linear", lights.point.linear);
    shader.setFloat("pointLight.quadratic", lights.point.quadratic);
    shader.setVec3("pointLight.ambient", lights.point.ambient);
    shader.setVec3("pointLight.diffuse", lights.point.diffuse);
    shader.setVec3("pointLight.specular", lights.point.specular);

    shader.setVec3("spotLight.position", lights.spot.position);
    shader.setVec3("spotLight.direction", lights.spot.direction);
    shader.setFloat("spotLight.cutOff", std::cos(glm::radians(lights.spot.cutOffDeg)));
    shader.setFloat("spotLight.outerCutOff", std::cos(glm::radians(lights.spot.outerCutOffDeg)));
    shader.setFloat("spotLight.constant", lights.spot.constant);
    shader.setFloat("spotLight.linear", lights.spot.linear);
    shader.setFloat("spotLight.quadratic", lights.spot.quadratic);
    shader.setVec3("spotLight.ambient", lights.spot.ambient);
    shader.setVec3("spotLight.diffuse", lights.spot.diffuse);
    shader.setVec3("spotLight.specular", lights.spot.specular);

    shader.setFloat("material.shininess", 32.0f);
    //terms of shader are in lighting.frag
}

void configureSceneSources(SceneInfo& scene)//receives one scene and changes the light settings stored in that scene.
{
    if (scene.id == SceneId::Scene1) {
        // Parallel moonlight enters from the +X windows and travels down across the seats.
        SceneLighting& lights = scene.lights;
        lights.directional.direction = glm::normalize(glm::vec3(-1.0f, -0.42f, 0.16f));
        lights.directional.ambient = glm::vec3(0.13f, 0.16f, 0.23f);
        lights.directional.diffuse = glm::vec3(1.05f, 1.85f, 3.5f);
        lights.directional.specular = glm::vec3(0.16f, 0.24f, 0.36f);

        // The recessed reception light spreads warm light around the counter.
        lights.point.ambient = glm::vec3(0.18f, 0.12f, 0.06f);
        lights.point.specular = glm::vec3(0.55f, 0.38f, 0.22f);
        lights.point.linear = 0.045f;
        lights.point.quadratic = 0.038f;

        // The central lamp casts a soft cone straight down onto the waiting room floor.
        lights.spot.direction = glm::vec3(0.0f, -1.0f, 0.0f);
        lights.spot.diffuse = glm::vec3(1.65f, 1.8f, 2.0f);
        lights.spot.specular = glm::vec3(0.14f);
        lights.spot.cutOffDeg = 14.0f;
        lights.spot.outerCutOffDeg = 25.0f;

        // Keep light sources in place
        for (SceneObject& object : scene.objects) {
            if (object.id == "wall_cube_008" || object.id == "ceiling_cube_009" ||
                object.id == SCENE1_DIRECTIONAL_ID || object.id == CENTRAL_LAMP_ID ||
                object.id == RECEPTION_LIGHT_ID)
                object.skipHorrorMotion = true;

            if (object.id == CENTRAL_LAMP_ID) //put the spotlight at the lamp's position, then move it down by 0.055 units
                lights.spot.position = object.basePosition + glm::vec3(0.0f, -0.055f, 0.0f);
            // Use the recessed lens to the right of the fan when facing reception.
            if (object.id == RECEPTION_LIGHT_ID)//calculate the point light's position from that object's position
                lights.point.position = object.basePosition + glm::vec3(-5.3924f, -0.02f, -4.8039f);
        }
        return;
    }

    SceneLighting& lights = scene.lights;
    // Cool parallel rays pass through the vent on the left wall.
    lights.directional.direction = glm::normalize(glm::vec3(1.0f, -0.48f, -0.04f));
    lights.directional.ambient = glm::vec3(0.38f, 0.42f, 0.50f);
    lights.directional.diffuse = glm::vec3(1.5f, 3.1f, 5.0f);
    lights.directional.specular = glm::vec3(0.12f, 0.22f, 0.36f);

    // The warm bulb above the cabinet lights the nearby wall in all directions.
    if (const SceneObject* bulb = findObject(scene, BULB_ID))
        lights.point.position = bulb->basePosition + glm::vec3(0.02f, 0.0f, 0.0f);
    lights.point.diffuse = glm::vec3(0.8f, 0.7f, 0.6f);
    lights.point.ambient = glm::vec3(0.3f, 0.17f, 0.08f);
    lights.point.specular = glm::vec3(0.5f, 0.32f, 0.15f);
    lights.point.constant = 0.45f;
    lights.point.quadratic = 0.12f;

    // A wide, soft cone shines down from the fluorescent tube onto the stool.
    if (const SceneObject* tube = findObject(scene, TUBE_ID))
        lights.spot.position = tube->basePosition + glm::vec3(0.0f, -0.025f, 0.0f);
    lights.spot.direction = glm::vec3(0.0f, -1.0f, 0.0f);
    lights.spot.diffuse = glm::vec3(1.65f, 2.05f, 1.88f);
    lights.spot.specular = glm::vec3(0.32f);
    lights.spot.cutOffDeg = 19.0f;
    lights.spot.outerCutOffDeg = 29.0f;
}

void updateRoomSources(Shader& shader, const SceneInfo& scene)//tells the shader which room is being drawn and where its window or vent is
{
    const bool waitingRoom = scene.id == SceneId::Scene1;
    shader.setBool("waitingRoom", waitingRoom); //Send that value to the shader. The name "waitingRoom" must match the waitingRoom variable declared in lighting.frag. The shader uses it to choose the Scene 1 windowlight calculation or the Scene 2 vent-light calculation.
    const SceneObject* opening = findObject(scene, waitingRoom ? SCENE1_DIRECTIONAL_ID : VENT_ID);
    shader.setVec3("openingCenter", opening ? opening->basePosition : glm::vec3(-7.4f, 3.74f, -1.24f));//The shader uses this position as the reference point when calculating how directional rays travel through the opening.
}

VisibleSource visibleSource(const SceneObject& object, const SceneLighting& lights)
{
    // function decides whether the current object should look like it is glowing. It returns three values: glow color, glow position, and glow radius.
    if (object.id == CENTRAL_LAMP_ID)
        return {lights.spot.diffuse * 0.56f, lights.spot.position, 0.25f};
    if (object.id == RECEPTION_LIGHT_ID)
        return {lights.point.diffuse * 1.1f, lights.point.position, 0.08f};
    if (object.id == BULB_ID)
        return {lights.point.diffuse * 1.1f, lights.point.position, 0.115f};
    if (object.id == TUBE_ID)
        return {lights.spot.diffuse * 0.56f};
    return {};
}

//adjusts the brightness of the three lights for the current frame. (L button)
void applyIntensity(SceneLighting& frame, bool strong)
{
    const float intensity = strong ? 1.5f : 0.75f;
    frame.directional.diffuse *= intensity;
    frame.directional.specular *= intensity;
    frame.point.diffuse *= intensity;
    frame.point.specular *= intensity;
    frame.spot.diffuse *= intensity;
    frame.spot.specular *= intensity;
}

// Horror lights: red, dim, flickering (saved normal lights never change).
SceneLighting evaluateForFrame(const SceneLighting& normalLights, bool horrorEnabled, float timeSec)
{
    SceneLighting frame = normalLights;
    frame.directional.ambient *= 0.5f;
    frame.directional.diffuse *= 0.6f;
    frame.point.ambient *= 0.5f;
    if (!horrorEnabled)
        return frame;
    const float pulse = 0.65f + 0.35f * std::sin(timeSec * 6.0f);//pulse is a brightness value that smoothly repeats between dim (0.3) and bright (1.0), sin helps with this
    const glm::vec3 red = glm::vec3(1.0f, 0.055f, 0.035f) * pulse;//Make a red color and scale its brightness by pulse
    //setting 3 types red
    frame.directional.diffuse = red * 0.85f;
    frame.point.diffuse = red;
    frame.spot.diffuse = red * normalLights.spot.diffuse.r;//.r=take the red number
    frame.directional.specular = frame.point.specular = frame.spot.specular = red * 0.3f;//Give all three lights dimmer red highlights.
    frame.point.ambient = frame.point.diffuse * 0.15f;//Set the point light’s background glow to 0.15
    return frame;
}

} // namespace Lighting
