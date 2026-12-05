#include "CameraController.h"
#include "Player.h"

#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace {
    bool s_hasOverride = false;
    FocusCameraPose s_override{};
    bool s_horrorShake = false;
    CameraController::ThirdPersonSettings s_tp{};
    CameraController::FixedViewSettings s_fixed{};

    bool isPerspective(CameraViewMode mode)
    {
        return mode == CameraViewMode::PerspectiveFirstPerson
            || mode == CameraViewMode::PerspectiveThirdPerson;
    }

    float aspectRatio(int w, int h)
    {
        if (w <= 0 || h <= 0)
            return 1.0f;
        return static_cast<float>(w) / static_cast<float>(h);
    }

    glm::vec3 sceneCenter(const SceneBounds& b, float midY)
    {
        return glm::vec3(
            0.5f * (b.minX + b.maxX),
            midY,
            0.5f * (b.minZ + b.maxZ));
    }

    void orthoExtents(const SceneBounds& b, float sceneHeight, float aspect,
                      float& halfW, float& halfH)
    {
        const float pad = 1.25f;
        const float spanX = (b.maxX - b.minX) * pad;
        const float spanZ = (b.maxZ - b.minZ) * pad;
        const float spanY = sceneHeight * pad;

        halfW = 0.5f * std::max(spanX, spanZ);
        halfH = 0.5f * std::max(spanY, spanZ);
        if (aspect >= 1.0f) {
            if (halfW / halfH < aspect)
                halfW = halfH * aspect;
            else
                halfH = halfW / aspect;
        } else {
            if (halfW / halfH > aspect)
                halfH = halfW / aspect;
            else
                halfW = halfH * aspect;
        }
    }

    FocusCameraPose sanitizePose(const FocusCameraPose& pose)
    {
        FocusCameraPose safe = pose;
        glm::vec3 delta = safe.target - safe.position;
        if (glm::dot(delta, delta) < 1e-8f) {
            // Degenerate: position == target — nudge look along -Z
            safe.target = safe.position + glm::vec3(0.0f, 0.0f, -1.0f);
            delta = safe.target - safe.position;
        }
        glm::vec3 forward = glm::normalize(delta);
        // lookAt breaks if forward is parallel to world up
        if (std::abs(glm::dot(forward, glm::vec3(0.0f, 1.0f, 0.0f))) > 0.999f)
            safe.target += glm::vec3(0.05f, 0.0f, 0.0f);
        return safe;
    }

    CameraFrame makePerspective(const glm::vec3& eye, const glm::vec3& target,
                                const glm::vec3& up, float aspect)
    {
        CameraFrame f;
        f.renderPosition = eye;
        f.view = glm::lookAt(eye, target, up);
        f.projection = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 200.0f);
        return f;
    }

    CameraFrame makeOrtho(const glm::vec3& eye, const glm::vec3& target, const glm::vec3& up,
                          float halfW, float halfH)
    {
        CameraFrame f;
        f.renderPosition = eye;
        f.view = glm::lookAt(eye, target, up);
        f.projection = glm::ortho(-halfW, halfW, -halfH, halfH, 0.1f, 200.0f);
        return f;
    }
}

namespace CameraController {

ThirdPersonSettings& thirdPersonSettings()
{
    return s_tp;
}

FixedViewSettings& fixedViewSettings()
{
    return s_fixed;
}

void computeThirdPersonEyeTarget(const PlayerState& player,
                                 glm::vec3& outEye,
                                 glm::vec3& outTarget)
{
    // Hena bn7seb third-person orbit: el camera betelf 7awl el player bel pitch
    const float yawRad = glm::radians(player.yawDeg);
    const float tpPitchDeg = std::clamp(player.pitchDeg, s_tp.minPitchDeg, s_tp.maxPitchDeg);
    const float pitchRad = glm::radians(tpPitchDeg);

    glm::vec3 toTarget;
    toTarget.x = std::cos(yawRad) * std::cos(pitchRad);
    toTarget.y = std::sin(pitchRad);
    toTarget.z = std::sin(yawRad) * std::cos(pitchRad);
    const float len2 = glm::dot(toTarget, toTarget);
    if (len2 < 1e-12f)
        toTarget = glm::vec3(0.0f, 0.0f, -1.0f);
    else
        toTarget /= std::sqrt(len2);

    outTarget = player.position + glm::vec3(0.0f, s_tp.lookAtHeight, 0.0f);
    outEye = outTarget - toTarget * s_tp.distance;

    const float shoulder = (s_tp.height - s_tp.lookAtHeight) * std::max(0.0f, std::cos(pitchRad));
    outEye.y += shoulder;
    outEye.y = std::max(outEye.y, player.position.y + s_tp.minEyeAboveFeet);
}

void applyCameraButton(AppState& state, CameraButtonId button)
{
    // Abl el interaction override, mat8ayarsh el camera mode (Yousef beycontrol)
    if (s_hasOverride)
        return;

    switch (button) {
    case CameraButtonId::Top:
        if (isPerspective(state.cameraView))
            state.previousPerspective = state.cameraView;
        state.cameraView = CameraViewMode::Top;
        break;
    case CameraButtonId::Front:
        if (isPerspective(state.cameraView))
            state.previousPerspective = state.cameraView;
        state.cameraView = CameraViewMode::Front;
        break;
    case CameraButtonId::Side:
        if (isPerspective(state.cameraView))
            state.previousPerspective = state.cameraView;
        state.cameraView = CameraViewMode::Side;
        break;
    case CameraButtonId::Perspective:
        // F4: from fixed → restore previous perspective; else toggle FP/TP
        if (!isPerspective(state.cameraView)) {
            state.cameraView = state.previousPerspective;
        } else if (state.cameraView == CameraViewMode::PerspectiveFirstPerson) {
            state.cameraView = CameraViewMode::PerspectiveThirdPerson;
            state.previousPerspective = state.cameraView;
        } else {
            state.cameraView = CameraViewMode::PerspectiveFirstPerson;
            state.previousPerspective = state.cameraView;
        }
        break;
    }
}

CameraFrame buildFrame(const AppState& state,
                       const SceneBounds& bounds,
                       int framebufferWidth,
                       int framebufferHeight)
{
    const float aspect = aspectRatio(framebufferWidth, framebufferHeight);
    const float sceneHeight = s_fixed.provisionalSceneHeight;
    const glm::vec3 center = sceneCenter(bounds, sceneHeight * 0.35f);

    // Interaction override wins over all normal modes (Yousef contract).
    if (s_hasOverride) {
        return makePerspective(s_override.position, s_override.target,
                               glm::vec3(0.0f, 1.0f, 0.0f), aspect);
    }

    float halfW = 1.0f, halfH = 1.0f;
    orthoExtents(bounds, sceneHeight, aspect, halfW, halfH);
    const float lift = std::max({bounds.maxX - bounds.minX,
                                 bounds.maxZ - bounds.minZ,
                                 sceneHeight}) + 4.0f;

    switch (state.cameraView) {
    case CameraViewMode::Top: {
        const glm::vec3 eye = center + glm::vec3(0.0f, lift, 0.0f);
        const glm::vec3 up(0.0f, 0.0f, -1.0f);
        return makeOrtho(eye, center, up, halfW, halfH);
    }
    case CameraViewMode::Front: {
        const glm::vec3 eye = center + glm::vec3(0.0f, 0.0f, lift);
        return makeOrtho(eye, center, glm::vec3(0.0f, 1.0f, 0.0f), halfW, halfH);
    }
    case CameraViewMode::Side: {
        const glm::vec3 eye = center + glm::vec3(lift, 0.0f, 0.0f);
        return makeOrtho(eye, center, glm::vec3(0.0f, 1.0f, 0.0f), halfW, halfH);
    }
    case CameraViewMode::PerspectiveFirstPerson: {
        glm::vec3 eye = Player::eyePosition(state.player);
        const glm::vec3 front = Player::lookDirection(state.player);
        if (s_horrorShake && state.horrorEnabled)
            eye.x += 0.02f; // placeholder; full shake = Batch 3
        return makePerspective(eye, eye + front, glm::vec3(0.0f, 1.0f, 0.0f), aspect);
    }
    case CameraViewMode::PerspectiveThirdPerson:
    default: {
        glm::vec3 eye, target;
        computeThirdPersonEyeTarget(state.player, eye, target);
        if (s_horrorShake && state.horrorEnabled)
            eye.x += 0.02f;
        return makePerspective(eye, target, glm::vec3(0.0f, 1.0f, 0.0f), aspect);
    }
    }
}

void requestOverride(const FocusCameraPose& pose)
{
    // Does NOT touch PlayerState, cameraView, or previousPerspective.
    // Repeated calls only refresh the pose (Yousef keeps InteractionState::saved*).
    s_override = sanitizePose(pose);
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
