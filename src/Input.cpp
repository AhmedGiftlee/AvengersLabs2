// ====================================================================================
//  Input.cpp  —  KEYBOARD                                                    (Ahmed)
//  [MOVE] WASD walk + arrow keys look (held keys)   [KEYS] 1/2 scenes, H horror, E, L, F1-F4 (one press)
// ====================================================================================
#include "Input.h"
#include "Player.h"
#include "CameraController.h"
#include "Collision.h"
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
}

namespace Input {

// ====================================================================================
//  [KEYS] [SCENE1] [SCENE2] SWITCH SCENE (keys 1 / 2)
//  Cancels any interaction, then puts the player at the new scene spawn point.
// ====================================================================================
void switchScene(AppState& state, SceneId id)
{
    // Law el player 8ayar el scene, bn3mel cancel lel interaction + release override
    // Prefer harmless no-op if already on that scene (no re-spawn).
    if (state.activeScene == id && SceneSystem::activeScene().info.id == id)
        return;

    // Ahmed owns scene-switch integration. Yousef owns Interaction::cancel body.
    // Baseline cancel clears flags + releaseOverride but does not restore savedView yet
    // (see docs/YOUSEF_CANCEL_HANDOFF.md). Until then Ahmed restores here.
    const bool wasInteracting = Interaction::isActive(state);
    const CameraViewMode viewBeforeInteraction = state.interaction.savedView;
    if (wasInteracting)
        Interaction::cancel(state, SceneSystem::activeScene().info);
    CameraController::releaseOverride();
    if (wasInteracting)
        state.cameraView = viewBeforeInteraction;

    SceneSystem::setActiveScene(id);
    state.activeScene = id;

    Player::resetToSpawn(state.player, SceneSystem::activeScene().info.playerSpawn);
    Player::clampToBounds(state.player, SceneSystem::activeScene().info.bounds);
    // previousPerspective / horrorEnabled intentionally preserved.
}

// ====================================================================================
//  [MOVE] HELD KEYS: WASD walking (facing-relative) + ARROW KEYS looking
//  turnSpeedDeg = how fast the arrows turn. Walking speed is PlayerState::moveSpeed (Common.h).
//  Walking goes through Collision::movePlayer so walls/furniture block the player.
// ====================================================================================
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

    const float len2 = glm::dot(move, move);
    // Collision::movePlayer = free move + AABB slide on X/Z + scene bounds.
    // Player::move still exists for Batch 1 math tests (no solids).
    if (len2 > 1e-12f) {
        Collision::movePlayer(state.player, move / std::sqrt(len2), state.deltaTime,
                              bounds, Collision::solids());
    } else {
        Player::clampToBounds(state.player, bounds);
    }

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

// ====================================================================================
//  [KEYS] ONE-PRESS KEYS: E interact, L light intensity, 1/2 scenes, H horror, F1-F4 views
//  To change a key: replace the GLFW_KEY_... in the matching line below.
// ====================================================================================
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

    // Law el player masek el phone (Yousef), 1/2 bykteb arqam fel phone mesh by8ayar el scene.
    const bool phoneOpen = Interaction::isPhoneOpen(state);
    if (edge(glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS, s_1WasDown) && !phoneOpen)
        switchScene(state, SceneId::Scene1);
    if (edge(glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS, s_2WasDown) && !phoneOpen)
        switchScene(state, SceneId::Scene2);

    // Single shared flag — no separate CameraController horror mirror.
    if (edge(glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS, s_hWasDown))
        state.horrorEnabled = !state.horrorEnabled;

    if (edge(glfwGetKey(window, GLFW_KEY_F1) == GLFW_PRESS, s_f1WasDown))
        CameraController::applyCameraButton(state, CameraButtonId::Top);
    if (edge(glfwGetKey(window, GLFW_KEY_F2) == GLFW_PRESS, s_f2WasDown))
        CameraController::applyCameraButton(state, CameraButtonId::Front);
    if (edge(glfwGetKey(window, GLFW_KEY_F3) == GLFW_PRESS, s_f3WasDown))
        CameraController::applyCameraButton(state, CameraButtonId::Side);
    if (edge(glfwGetKey(window, GLFW_KEY_F4) == GLFW_PRESS, s_f4WasDown))
        CameraController::applyCameraButton(state, CameraButtonId::Perspective);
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
