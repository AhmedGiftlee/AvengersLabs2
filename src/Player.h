// [MOVE] [PLAYER] Player math — see Player.cpp.
#ifndef AVENGERS_PLAYER_H
#define AVENGERS_PLAYER_H

#include "Common.h"
#include <glm/glm.hpp>

// Ahmed owns Player.* — Batch 1: movement + orientation helpers.
namespace Player {
    void resetToSpawn(PlayerState& player, const glm::vec3& spawn);

    // Time-based XZ movement. `worldMoveDir` should already be normalized (or zero).
    void move(PlayerState& player, const glm::vec3& worldMoveDir, float deltaTime);

    void applyLook(PlayerState& player, float yawDeltaDeg, float pitchDeltaDeg);

    // Law el player wesel lel boundary, bnwa2af el movement
    void clampToBounds(PlayerState& player, const SceneBounds& bounds);

    // Horizontal facing only (pitch ignored) — used for WASD and interaction.
    glm::vec3 forwardXZ(const PlayerState& player);
    glm::vec3 rightXZ(const PlayerState& player);

    // Full look direction including pitch — used by first-person camera.
    glm::vec3 lookDirection(const PlayerState& player);

    glm::vec3 eyePosition(const PlayerState& player);

    // False in first-person (avoid self-obstruction). True in TP, fixed views,
    // and during interaction camera override (so the body stays in the scene).
    bool shouldDrawBody(const AppState& state);
}

#endif
