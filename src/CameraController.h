// [CAMERA] [HORROR] Cameras + shake settings — see CameraController.cpp.
#ifndef AVENGERS_CAMERA_CONTROLLER_H
#define AVENGERS_CAMERA_CONTROLLER_H

#include "Common.h"
#include <glm/glm.hpp>

struct CameraFrame {
    glm::mat4 view{1.0f};
    glm::mat4 projection{1.0f};
    glm::vec3 renderPosition{0.0f}; // actual camera eye used for lighting viewPos
};

// Visual bounds of loaded models. Movement still uses SceneBounds.
struct SceneViewBounds {
    glm::vec3 min{0.0f};
    glm::vec3 max{0.0f};
};

enum class CameraButtonId {
    Top,
    Front,
    Side,
    Perspective
};

// Ahmed owns CameraController.* — Batch 1–3: views, override, horror shake.
namespace CameraController {
    // [CAMERA] Third person distance / height (change these to move the camera).
    struct ThirdPersonSettings {
        float distance = 3.5f;
        float height = 2.2f;
        float lookAtHeight = 1.4f;
        float minPitchDeg = -30.0f;
        float maxPitchDeg = 45.0f;
        float minEyeAboveFeet = 0.35f;
    };

    // [CAMERA] Top / Front / Side view framing.
    struct FixedViewSettings {
        float provisionalSceneHeight = 6.0f;
    };

    // Tunable earthquake-style rumble (seconds-based overlapping sin/cos — not frame-count).
    // Ahmed: change amplitude* / lateralScale for stronger/weaker; maxOffset is the hard clamp.
    // [HORROR] Camera shake strength + speed.
    struct HorrorShakeSettings {
        // Base translation strength (world units before axis scales)
        float amplitudePersp = 0.088f;    // FP / TP
        float amplitudeFixed = 0.24f;     // Top / Front / Side
        float amplitudeOverride = 0.048f; // quieter during interaction focus
        float maxOffset = 0.30f;          // hard bound — never exceed this length

        // Lateral (camera-right) rumble — several high frequencies overlapping
        float freqLatA = 18.7f;
        float freqLatB = 29.3f;
        float freqLatC = 43.1f;
        float weightLatA = 1.00f;
        float weightLatB = 0.70f;
        float weightLatC = 0.45f;
        float lateralScale = 1.25f;       // emphasize horizontal vibration

        // Depth (along look) — medium chatter
        float freqDepth = 24.0f;
        float depthScale = 0.50f;

        // Vertical — keep SMALL so it is not a smooth bounce
        float freqVert = 14.2f;
        float verticalScale = 0.18f;

        // Slow envelope: occasional stronger rumble moments (still deterministic)
        float pulseFreqSlow = 1.65f;
        float pulseFreqMid = 4.05f;
        float pulseMin = 0.50f;           // never fully calm while horror is on
        float pulseMax = 1.00f;

        // Subtle rotational feel (does not write PlayerState yaw/pitch)
        float rollDegMax = 1.35f;         // camera roll around look axis
        float lookJitterScale = 0.40f;    // extra target-only nudge (angular)
        float freqRollA = 16.5f;
        float freqRollB = 25.8f;
    };

    // Call once per frame with glfwGetTime() (or any monotonic seconds clock).
    void setElapsedTime(float elapsedSec);

    CameraFrame buildFrame(const AppState& state,
                           const SceneBounds& bounds,
                           int framebufferWidth,
                           int framebufferHeight);

    CameraFrame buildFrame(const AppState& state,
                           const SceneViewBounds& bounds,
                           int framebufferWidth,
                           int framebufferHeight);

    void computeThirdPersonEyeTarget(const PlayerState& player,
                                     glm::vec3& outEye,
                                     glm::vec3& outTarget);

    void applyCameraButton(AppState& state, CameraButtonId button);

    void requestOverride(const FocusCameraPose& pose);
    void releaseOverride();
    bool hasOverride();

    // Deterministic offset for tests — recomputed from time (never accumulated).
    // Horror on/off uses AppState::horrorEnabled only (no redundant internal flag).
    glm::vec3 computeHorrorOffset(float elapsedSec, float amplitude);

    HorrorShakeSettings& horrorShakeSettings();
}

#endif
