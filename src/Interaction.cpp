#include "Interaction.h"
#include "Animation.h"
#include "CameraController.h"
#include "Player.h"

#include <cmath>
#include <glm/glm.hpp>
#include <GLFW/glfw3.h>

namespace {

bool isValidIndex(const SceneInfo& scene, int index)
{
    return index >= 0 && index < static_cast<int>(scene.objects.size());
}

// Law el scene owner nesy y7ot focusCamera (position == target), n3mel pose default
// odam el object 3ashan glm::lookAt mayboza3sh.
FocusCameraPose focusPoseFor(const SceneObject& object)
{
    if (glm::length(object.focusCamera.position - object.focusCamera.target) > 0.001f)
        return object.focusCamera;

    FocusCameraPose pose;
    pose.target = object.basePosition + glm::vec3(0.0f, 0.5f, 0.0f);
    pose.position = object.basePosition + glm::vec3(0.0f, 1.5f, 2.5f);
    return pose;
}

// Shared ending for normal finish and cancel:
// reset object -> release override -> restore previous camera mode -> clear state.
void finishInteraction(AppState& app, SceneInfo& scene)
{
    // Hena bn3mel reset lel object ba3d el animation
    if (isValidIndex(scene, app.interaction.objectIndex))
        Animation::restoreObject(scene.objects[app.interaction.objectIndex]);

    CameraController::releaseOverride();

    // Nerga3 el camera mode elly kan abl el interaction, w el player le makano
    // (kan mestakhabi wara el focus camera).
    app.cameraView = app.interaction.savedView;
    app.player = app.interaction.savedPlayer;

    app.interaction.active = false;
    app.interaction.objectIndex = -1;
    app.interaction.elapsedSec = 0.0f;
    app.interaction.activeType = AnimationType::None;
    app.interaction.progress = 0.0f;
    app.interaction.holding = false;
    app.interaction.releasing = false;
    // Lama el phone yet2fel, el rakam elly etkatab yetmese7
    app.interaction.phoneDigits.clear();
    app.interaction.phoneCallBlocked = false;
}

// Edge detection for the phone keys (same idea as Input.cpp).
bool s_digitWasDown[10] = {};
bool s_backspaceWasDown = false;
bool s_enterWasDown = false;

bool keyEdge(bool down, bool& wasDown)
{
    const bool pressed = down && !wasDown;
    wasDown = down;
    return pressed;
}

const size_t MAX_PHONE_DIGITS = 12;

// How far behind the focus camera the player body waits during a close-up.
const float BODY_BEHIND_CAMERA = 0.9f;

} // namespace

namespace Interaction {

int findNearestEligible(const SceneInfo& scene, const PlayerState& player)
{
    const glm::vec3 forward = Player::forwardXZ(player);
    int bestIndex = -1;
    float bestDist = 0.0f;

    for (int i = 0; i < static_cast<int>(scene.objects.size()); ++i) {
        const SceneObject& object = scene.objects[i];
        if (!object.interactive)
            continue;

        // Hena bn7seb el distance ben el player wel object (3ala el XZ bas)
        glm::vec3 toObject = object.basePosition - player.position;
        toObject.y = 0.0f;
        const float dist = glm::length(toObject);

        // Law el player b3eed, el interaction mesh hat7sal
        if (dist > object.interactionRange)
            continue;

        // Angle check bel dot product: dot(forward, dir) = cos(angle).
        // cos akbar = angle as8ar. Law el player wa2ef 3al object nafso (dist ~ 0) nesma7.
        if (dist > 0.001f) {
            const float cosAngle = glm::dot(forward, toObject / dist);
            const float minCos = std::cos(glm::radians(object.viewAngleThresholdDeg));
            if (cosAngle < minCos)
                continue; // el player bybos b3eed 3an el object
        }

        // Ne5tar el a2rab men el eligible objects
        if (bestIndex == -1 || dist < bestDist) {
            bestIndex = i;
            bestDist = dist;
        }
    }
    return bestIndex;
}

void tryStart(AppState& app, SceneInfo& scene)
{
    if (app.interaction.active) {
        // Phone/monitor: law el object maftoo7 w mestanny, E tany beyrag3o (hang up / turn off)
        if (app.interaction.holding) {
            app.interaction.holding = false;
            app.interaction.releasing = true;
        }
        // Ay interaction tanya sh3'ala: el E ma7sabsh
        return;
    }

    const int index = findNearestEligible(scene, app.player);
    if (index < 0)
        return; // mafeesh object eligible -> no-op

    SceneObject& object = scene.objects[index];

    // Bn7afez 3ala el camera mode abl el interaction
    app.interaction.savedView = app.cameraView;
    app.interaction.savedPlayer = app.player;

    app.interaction.active = true;
    app.interaction.objectIndex = index;
    app.interaction.elapsedSec = 0.0f;
    app.interaction.activeType = object.animationType;
    app.interaction.progress = 0.0f;
    app.interaction.holding = false;
    app.interaction.releasing = false;

    // El switch by8ayar 7alet el fans mn awel ma yedos (on <-> off)
    if (object.animationType == AnimationType::FanSwitch)
        app.fanOn = !app.fanOn;

    // Nebda2 men state nedeef (law kan feeh horror offsets aw 7aga)
    Animation::restoreObject(object);

    // El camera troo7 lel focus pose — override mo2aqat, mesh beyghayar PlayerState
    const FocusCameraPose pose = focusPoseFor(object);
    CameraController::requestOverride(pose);

    // El body beta3 el player kan bey2af odam el focus camera: ne2a3do wara el camera
    // (bara el view). savedPlayer byerga3o makano bel zabt lama el interaction te5las.
    glm::vec3 back = pose.position - pose.target;
    back.y = 0.0f;
    back = (glm::length(back) > 0.001f) ? glm::normalize(back) : -Player::forwardXZ(app.player);
    app.player.position = glm::vec3(pose.position.x, app.player.position.y, pose.position.z)
                        + back * BODY_BEHIND_CAMERA;
}

void update(AppState& app, SceneInfo& scene, float deltaTime)
{
    if (!app.interaction.active)
        return;

    // Safety: law el index mesh valid (masalan el scene et8ayaret), ne2fel b amaan
    if (!isValidIndex(scene, app.interaction.objectIndex)) {
        finishInteraction(app, scene);
        return;
    }

    SceneObject& object = scene.objects[app.interaction.objectIndex];
    const float duration = (object.animationDurationSec > 0.01f) ? object.animationDurationSec : 0.01f;

    if (object.holdUntilKeyPressed) {
        // Hold objects: progress yetla3 le 1 w yo2af, w ba3d E tany yenzel le 0
        if (app.interaction.releasing) {
            // El rogoo3 asra3 (double speed) 3ashan el player mayestanash
            app.interaction.progress -= 2.0f * deltaTime / duration;
            if (app.interaction.progress <= 0.0f) {
                finishInteraction(app, scene);
                return;
            }
        } else if (!app.interaction.holding) {
            app.interaction.progress += deltaTime / duration;
            if (app.interaction.progress >= 1.0f) {
                app.interaction.progress = 1.0f;
                app.interaction.holding = true;
            }
        }
        Animation::updateObjectAnimation(object, app.interaction.progress * duration, duration);
        return;
    }

    // deltaTime 3ashan el animation te5od nafs el wa2t ay kan el FPS
    app.interaction.elapsedSec += deltaTime;
    app.interaction.progress = app.interaction.elapsedSec / duration;
    Animation::updateObjectAnimation(object, app.interaction.elapsedSec, duration);

    // El animation 5elset -> restore object + camera
    if (app.interaction.elapsedSec >= duration)
        finishInteraction(app, scene);
}

void cancel(AppState& app, SceneInfo& scene)
{
    // Law el player 8ayar el scene mid-interaction, cancel w restore.
    // Lazem yet3ml call ABL ma el scene tet8ayar 3ashan n-reset el object el sa7.
    if (!app.interaction.active)
        return;
    finishInteraction(app, scene);
}

bool isActive(const AppState& app)
{
    return app.interaction.active;
}

void updatePrompt(AppState& app, SceneInfo& scene, float timeSec)
{
    app.interaction.prompt.clear();

    // Wa2t el interaction el animation hya elly bet7aded el lon — mane-lmesh 7aga
    if (app.interaction.active)
        return;

    // Nerga3 kol el interactive objects le lonhom el 3ady, ba3d keda nenawar el target bas
    for (SceneObject& object : scene.objects)
        if (object.interactive)
            object.animColor = glm::vec3(1.0f);

    // Nafs el test beta3 E (distance + angle) 3ashan el prompt yetla3 bas lama E hatshta3'al
    const int index = findNearestEligible(scene, app.player);
    if (index < 0)
        return;

    SceneObject& target = scene.objects[index];
    const std::string name = target.interactName.empty() ? "THIS" : target.interactName;
    app.interaction.prompt = "PRESS E TO INTERACT WITH " + name;

    // Glow bate2 (pulse) 3ashan el player yeshoof anhy object hayet7arak
    const float pulse = 0.5f + 0.5f * std::sin(timeSec * 4.0f);
    target.animColor = glm::mix(glm::vec3(1.15f), glm::vec3(1.55f, 1.45f, 1.1f), pulse);
}

bool isPhoneOpen(const AppState& app)
{
    return app.interaction.active && app.interaction.activeType == AnimationType::PhonePickup;
}

void processPhoneKeys(GLFWwindow* window, AppState& app)
{
    // Bn-update el edge state kol frame 7atta law el phone ma2fool,
    // 3ashan zorar mados abl ma nerfa3 el phone mayet7esebsh.
    bool digitPressed[10] = {};
    for (int d = 0; d < 10; ++d) {
        const bool down = glfwGetKey(window, GLFW_KEY_0 + d) == GLFW_PRESS
                       || glfwGetKey(window, GLFW_KEY_KP_0 + d) == GLFW_PRESS;
        digitPressed[d] = keyEdge(down, s_digitWasDown[d]);
    }
    const bool backspacePressed =
        keyEdge(glfwGetKey(window, GLFW_KEY_BACKSPACE) == GLFW_PRESS, s_backspaceWasDown);
    const bool enterPressed =
        keyEdge(glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_PRESS
                || glfwGetKey(window, GLFW_KEY_KP_ENTER) == GLFW_PRESS, s_enterWasDown);

    // Law el phone mesh f eed el player (aw byet2fel), el arqam malhash lazma hena
    if (!isPhoneOpen(app) || app.interaction.releasing)
        return;

    InteractionState& phone = app.interaction;
    for (int d = 0; d < 10; ++d) {
        if (!digitPressed[d])
            continue;
        // Ba3d "blocked" ay rakam gdeed bybda2 number gdeed
        if (phone.phoneCallBlocked) {
            phone.phoneDigits.clear();
            phone.phoneCallBlocked = false;
        }
        if (phone.phoneDigits.size() < MAX_PHONE_DIGITS)
            phone.phoneDigits += static_cast<char>('0' + d);
    }

    if (backspacePressed && !phone.phoneDigits.empty()) {
        phone.phoneDigits.pop_back();
        phone.phoneCallBlocked = false;
    }

    // Enter = call. Ay rakam yetkatab, el phone blocked (horror touch)
    if (enterPressed && !phone.phoneDigits.empty())
        phone.phoneCallBlocked = true;
}

} // namespace Interaction
