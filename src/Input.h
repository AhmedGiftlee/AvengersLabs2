#ifndef AVENGERS_INPUT_H
#define AVENGERS_INPUT_H

#include "Common.h"

struct GLFWwindow;

// Ahmed owns Input.* — Batch 1: held movement/look + edge camera/scene keys.
namespace Input {
    // Continuous WASD + arrows. Clamps to the active scene bounds.
    void processHeldKeys(GLFWwindow* window, AppState& state, const SceneBounds& bounds);

    // Edge-triggered: E, 1, 2, H, F1-F4, L (L reserved for Mohamed — edge only flagged).
    void processEdgeTriggered(GLFWwindow* window, AppState& state);

    bool wasInteractPressed();
    bool wasLightingPressed(); // edge on L — Mohamed may consume later
}

#endif
