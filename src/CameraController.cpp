#include "CameraController.h"

#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace {
    bool s_hasOverride = false;
    FocusCameraPose s_override{};
    bool s_horrorShake = false;
}

namespace CameraController {

CameraFrame buildFrame(const AppState& state,
                       const SceneBounds& /*bounds*/,
                       int framebufferWidth,
                       int framebufferHeight)
{
    // Foundation: simple free-look perspective from player eye.
    // Full Top/Front/Side ortho framing is Ahmed's remaining work.
    CameraFrame frame{};
    const float aspect = (framebufferHeight > 0)
        ? static_cast<float>(framebufferWidth) / static_cast<float>(framebufferHeight)
        : 1.0f;

    if (s_hasOverride) {
        frame.renderPosition = s_override.position;
        frame.view = glm::lookAt(s_override.position, s_override.target, glm::vec3(0.0f, 1.0f, 0.0f));
        frame.projection = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 100.0f);
        return frame;
    }

    const float yawRad = glm::radians(state.player.yawDeg);
    const float pitchRad = glm::radians(state.player.pitchDeg);
    glm::vec3 front;
    front.x = std::cos(yawRad) * std::cos(pitchRad);
    front.y = std::sin(pitchRad);
    front.z = std::sin(yawRad) * std::cos(pitchRad);
    front = glm::normalize(front);

    frame.renderPosition = state.player.position + glm::vec3(0.0f, state.player.eyeHeight, 0.0f);
    // Optional tiny shake offset (visual only).
    if (s_horrorShake && state.horrorEnabled) {
        frame.renderPosition.x += 0.01f; // placeholder; Ahmed replaces with timed shake
    }

    frame.view = glm::lookAt(frame.renderPosition, frame.renderPosition + front, glm::vec3(0.0f, 1.0f, 0.0f));
    frame.projection = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 100.0f);
    return frame;
}

void requestOverride(const FocusCameraPose& pose)
{
    s_override = pose;
    s_hasOverride = true;
}

void releaseOverride()
{
    s_hasOverride = false;
}

bool hasOverride()
{
    return s_hasOverride;
}

void setHorrorShakeEnabled(bool enabled)
{
    s_horrorShake = enabled;
}

} // namespace CameraController
