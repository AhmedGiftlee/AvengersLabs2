#ifndef AVENGERS_PLAYER_H
#define AVENGERS_PLAYER_H

#include "Common.h"
#include <glm/glm.hpp>

// Ahmed owns Player.* — proposed interface.
namespace Player {
    void resetToSpawn(PlayerState& player, const glm::vec3& spawn);

    // Time-based XZ movement. forwardXZ should be normalized logical facing.
    void move(PlayerState& player, const glm::vec3& localMove, float deltaTime);

    void applyLook(PlayerState& player, float yawDeltaDeg, float pitchDeltaDeg);

    // Clamp position to scene bounds on XZ.
    void clampToBounds(PlayerState& player, const SceneBounds& bounds);

    glm::vec3 forwardXZ(const PlayerState& player);
    glm::vec3 eyePosition(const PlayerState& player);
}

#endif
