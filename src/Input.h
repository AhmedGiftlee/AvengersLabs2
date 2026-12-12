// [KEYS] [MOVE] Keyboard — see Input.cpp.
#ifndef AVENGERS_INPUT_H
#define AVENGERS_INPUT_H

#include "Common.h"

struct GLFWwindow;

// Ahmed owns Input.* — movement/look + edge camera/scene/horror keys.
namespace Input {
    void processHeldKeys(GLFWwindow* window, AppState& state, const SceneBounds& bounds);
    void processEdgeTriggered(GLFWwindow* window, AppState& state);

    // Production scene switch (keys 1/2 call this). Safe to call from tests.
    // Preserves horrorEnabled; cancels interaction; spawns into destination bounds.
    void switchScene(AppState& state, SceneId id);

    bool wasInteractPressed();
    bool wasLightingPressed();
}

#endif
