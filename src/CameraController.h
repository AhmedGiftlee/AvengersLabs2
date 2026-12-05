#ifndef AVENGERS_CAMERA_CONTROLLER_H
#define AVENGERS_CAMERA_CONTROLLER_H

#include "Common.h"
#include <glm/glm.hpp>

struct CameraFrame {
    glm::mat4 view{1.0f};
    glm::mat4 projection{1.0f};
    glm::vec3 renderPosition{0.0f}; // actual camera eye used for lighting viewPos
};

// Shared camera-button ids — Input keyboard and UI overlay both call applyCameraButton.
enum class CameraButtonId {
    Top,          // F1
    Front,        // F2
    Side,         // F3
    Perspective   // F4 — restore from fixed, or toggle FP/TP
};

// Ahmed owns CameraController.* — Batch 1 views + Batch 2 override/UI selection.
namespace CameraController {
    struct ThirdPersonSettings {
        float distance = 3.5f;
        float height = 2.2f;         // preferred eye Y above feet at pitch ~0
        float lookAtHeight = 1.4f;   // upper body target
        float minPitchDeg = -30.0f;
        float maxPitchDeg = 45.0f;
        float minEyeAboveFeet = 0.35f;
    };

    // SceneBounds is XZ-only (Mostafa contract). Vertical framing is provisional.
    struct FixedViewSettings {
        float provisionalSceneHeight = 6.0f;
    };

    CameraFrame buildFrame(const AppState& state,
                           const SceneBounds& bounds,
                           int framebufferWidth,
                           int framebufferHeight);

    void computeThirdPersonEyeTarget(const PlayerState& player,
                                     glm::vec3& outEye,
                                     glm::vec3& outTarget);

    // Single place for F1–F4 / on-screen button behavior (Batch 1 F4 rules preserved).
    // Ignored while an interaction override is active.
    void applyCameraButton(AppState& state, CameraButtonId button);

    // Interaction override (Ahmed ↔ Yousef). Does not edit PlayerState or cameraView.
    // Repeated requests only update the pose; they do not touch AppState saved fields.
    void requestOverride(const FocusCameraPose& pose);
    void releaseOverride();
    bool hasOverride();

    void setHorrorShakeEnabled(bool enabled);

    ThirdPersonSettings& thirdPersonSettings();
    FixedViewSettings& fixedViewSettings();
}

#endif
