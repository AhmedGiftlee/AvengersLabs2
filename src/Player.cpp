// ====================================================================================
//  Player.cpp  —  PLAYER MATH                                               (Ahmed)
//  [MOVE] move / look / stay inside the bounds   [PLAYER] spawn, eye height, when the body is drawn
// ====================================================================================
#include "Player.h"
#include "CameraController.h"

#include <algorithm>
#include <cmath>

namespace Player {

void resetToSpawn(PlayerState& player, const glm::vec3& spawn)
{
    player.position = spawn;
    player.yawDeg = -90.0f;  // faces -Z
    player.pitchDeg = 0.0f;
}

// [MOVE] distance = moveSpeed * deltaTime, so speed does not depend on the frame rate.
void move(PlayerState& player, const glm::vec3& worldMoveDir, float deltaTime)
{
    // Hena bn7seb el movement 3ala 7asab el deltaTime
    // worldMoveDir is expected normalized (or zero). Y stays fixed — no flying.
    if (glm::dot(worldMoveDir, worldMoveDir) < 1e-12f)
        return;

    glm::vec3 step = worldMoveDir * player.moveSpeed * deltaTime;
    step.y = 0.0f;
    player.position += step;
}

// [MOVE] Arrow keys: yaw left/right, pitch up/down (clamped to +-89 degrees).
void applyLook(PlayerState& player, float yawDeltaDeg, float pitchDeltaDeg)
{
    player.yawDeg += yawDeltaDeg;
    // Keep pitch safe so lookAt never flips.
    player.pitchDeg = std::clamp(player.pitchDeg + pitchDeltaDeg, -89.0f, 89.0f);
}

// [COLLISION] Scene bounds: the player can never leave the room (left/right/forward/back).
void clampToBounds(PlayerState& player, const SceneBounds& bounds)
{
    // Law el player wesel lel boundary, bnwa2af el movement
    player.position.x = std::clamp(player.position.x, bounds.minX, bounds.maxX);
    player.position.z = std::clamp(player.position.z, bounds.minZ, bounds.maxZ);
}

glm::vec3 forwardXZ(const PlayerState& player)
{
    // Hena bn7aded el direction el player basess feha (horizontal only)
    const float yawRad = glm::radians(player.yawDeg);
    glm::vec3 f(std::cos(yawRad), 0.0f, std::sin(yawRad));
    const float len2 = glm::dot(f, f);
    if (len2 < 1e-12f)
        return glm::vec3(0.0f, 0.0f, -1.0f);
    return f / std::sqrt(len2);
}

glm::vec3 rightXZ(const PlayerState& player)
{
    // Right = cross(forward, worldUp)
    return glm::normalize(glm::cross(forwardXZ(player), glm::vec3(0.0f, 1.0f, 0.0f)));
}

glm::vec3 lookDirection(const PlayerState& player)
{
    const float yawRad = glm::radians(player.yawDeg);
    const float pitchRad = glm::radians(player.pitchDeg);
    glm::vec3 front;
    front.x = std::cos(yawRad) * std::cos(pitchRad);
    front.y = std::sin(pitchRad);
    front.z = std::sin(yawRad) * std::cos(pitchRad);
    return glm::normalize(front);
}

glm::vec3 eyePosition(const PlayerState& player)
{
    return player.position + glm::vec3(0.0f, player.eyeHeight, 0.0f);
}

// [PLAYER] [CAMERA] Body is hidden in first person (it would block the view), shown in all other views.
bool shouldDrawBody(const AppState& state)
{
    // During override we still show the body (interaction looks at an object).
    if (CameraController::hasOverride())
        return true;
    // Hide in first-person so the model does not block the view.
    return state.cameraView != CameraViewMode::PerspectiveFirstPerson;
}

} // namespace Player
