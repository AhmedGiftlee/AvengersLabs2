#include "CameraController.h"
#include "Collision.h"
#include "Player.h"

#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace {
    bool s_hasOverride = false;
    FocusCameraPose s_override{};
    float s_elapsedSec = 0.0f;
    CameraController::ThirdPersonSettings s_tp{};
    CameraController::FixedViewSettings s_fixed{};
    CameraController::HorrorShakeSettings s_horror{};

    bool isPerspective(CameraViewMode mode)
    {
        return mode == CameraViewMode::PerspectiveFirstPerson
            || mode == CameraViewMode::PerspectiveThirdPerson;
    }

    float aspectRatio(int width, int height)
    {
        if (width <= 0 || height <= 0)
            return 1.0f;
        return static_cast<float>(width) / static_cast<float>(height);
    }

    glm::vec3 sceneCenter(const SceneViewBounds& b)
    {
        return 0.5f * (b.min + b.max);
    }

    void orthoExtents(const SceneViewBounds& b, CameraViewMode mode, float aspect,
                      float& halfW, float& halfH)
    {
        const glm::vec3 span = glm::max(b.max - b.min, glm::vec3(0.1f));
        const float horizontal = mode == CameraViewMode::Side ? span.z : span.x;
        const float vertical = mode == CameraViewMode::Top ? span.z : span.y;
        // Kol fixed view by-fit el axes elli bayna feeha, ma-nzoomsh 3ala 3om2 el room.
        halfH = 0.55f * std::max(vertical, horizontal / aspect);
        halfW = halfH * aspect;
    }

    FocusCameraPose sanitizePose(const FocusCameraPose& pose)
    {
        FocusCameraPose safe = pose;
        glm::vec3 delta = safe.target - safe.position;
        if (glm::dot(delta, delta) < 1e-8f) {
            safe.target = safe.position + glm::vec3(0.0f, 0.0f, -1.0f);
            delta = safe.target - safe.position;
        }
        glm::vec3 forward = glm::normalize(delta);
        if (std::abs(glm::dot(forward, glm::vec3(0.0f, 1.0f, 0.0f))) > 0.999f)
            safe.target += glm::vec3(0.05f, 0.0f, 0.0f);
        return safe;
    }

    CameraFrame makePerspective(const glm::vec3& eye, const glm::vec3& target,
                                const glm::vec3& up, float aspect)
    {
        CameraFrame f;
        f.renderPosition = eye;
        glm::vec3 safeTarget = target;
        glm::vec3 direction = safeTarget - eye;
        // Lazem el eye wel target mayeb2osh nafs el makan.
        if (glm::dot(direction, direction) < 1e-8f) {
            direction = glm::vec3(0.0f, 0.0f, -1.0f);
            safeTarget = eye + direction;
        }
        direction = glm::normalize(direction);
        glm::vec3 safeUp = glm::dot(up, up) < 1e-8f
            ? glm::vec3(0.0f, 1.0f, 0.0f) : up;
        // Law el camera basel fo2 aw ta7t 3alatool, el direction momken yeb2a parallel lel up.
        // Sa3etha bnesta5dem up tany 3ashan lookAt mayetla3sh matrix ghalat.
        if (std::abs(glm::dot(direction, glm::normalize(safeUp))) > 0.999f)
            safeUp = std::abs(direction.z) < 0.9f
                ? glm::vec3(0.0f, 0.0f, -1.0f) : glm::vec3(1.0f, 0.0f, 0.0f);
        f.view = glm::lookAt(eye, safeTarget, safeUp);
        f.projection = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 200.0f);
        return f;
    }

    CameraFrame makeOrtho(const glm::vec3& eye, const glm::vec3& target, const glm::vec3& up,
                          float halfW, float halfH, float farPlane)
    {
        CameraFrame f;
        f.renderPosition = eye;
        f.view = glm::lookAt(eye, target, up);
        f.projection = glm::ortho(-halfW, halfW, -halfH, halfH, 0.1f, farPlane);
        return f;
    }

    // Map raw sin/cos shake into camera right/up so the wobble is view-relative.
    glm::vec3 viewRelativeOffset(const glm::vec3& eye, const glm::vec3& target,
                                 const glm::vec3& preferredUp, const glm::vec3& local)
    {
        glm::vec3 forward = target - eye;
        const float f2 = glm::dot(forward, forward);
        if (f2 < 1e-12f)
            return local;
        forward /= std::sqrt(f2);

        glm::vec3 right = glm::cross(forward, preferredUp);
        const float r2 = glm::dot(right, right);
        if (r2 < 1e-12f)
            right = glm::cross(forward, glm::vec3(1.0f, 0.0f, 0.0f));
        if (glm::dot(right, right) < 1e-12f)
            right = glm::vec3(1.0f, 0.0f, 0.0f);
        else
            right = glm::normalize(right);

        glm::vec3 up = glm::normalize(glm::cross(right, forward));
        // local.x = right, local.y = up, local.z = along-view (kept small)
        return right * local.x + up * local.y + forward * (local.z * 0.25f);
    }

    // Hena bnhaz el camera bas, mesh el player nafso (earthquake rumble)
    void applyHorrorToPose(glm::vec3& eye, glm::vec3& target, glm::vec3& up,
                           float amplitude)
    {
        // Kol frame bn7seb offset gedid 3ashan el shake mayetgam3sh
        const float time = s_elapsedSec;
        const glm::vec3 local = CameraController::computeHorrorOffset(time, amplitude);
        const glm::vec3 world = viewRelativeOffset(eye, target, up, local);
        eye += world;
        target += world; // shared translation keeps base look direction

        // Build camera axes after the translational rumble
        glm::vec3 forward = target - eye;
        const float f2 = glm::dot(forward, forward);
        if (f2 < 1e-12f)
            return;
        forward /= std::sqrt(f2);

        glm::vec3 right = glm::cross(forward, up);
        if (glm::dot(right, right) < 1e-12f)
            right = glm::cross(forward, glm::vec3(1.0f, 0.0f, 0.0f));
        if (glm::dot(right, right) < 1e-12f)
            return;
        right = glm::normalize(right);
        glm::vec3 camUp = glm::normalize(glm::cross(right, forward));

        // Subtle angular jitter: only target moves a bit → creepy look wobble
        // (Player yaw/pitch stay unchanged — render-only)
        const auto& shake = CameraController::horrorShakeSettings();
        const float jitter = amplitude * shake.lookJitterScale;
        const float jitterX = jitter * std::sin(time * shake.freqRollA + 0.35f);
        const float jitterY = jitter * 0.35f * std::cos(time * shake.freqRollB + 1.1f);
        target += right * jitterX + camUp * jitterY;

        // Small roll around the look axis (irregular product of two waves)
        const float rollDeg = shake.rollDegMax
            * std::sin(time * shake.freqRollA) * std::cos(time * shake.freqRollB * 0.85f + 0.7f);
        const float roll = glm::radians(rollDeg);
        // Rodrigues around forward: mix camUp toward right
        up = glm::normalize(camUp * std::cos(roll) + right * std::sin(roll));
    }
}

namespace CameraController {

HorrorShakeSettings& horrorShakeSettings() { return s_horror; }

void setElapsedTime(float elapsedSec)
{
    s_elapsedSec = elapsedSec;
}

// [HORROR] Camera shake offset (sizes in HorrorShakeSettings, CameraController.h).
glm::vec3 computeHorrorOffset(float elapsedSec, float amplitude)
{
    // Earthquake-style: overlapping high-freq waves + slow pulse envelope.
    // Fresh each call — never offset += previousFrame.
    const float time = elapsedSec;

    // Pulse ∈ [pulseMin, pulseMax]: slow*mid product → irregular stronger rumbles
    // Hena bn3mel envelope 3ashan el rumble yeb2a irregular mesh bounce wa7ed
    const float wave = std::sin(time * s_horror.pulseFreqSlow)
        * std::sin(time * s_horror.pulseFreqMid + 0.85f);
    const float pulse = s_horror.pulseMin
        + (s_horror.pulseMax - s_horror.pulseMin) * (0.5f * (1.0f + wave));

    // Lateral (x): sum of three sines/cosines — rapid horizontal chatter
    const float latSum = s_horror.weightLatA + s_horror.weightLatB + s_horror.weightLatC;
    const float latRaw =
        s_horror.weightLatA * std::sin(time * s_horror.freqLatA)
        + s_horror.weightLatB * std::sin(time * s_horror.freqLatB + 1.15f)
        + s_horror.weightLatC * std::cos(time * s_horror.freqLatC + 0.40f);
    const float lat = (latSum > 1e-6f) ? (latRaw / latSum) : 0.0f;

    glm::vec3 offset;
    offset.x = amplitude * s_horror.lateralScale * pulse * lat;
    // Vertical kept weak — mat5aleesh bobbing na3em fo2/ta7t
    offset.y = amplitude * s_horror.verticalScale * pulse
        * std::sin(time * s_horror.freqVert + 2.05f);
    offset.z = amplitude * s_horror.depthScale * pulse
        * std::cos(time * s_horror.freqDepth + 0.55f);

    const float len = glm::length(offset);
    if (len > s_horror.maxOffset && len > 1e-8f)
        offset *= s_horror.maxOffset / len;
    return offset;
}

// [CAMERA] Third person: camera behind / above the player (distances in ThirdPersonSettings).
void computeThirdPersonEyeTarget(const PlayerState& player,
                                 glm::vec3& outEye,
                                 glm::vec3& outTarget)
{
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

// [CAMERA] [KEYS] What each view button does: F1 top, F2 front, F3 side, and F4 goes back to
// perspective (or switches between first and third person if you are already in perspective).
void applyCameraButton(AppState& state, CameraButtonId button)
{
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

CameraFrame buildFrame(const AppState& state,  // Convert a walking rectangle to approximate three-dimensional camera bounds.
                       const SceneBounds& bounds,
                       int framebufferWidth,
                       int framebufferHeight)
{
    const float height = s_fixed.provisionalSceneHeight;  // Supply a height when full geometry measurements are unavailable.
    return buildFrame(state, SceneViewBounds{  // Delegate to the same implementation used by measured rooms.
        glm::vec3(bounds.minX, 0.0f, bounds.minZ),  // Use the lower horizontal corner at floor level.
        glm::vec3(bounds.maxX, height, bounds.maxZ)},  // Use the upper corner and estimated height.
        framebufferWidth, framebufferHeight);  // Preserve the actual framebuffer size for projection.
}

CameraFrame buildFrame(const AppState& state,  // Build the final camera that main inverts to obtain lighting viewPos.
                       const SceneViewBounds& bounds,  // These limits enclose rendered geometry rather than just the walkable floor.
                       int framebufferWidth,  // Use the width in pixels for the aspect ratio.
                       int framebufferHeight)  // Use the current drawable height.
{
    const float aspect = aspectRatio(framebufferWidth, framebufferHeight);  // Correct the image proportions for the window shape.
    const glm::vec3 center = sceneCenter(bounds);  // Fixed views look towards the middle of the room.
    // Shared flag only — Law el horror et2afal, bnrg3 lel camera el 3adeya
    const bool horrorOn = state.horrorEnabled;  // Use the same H flag as Lighting::evaluateForFrame.

    float halfW = 1.0f, halfH = 1.0f;  // Reserve half-width and half-height for the fixed projection.
    orthoExtents(bounds, state.cameraView, aspect, halfW, halfH);  // Fit the selected view to this room.
    const glm::vec3 span = glm::max(bounds.max - bounds.min, glm::vec3(0.1f));  // Prevent a flat scene dimension from giving a zero span.
    const float maxSpan = std::max({span.x, span.y, span.z});  // Use the longest dimension to choose camera distance.
    const float lift = maxSpan + 4.0f;  // Leave extra clearance beyond the room.
    const float farPlane = lift + maxSpan + 4.0f;  // Place the far clipping plane beyond the distant wall.

    // Interaction close-up: use the object's camera pose instead of the normal camera.
    if (s_hasOverride) {  // An interaction takes priority over ordinary camera controls.
        // El interaction camera leha makan mo7adad — keep authored eye/target.
        // Do NOT run third-person boom resolution (door target sits on a wall slab).
        glm::vec3 eye = s_override.position;  // Start at the close-up eye specified on the object.
        glm::vec3 target = s_override.target;  // Aim at the interaction's chosen detail.
        glm::vec3 up(0.0f, 1.0f, 0.0f);  // Use positive Y as the initial up direction.
        // Does not mutate stored s_override — shake is render-only.
        if (horrorOn)  // Include shared horror effects during close-ups.
            applyHorrorToPose(eye, target, up, s_horror.amplitudeOverride);  // Use the interaction-specific motion strength.
        // Only a small push-out if the eye itself ends inside solid geometry.
        eye = Collision::resolveInteractionEye(eye, Collision::solids());  // Keep the camera outside solid geometry.
        return makePerspective(eye, target, up, aspect);  // Use this corrected eye for the close-up and its highlights.
    }

    glm::vec3 eye(0.0f);  // Store the world position of the chosen eye.
    glm::vec3 target(0.0f);  // Store the world point the camera looks towards.
    glm::vec3 up(0.0f, 1.0f, 0.0f);  // Begin with the normal upright orientation.
    bool useOrtho = false;  // Perspective is the default unless a fixed camera is chosen.
    bool useTpCollision = false;  // Track whether the following camera needs an obstacle check.
    bool useFpCollision = false;  // Track whether the player's eye needs correction after shaking.

    switch (state.cameraView) {  // Select a camera pose from the UI or keyboard state.
    case CameraViewMode::Top: {  // The top view looks vertically downwards.
        eye = center + glm::vec3(0.0f, lift, 0.0f);  // Raise the eye above the centre.
        target = center;  // Aim back at the room.
        up = glm::vec3(0.0f, 0.0f, -1.0f); // must not be parallel to view | Use negative Z as up to avoid aligning it with the sight line.
        useOrtho = true;  // Use parallel projection for a whole-room view.
        break;
    }
    case CameraViewMode::Front: {  // The front view looks along negative Z.
        eye = center + glm::vec3(0.0f, 0.0f, lift);  // Stand beyond the positive Z wall.
        target = center;  // Keep the room in the middle.
        useOrtho = true;  // Avoid perspective shrinkage in this fixed view.
        break;
    }
    case CameraViewMode::Side: {  // The side view looks along negative X.
        eye = center + glm::vec3(lift, 0.0f, 0.0f);  // Stand beyond the positive X wall.
        target = center;  // Aim at the same room centre.
        useOrtho = true;  // Choose the side-view orthographic projection.
        break;
    }
    case CameraViewMode::PerspectiveFirstPerson: {  // Place the eye at the player's head.
        eye = Player::eyePosition(state.player);  // Add the configured eye height to the player's feet.
        const glm::vec3 front = Player::lookDirection(state.player);  // Read the player's yaw and pitch as a direction.
        target = eye + front;  // Look one direction vector ahead.
        useFpCollision = true;  // Enable eye correction for first-person shake.
        break;
    }
    case CameraViewMode::PerspectiveThirdPerson:  // The follow camera can see the detective's body.
    default: {
        computeThirdPersonEyeTarget(state.player, eye, target);  // Derive an eye behind the player and a focus point.
        useTpCollision = true;  // Ask for collision correction before returning this view.
        break;
    }
    }

    // Fixed Top/Front/Side stay outside the room — no boom-arm collision.
    if (useTpCollision)  // A following camera could pass through furniture.
        eye = Collision::resolveThirdPersonEye(target, eye, Collision::solids());  // Pull the eye back into a usable position.

    if (horrorOn) {  // Apply shake after choosing the basic view.
        const float amp = useOrtho ? s_horror.amplitudeFixed : s_horror.amplitudePersp;  // Fixed and perspective cameras use different motion strengths.
        applyHorrorToPose(eye, target, up, amp);  // Offset the actual pose that will become the view matrix.
        // Guard Top lookAt after shake: keep up not parallel to view direction.
        if (state.cameraView == CameraViewMode::Top) {  // Guard the straight-down camera against unstable orientation.
            glm::vec3 viewDir = target - eye;  // Compute the new sight line after shake.
            if (glm::dot(viewDir, viewDir) > 1e-12f) {  // Avoid normalising a zero vector.
                viewDir = glm::normalize(viewDir);  // Only compare directions once the length is one.
                if (std::abs(glm::dot(viewDir, up)) > 0.98f)  // Check whether up is almost parallel to the viewing direction.
                    up = glm::vec3(0.0f, 0.0f, -1.0f);  // Switch to a stable horizontal up vector.
            }
        }
        // Perspective: re-apply boom clamp so shake never accumulates into a wall.
        if (useTpCollision)  // Shake may have moved the follow camera back into an obstacle.
            eye = Collision::resolveThirdPersonEye(target, eye, Collision::solids());  // Recheck its path after the motion.
        if (useFpCollision) {  // The first-person eye also needs to remain clear.
            // FP eye sits on the collision-safe player; pull toward chest if shake enters a solid.
            const glm::vec3 focus = state.player.position  // Use the body as the anchor for this correction.
                + glm::vec3(0.0f, state.player.eyeHeight * 0.5f, 0.0f);  // Raise the anchor halfway towards the head.
            eye = Collision::resolveThirdPersonEye(focus, eye, Collision::solids());  // Constrain the eye against nearby solids.
            target = eye + Player::lookDirection(state.player);  // Keep looking along the player's intended direction.
        }
    }

    if (useOrtho)  // Choose the projection after all pose corrections.
        return makeOrtho(eye, target, up, halfW, halfH, farPlane);  // Return the fixed view with the measured room extents.
    return makePerspective(eye, target, up, aspect);  // Return a perspective frame for ordinary navigation.
}

// [INTERACT] [CAMERA] Interaction close-up: this pose wins over the normal camera until releaseOverride.
void requestOverride(const FocusCameraPose& pose)  // Allow an interaction to take control of the next rendered view.
{
    s_override = sanitizePose(pose);
    s_hasOverride = true;
}

void releaseOverride()  // Restore normal camera selection when the action ends.
{
    s_hasOverride = false;
}

bool hasOverride()  // Tell main when fixed-view cutaways should be suppressed.
{
    return s_hasOverride;
}

} // namespace CameraController
