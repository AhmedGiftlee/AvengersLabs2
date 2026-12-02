#ifndef AVENGERS_INPUT_H
#define AVENGERS_INPUT_H

struct GLFWwindow;
struct AppState;

// Ahmed owns Input.* — proposed interface (not fully implemented yet).
namespace Input {
    // Continuous held-key movement / look. Uses AppState::deltaTime.
    void processHeldKeys(GLFWwindow* window, AppState& state);

    // Edge-triggered discrete actions (E, 1, 2, H, F1-F4, L).
    // Call once per frame after polling GLFW events.
    void processEdgeTriggered(GLFWwindow* window, AppState& state);

    // Returns true exactly on the frame E transitions from released to pressed.
    bool wasInteractPressed();
}

#endif
