#ifndef AVENGERS_CAMERA_CONTROLLER_H
#define AVENGERS_CAMERA_CONTROLLER_H

#include "Common.h"
#include <glm/glm.hpp>

struct CameraFrame {
    glm::mat4 view{1.0f};
    glm::mat4 projection{1.0f};
    glm::vec3 renderPosition{0.0f}; // actual camera eye used for lighting viewPos
};

// Ahmed owns CameraController.* — proposed interface.
namespace CameraController {
    CameraFrame buildFrame(const AppState& state,
                           const SceneBounds& bounds,
                           int framebufferWidth,
                           int framebufferHeight);

    // Interaction system requests a temporary override. Does not destroy player nav state.
    void requestOverride(const FocusCameraPose& pose);
    void releaseOverride();
    bool hasOverride();

    // Horror shake is a visual offset only — never writes into PlayerState permanently.
    void setHorrorShakeEnabled(bool enabled);
}

#endif
