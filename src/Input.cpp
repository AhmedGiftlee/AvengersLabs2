#include "Input.h"
#include "Common.h"

#include <GLFW/glfw3.h>

namespace {
    bool s_interactPressedEdge = false;
    bool s_eWasDown = false;
}

namespace Input {

void processHeldKeys(GLFWwindow* window, AppState& /*state*/)
{
    // Foundation stub: Ahmed implements WASD + arrows with deltaTime.
    (void)window;
}

void processEdgeTriggered(GLFWwindow* window, AppState& /*state*/)
{
    // Edge detect for E so holding the key does not spam interactions.
    // Hena bn3mel edge trigger 3ashan holding E may3melsh spam.
    const bool eDown = glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS;
    s_interactPressedEdge = eDown && !s_eWasDown;
    s_eWasDown = eDown;
}

bool wasInteractPressed()
{
    return s_interactPressedEdge;
}

} // namespace Input
