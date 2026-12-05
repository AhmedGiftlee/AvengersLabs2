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

    float aspectRatio(int w, int h)
    {
        // Guard both dimensions — minimize/restore must stay finite.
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

    // Ortho half-extents that frame the whole XZ scene (+ vertical budget) with padding.
    void orthoExtents(const SceneBounds& b, float sceneHeight, float aspect,
                      float& halfW, float& halfH)
    {
        const float pad = 1.25f;
        const float spanX = (b.maxX - b.minX) * pad;
        const float spanZ = (b.maxZ - b.minZ) * pad;
        const float spanY = sceneHeight * pad;

        // Start from world spans, then fit aspect so the whole scene stays visible.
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
    // Up/Down arrows change pitchDeg → el viewing angle beyet8ayar visibly.
    const float yawRad = glm::radians(player.yawDeg);

    // Limit pitch for TP only (logical player pitch still ±89 for first-person).
    // Law pitch kebir awi, el camera momken tro7 ta7t el ard aw te2leb.
    const float tpPitchDeg = std::clamp(player.pitchDeg, s_tp.minPitchDeg, s_tp.maxPitchDeg);
    const float pitchRad = glm::radians(tpPitchDeg);

    // Nafs formula lookDirection, bas be clamped pitch:
    // toTarget = direction from camera toward the look-at point.
    glm::vec3 toTarget;
    toTarget.x = std::cos(yawRad) * std::cos(pitchRad);
    toTarget.y = std::sin(pitchRad);
    toTarget.z = std::sin(yawRad) * std::cos(pitchRad);
    const float len2 = glm::dot(toTarget, toTarget);
    if (len2 < 1e-12f)
        toTarget = glm::vec3(0.0f, 0.0f, -1.0f);
    else
        toTarget /= std::sqrt(len2);

    // Look at upper body (Mostafa player model will use this height later).
    outTarget = player.position + glm::vec3(0.0f, s_tp.lookAtHeight, 0.0f);

    // El camera betkoon wara el player: eye = target - toTarget * distance
    outEye = outTarget - toTarget * s_tp.distance;

    // Over-shoulder lift at pitch 0 (height − lookAtHeight). Fades with |pitch|
    // 3ashan el orbit yeb2a clear lamma tebos fo2 aw ta7t.
    const float shoulder = (s_tp.height - s_tp.lookAtHeight) * std::max(0.0f, std::cos(pitchRad));
    outEye.y += shoulder;

    // Mat5aleesh el camera te3ady ta7t el ard
    outEye.y = std::max(outEye.y, player.position.y + s_tp.minEyeAboveFeet);
}

CameraFrame buildFrame(const AppState& state,
                       const SceneBounds& bounds,
                       int framebufferWidth,
                       int framebufferHeight)
{
    const float aspect = aspectRatio(framebufferWidth, framebufferHeight);
    // Provisional vertical budget — SceneBounds has XZ only; retune when hospital assets land.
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
        // Top: look straight down. Up must NOT be (0,1,0) — would be parallel to view.
        const glm::vec3 eye = center + glm::vec3(0.0f, lift, 0.0f);
        const glm::vec3 up(0.0f, 0.0f, -1.0f); // world -Z as "up" on screen
        return makeOrtho(eye, center, up, halfW, halfH);
    }
    case CameraViewMode::Front: {
        // Front: from +Z looking toward -Z
        const glm::vec3 eye = center + glm::vec3(0.0f, 0.0f, lift);
        return makeOrtho(eye, center, glm::vec3(0.0f, 1.0f, 0.0f), halfW, halfH);
    }
    case CameraViewMode::Side: {
        // Side: from +X looking toward -X
        const glm::vec3 eye = center + glm::vec3(lift, 0.0f, 0.0f);
        return makeOrtho(eye, center, glm::vec3(0.0f, 1.0f, 0.0f), halfW, halfH);
    }
    case CameraViewMode::PerspectiveFirstPerson: {
        glm::vec3 eye = Player::eyePosition(state.player);
        const glm::vec3 front = Player::lookDirection(state.player);
        // Tiny optional shake — does not write PlayerState.
        if (s_horrorShake && state.horrorEnabled)
            eye.x += 0.02f; // placeholder shake; full animation later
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
