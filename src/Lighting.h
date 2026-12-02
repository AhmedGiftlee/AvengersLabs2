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
    void applyUniforms(Shader& shader, const SceneLighting& lights, const glm::vec3& viewPos);

    // Optional intensity animation of authored lights (L key / auto) — mutates normal lights intentionally.
    void updateAnimatedIntensities(SceneLighting& normalLights, float timeSec);

    // Build per-frame lights from the active scene's normal settings + horror flag.
    // Does not write back into the scene's stored normal lights.
    SceneLighting evaluateForFrame(const SceneLighting& normalLights, bool horrorEnabled, float timeSec);
}

#endif
