#include "Lighting.h"

#include <cmath>

namespace Lighting {

void applyUniforms(Shader& shader, const SceneLighting& lights, const glm::vec3& viewPos)
{
    shader.setVec3("viewPos", viewPos);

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
}

void updateAnimatedIntensities(SceneLighting& normalLights, float timeSec)
{
    const float r = std::sin(timeSec * 2.0f);
    const float g = std::sin(timeSec * 0.7f);
    const float b = std::sin(timeSec * 1.3f);
    const glm::vec3 color(
        (r + 1.0f) * 0.5f,
        (g + 1.0f) * 0.5f,
        (b + 1.0f) * 0.5f);
    normalLights.point.diffuse = color * 0.8f;
    normalLights.point.ambient = normalLights.point.diffuse * 0.2f;
}

SceneLighting evaluateForFrame(const SceneLighting& normalLights, bool horrorEnabled, float timeSec)
{
    // Each scene keeps its normal lights, and horror uses only this temporary copy.
    SceneLighting frame = normalLights;
    if (!horrorEnabled)
        return frame;

    const float pulse = 0.2f + 0.8f * (0.5f + 0.5f * std::sin(timeSec * 6.0f));
    frame.directional.diffuse = glm::vec3(pulse * 0.15f, 0.0f, 0.0f);
    frame.point.diffuse = glm::vec3(pulse, 0.05f, 0.05f);
    frame.point.ambient = frame.point.diffuse * 0.15f;
    return frame;
}

} // namespace Lighting
