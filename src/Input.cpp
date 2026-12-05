#include "Input.h"
#include "Player.h"
#include "CameraController.h"
#include "Interaction.h"
#include "Scene.h"

#include <cmath>
#include <GLFW/glfw3.h>

namespace {
    bool s_interactPressedEdge = false;
    bool s_lightingPressedEdge = false;

    bool s_eWasDown = false;
    bool s_1WasDown = false;
    bool s_2WasDown = false;
    bool s_hWasDown = false;
    bool s_f1WasDown = false;
    bool s_f2WasDown = false;
    bool s_f3WasDown = false;
    bool s_f4WasDown = false;
    bool s_lWasDown = false;

    bool isPerspective(CameraViewMode mode)
    {
        return mode == CameraViewMode::PerspectiveFirstPerson
            || mode == CameraViewMode::PerspectiveThirdPerson;
    }
}

namespace Input {

void processHeldKeys(GLFWwindow* window, AppState& state, const SceneBounds& bounds)
{
    // Hena bn7aded el direction el player basess feha (XZ only — pitch does not fly)
    const glm::vec3 forward = Player::forwardXZ(state.player);
    const glm::vec3 right = Player::rightXZ(state.player);

    glm::vec3 move(0.0f);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) move += forward;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) move -= forward;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) move -= right;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) move += right;

    // Normalize so diagonal is not faster; skip zero vector safely.
    const float len2 = glm::dot(move, move);
    if (len2 > 1e-12f)
        Player::move(state.player, move / std::sqrt(len2), state.deltaTime);

    // Arrow look — continuous, uses deltaTime (degrees per second).
    const float turnSpeedDeg = 90.0f;
    float yawDelta = 0.0f;
    float pitchDelta = 0.0f;
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)  yawDelta -= turnSpeedDeg * state.deltaTime;
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) yawDelta += turnSpeedDeg * state.deltaTime;
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)    pitchDelta += turnSpeedDeg * state.deltaTime;
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)  pitchDelta -= turnSpeedDeg * state.deltaTime;
    if (yawDelta != 0.0f || pitchDelta != 0.0f)
        Player::applyLook(state.player, yawDelta, pitchDelta);

    Player::clampToBounds(state.player, bounds);
}

void processEdgeTriggered(GLFWwindow* window, AppState& state)
{
    auto edge = [](bool down, bool& wasDown) {
        const bool pressed = down && !wasDown;
        wasDown = down;
        return pressed;
    };

    const bool eDown = glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS;
    s_interactPressedEdge = edge(eDown, s_eWasDown);

    const bool lDown = glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS;
    s_lightingPressedEdge = edge(lDown, s_lWasDown);

    // Scene switch 1 / 2
    if (edge(glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS, s_1WasDown)) {
        if (Interaction::isActive(state))
            Interaction::cancel(state, SceneSystem::activeScene().info);
        SceneSystem::setActiveScene(SceneId::Scene1);
        state.activeScene = SceneId::Scene1;
        Player::resetToSpawn(state.player, SceneSystem::activeScene().info.playerSpawn);
    }
    if (edge(glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS, s_2WasDown)) {
        if (Interaction::isActive(state))
            Interaction::cancel(state, SceneSystem::activeScene().info);
        SceneSystem::setActiveScene(SceneId::Scene2);
        state.activeScene = SceneId::Scene2;
        Player::resetToSpawn(state.player, SceneSystem::activeScene().info.playerSpawn);
    }

    // Horror toggle (flag only — full shake in later batch)
    if (edge(glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS, s_hWasDown)) {
        state.horrorEnabled = !state.horrorEnabled;
        CameraController::setHorrorShakeEnabled(state.horrorEnabled);
    }

    // F1 Top / F2 Front / F3 Side — save perspective before leaving it
    if (edge(glfwGetKey(window, GLFW_KEY_F1) == GLFW_PRESS, s_f1WasDown)) {
        if (isPerspective(state.cameraView))
            state.previousPerspective = state.cameraView;
        state.cameraView = CameraViewMode::Top;
    }
    if (edge(glfwGetKey(window, GLFW_KEY_F2) == GLFW_PRESS, s_f2WasDown)) {
        if (isPerspective(state.cameraView))
            state.previousPerspective = state.cameraView;
        state.cameraView = CameraViewMode::Front;
    }
    if (edge(glfwGetKey(window, GLFW_KEY_F3) == GLFW_PRESS, s_f3WasDown)) {
        if (isPerspective(state.cameraView))
            state.previousPerspective = state.cameraView;
        state.cameraView = CameraViewMode::Side;
    }

    // F4: from fixed view → restore previous perspective;
    // while already in perspective → toggle first / third person.
    // Edge-only so holding F4 does not spam toggle.
    if (edge(glfwGetKey(window, GLFW_KEY_F4) == GLFW_PRESS, s_f4WasDown)) {
        if (!isPerspective(state.cameraView)) {
            state.cameraView = state.previousPerspective;
        } else if (state.cameraView == CameraViewMode::PerspectiveFirstPerson) {
            state.cameraView = CameraViewMode::PerspectiveThirdPerson;
            state.previousPerspective = state.cameraView;
        } else {
            state.cameraView = CameraViewMode::PerspectiveFirstPerson;
            state.previousPerspective = state.cameraView;
        }
    }
}

bool wasInteractPressed()
{
    return s_interactPressedEdge;
}

bool wasLightingPressed()
{
    return s_lightingPressedEdge;
}

} // namespace Input
