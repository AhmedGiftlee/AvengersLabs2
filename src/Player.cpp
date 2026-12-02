#include "Player.h"

#include <algorithm>
#include <cmath>

namespace Player {

void resetToSpawn(PlayerState& player, const glm::vec3& spawn)
{
    player.position = spawn;
    player.yawDeg = -90.0f;
    player.pitchDeg = 0.0f;
}

void move(PlayerState& player, const glm::vec3& localMove, float deltaTime)
{
    // deltaTime 3ashan el movement mayet8ayarsh ma3 el FPS
    player.position += localMove * player.moveSpeed * deltaTime;
}

void applyLook(PlayerState& player, float yawDeltaDeg, float pitchDeltaDeg)
{
    player.yawDeg += yawDeltaDeg;
    player.pitchDeg = std::clamp(player.pitchDeg + pitchDeltaDeg, -89.0f, 89.0f);
}

void clampToBounds(PlayerState& player, const SceneBounds& bounds)
{
    player.position.x = std::clamp(player.position.x, bounds.minX, bounds.maxX);
    player.position.z = std::clamp(player.position.z, bounds.minZ, bounds.maxZ);
}

glm::vec3 forwardXZ(const PlayerState& player)
{
    // Logical forward for interaction checks (ignore pitch on XZ plane).
    const float yawRad = glm::radians(player.yawDeg);
    glm::vec3 f(std::cos(yawRad), 0.0f, std::sin(yawRad));
    // With yaw -90 deg, this faces -Z (OpenGL default forward).
    return glm::normalize(f);
}

glm::vec3 eyePosition(const PlayerState& player)
{
    return player.position + glm::vec3(0.0f, player.eyeHeight, 0.0f);
}

} // namespace Player
