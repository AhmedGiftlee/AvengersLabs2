// [LIGHT] [HORROR] Lights — see Lighting.cpp.
#ifndef AVENGERS_LIGHTING_H
#define AVENGERS_LIGHTING_H

#include "Common.h"
#include "shader.h"

#include <glm/glm.hpp>

// Mohamed owns Lighting.* — proposed interface (foundation state-safety fixed).
//
// Contract:
// - SceneInfo::lights is the scene's NORMAL authored lighting. Horror must not permanently overwrite it.
// - AppState::horrorEnabled is the single shared toggle.
// - evaluateForFrame() derives a temporary working copy from that scene's normal lights.
namespace Lighting {
    struct VisibleSource {
        glm::vec3 color{0.0f};
        glm::vec3 position{0.0f};
        float radius = 0.0f;
    };

    void applyUniforms(Shader& shader, const SceneLighting& lights, const glm::vec3& viewPos);
    void configureSceneSources(SceneInfo& scene);
    void updateRoomSources(Shader& shader, const SceneInfo& scene);
    VisibleSource visibleSource(const SceneObject& object, const SceneLighting& lights);

    // Apply the selected brightness to a fresh frame, including during horror mode.
    void applyIntensity(SceneLighting& frame, bool strong);

    // Build per-frame lights from the active scene's normal settings + horror flag.
    // Does not write back into the scene's stored normal lights.
    SceneLighting evaluateForFrame(const SceneLighting& normalLights, bool horrorEnabled, float timeSec);
}

#endif
