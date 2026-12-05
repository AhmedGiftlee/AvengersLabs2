#ifndef AVENGERS_CAMERA_CONTROLLER_H
#define AVENGERS_CAMERA_CONTROLLER_H

#include "Common.h"
#include <glm/glm.hpp>

struct CameraFrame {
    glm::mat4 view{1.0f};
    glm::mat4 projection{1.0f};
    glm::vec3 renderPosition{0.0f}; // actual camera eye used for lighting viewPos
};

// Ahmed owns CameraController.* — Batch 1: five normal views + override hook.
namespace CameraController {
    // Tunable third-person offsets (smoke-test friendly; final polish later).
    struct ThirdPersonSettings {
        float distance = 3.5f;
        float height = 2.2f;         // preferred eye Y above feet at pitch ~0
        float lookAtHeight = 1.4f;   // upper body target
        // TP pitch clamps (player logical pitch stays ±89 for first-person).
        float minPitchDeg = -30.0f;
        float maxPitchDeg = 45.0f;
        float minEyeAboveFeet = 0.35f; // never go under the ground
    };

    // SceneBounds is XZ-only (Mostafa contract). Vertical framing is provisional
    // until final hospital assets exist — then re-validate Top/Front/Side framing.
    struct FixedViewSettings {
        float provisionalSceneHeight = 6.0f;
    };

    CameraFrame buildFrame(const AppState& state,
                           const SceneBounds& bounds,
                           int framebufferWidth,
                           int framebufferHeight);

    // Exposed for math tests: eye + look-at for third-person (pitch-aware orbit).
    void computeThirdPersonEyeTarget(const PlayerState& player,
                                     glm::vec3& outEye,
                                     glm::vec3& outTarget);

    // Interaction system requests a temporary override. Does not destroy player nav state.
    void requestOverride(const FocusCameraPose& pose);
    void releaseOverride();
    bool hasOverride();

    // Horror shake flag — full animation is Batch 2 / later; Batch 1 keeps a tiny offset.
    void setHorrorShakeEnabled(bool enabled);

    ThirdPersonSettings& thirdPersonSettings();
    FixedViewSettings& fixedViewSettings();
}

#endif
