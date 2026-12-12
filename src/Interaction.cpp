// ====================================================================================
//  Interaction.cpp  —  THE E KEY                                              (Yousef)
//  [INTERACT] can the player use an object (range + angle + side), start, update, reset, prompt
//  [911] phone digits + the 911 scare   [AUDIO] sound for each interaction
// ====================================================================================
#include "Interaction.h"
#include "Animation.h"
#include "CameraController.h"
#include "Player.h"
#include "InteractiveProps.h"
#include "Audio.h"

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
// [CAMERA] [INTERACT] Close-up camera for an object (default pose if the scene did not set one).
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
// ====================================================================================
//  [INTERACT] RESET AFTER AN INTERACTION
//  Object back to its start state, camera back to normal navigation, player back to where he stood.
// ====================================================================================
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

// Which object (scene * 1000 + index) showed the prompt last frame (-1 = none), for the chime.
int s_lastPromptKey = -1;

// With useFromSide set, the player must be at least this far on that side of the object.
const float USE_SIDE_MARGIN = 0.2f;

// How far behind the focus camera the player body waits during a close-up.
const float BODY_BEHIND_CAMERA = 0.9f;

// 911 scare timings (seconds). The call stage lasts as long as the 911 call sound
// (Audio::callLengthSec, 4 s if audio is off).
const float SCARE_MESSAGE_SEC = 3.5f;  // monitor message + violent shake
const float SCARE_HORROR_SEC = 5.0f;   // horror mode turns itself off after this

// El body beta3 el player kan bey2af odam el focus camera: ne2a3do wara el camera
// (bara el view). El caller by7afez 3ala el PlayerState w byerga3o ba3d keda.
// [PLAYER] [CAMERA] During a close-up the player body waits behind the camera so it never blocks the view.
void hideBodyBehindCamera(PlayerState& player, const FocusCameraPose& pose)
{
    glm::vec3 back = pose.position - pose.target;
    back.y = 0.0f;
    back = (glm::length(back) > 0.001f) ? glm::normalize(back) : -Player::forwardXZ(player);
    player.position = glm::vec3(pose.position.x, player.position.y, pose.position.z)
                    + back * BODY_BEHIND_CAMERA;
}

// Play one effect for each existing interactable action.
// [AUDIO] Sound for each interaction type (door creak, drawer slide, ...).
void playInteractionSound(AnimationType type)
{
    switch (type) {
    case AnimationType::DoorCreak: Audio::playDoorCreak(); break;
    case AnimationType::MonitorPower: Audio::playComputerTyping(); break;
    case AnimationType::FanSwitch: Audio::playFanSwitch(); break;
    case AnimationType::HauntedPhone: Audio::playScene2PhoneScream(); break;
    case AnimationType::DrawerOpen: Audio::playDrawerSlide(); break;
    case AnimationType::PaperPickup: Audio::playPaperRustle(); break;
    case AnimationType::ChairSpin: Audio::playChairRoll(); break;
    default: break;
    }
}

// Keep the Scene 2 ring within the phone object's configured interaction range.
void updateScene2PhoneRing(const AppState& app, const SceneInfo& scene)
{
    bool closeToPhone = false;
    if (app.activeScene == SceneId::Scene2 && scene.id == SceneId::Scene2 && !app.interaction.active) {
        for (const SceneObject& object : scene.objects) {
            if (object.id == InteractiveProps::PHONE2_HANDSET_ID) {
                glm::vec3 offset = object.basePosition - app.player.position;
                offset.y = 0.0f;
                closeToPhone = glm::length(offset) <= object.interactionRange;
                break;
            }
        }
    }
    Audio::updateScene2PhoneRing(closeToPhone);
}

} // namespace

namespace Interaction {

// ====================================================================================
//  [INTERACT] CAN THE PLAYER USE AN OBJECT?  distance <= interactionRange
//  + facing angle <= viewAngleThresholdDeg + (optional) standing on useFromSide. Nearest one wins.
//  Used by the E key AND by the prompt, so the prompt only shows when E will work.
// ====================================================================================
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

        // Side check: ba3d el objects (phone / computer el reception) mayenfa3sh
        // yet3amal ma3aha gher men wara el desk. dot(object->player, side) lazem > 0.2
        if (glm::length(object.useFromSide) > 0.001f) {
            const glm::vec3 side = glm::normalize(glm::vec3(object.useFromSide.x, 0.0f, object.useFromSide.z));
            if (glm::dot(-toObject, side) < USE_SIDE_MARGIN)
                continue; // el player wa2ef odam el desk
        }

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

// ====================================================================================
//  [INTERACT] E PRESSED: start an interaction (or put back a held phone / paper / drawer)
//  Saves the camera + player, moves the camera to the object close-up, plays the sound.
// ====================================================================================
void tryStart(AppState& app, SceneInfo& scene)
{
    // Wa2t el 911 call / el message, E ma7sabsh (mayenfa3sh ye2fel el phone)
    if (isScareRunning(app))
        return;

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
    playInteractionSound(object.animationType);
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

    // savedPlayer byerga3 el player makano bel zabt lama el interaction te5las.
    hideBodyBehindCamera(app.player, pose);
}

// ====================================================================================
//  [INTERACT] [ANIM] EVERY FRAME: advance the animation
//  Normal objects play once then reset. holdUntilKeyPressed objects stop at the end until E again.
// ====================================================================================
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

// ====================================================================================
//  [UI] [INTERACT] "PRESS E TO INTERACT WITH ..." PROMPT + soft glow on that object
// ====================================================================================
void updatePrompt(AppState& app, SceneInfo& scene, float timeSec)
{
    updateScene2PhoneRing(app, scene);
    app.interaction.prompt.clear();
    if (isScareRunning(app))
        return;

    // Wa2t el interaction el animation hya elly bet7aded el lon — mane-lmesh 7aga
    if (app.interaction.active)
        return;

    // Nerga3 kol el interactive objects le lonhom el 3ady, ba3d keda nenawar el target bas
    for (SceneObject& object : scene.objects)
        if (object.interactive)
            object.animColor = glm::vec3(1.0f);

    // Nafs el test beta3 E (distance + angle) 3ashan el prompt yetla3 bas lama E hatshta3'al
    const int index = findNearestEligible(scene, app.player);
    if (index < 0) {
        s_lastPromptKey = -1;
        return;
    }

    // Chime mara wa7da lama object gdeed ye2bal E (mesh kol frame)
    const int promptKey = static_cast<int>(scene.id) * 1000 + index;
    if (promptKey != s_lastPromptKey)
        Audio::playInteractChime();
    s_lastPromptKey = promptKey;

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

// ====================================================================================
//  [911] [PHONE] SCENE 1 PHONE KEYPAD: 0-9 dial, Backspace delete, Enter call
//  Enter on 911 starts the scare; any other number shows "PHONE IS BLOCKED NOW".
// ====================================================================================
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

    // Law el phone mesh f eed el player (aw byet2fel), el arqam malhash lazma hena.
    // Wa2t el 911 call kaman el keyboard mat2samsh.
    if (!isPhoneOpen(app) || app.interaction.releasing || isScareRunning(app))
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
        // Kol rakam leeh beep (DTMF tone zay el telefon el 7a2y2y)
        Audio::playDigit(d);
    }

    if (backspacePressed && !phone.phoneDigits.empty()) {
        phone.phoneDigits.pop_back();
        phone.phoneCallBlocked = false;
    }

    // Enter = call. 911 bybda2 el scare; ay rakam tany el phone blocked (horror touch)
    if (enterPressed && !phone.phoneDigits.empty()) {
        if (phone.phoneDigits == "911" && app.scare.stage == 0) {
            app.scare.stage = 1;
            app.scare.timer = 0.0f;
            // Ring + "Nine one one, what's your emergency?" — the scare waits for it to finish
            Audio::play911Call();
        } else {
            phone.phoneCallBlocked = true;
        }
    }
}

bool isScareRunning(const AppState& app)
{
    return app.scare.stage == 1 || app.scare.stage == 2;
}

// ====================================================================================
//  [911] [HORROR] THE 911 SCARE  (timings: SCARE_MESSAGE_SEC / SCARE_HORROR_SEC at the top)
//  stage 1 call sound -> stage 2 monitor "YOU SHOULDN'T HAVE DONE THAT" + shake + scream
//  -> stage 3 horror mode for 5 s -> back to normal.
// ====================================================================================
void updateScare(AppState& app, SceneInfo& scene1, float deltaTime)
{
    ScareState& scare = app.scare;
    if (scare.stage == 0)
        return;
    scare.timer += deltaTime;

    int monitorIndex = -1;
    for (int i = 0; i < static_cast<int>(scene1.objects.size()); ++i)
        if (scene1.objects[i].id == InteractiveProps::MONITOR_ID)
            monitorIndex = i;

    // Law el player 8ayar el scene fe nos el call / el message, ne-lghy el scare
    if (isScareRunning(app) && app.activeScene != SceneId::Scene1) {
        if (scare.stage == 2 && monitorIndex >= 0)
            Animation::restoreObject(scene1.objects[monitorIndex]);
        scare.stage = 0;
        return;
    }

    if (scare.stage == 1) {
        // Stage 1: "CALLING..." — el phone fel eed lehad ma el sound ye5las
        if (scare.timer < Audio::callLengthSec())
            return;
        if (app.interaction.active)
            finishInteraction(app, scene1); // el phone yet2fel lewa7do
        if (monitorIndex < 0) {
            scare.stage = 0;
            return;
        }
        // El camera troo7 lel computer elly gambak, w el body yestakhabba wara el camera
        const FocusCameraPose pose = focusPoseFor(scene1.objects[monitorIndex]);
        CameraController::requestOverride(pose);
        scare.savedPlayer = app.player;
        hideBodyBehindCamera(app.player, pose);
        // El scream ma3 "YOU SHOULDN'T HAVE DONE THAT"
        Audio::playScream();
        scare.stage = 2;
        scare.timer = 0.0f;
        return;
    }

    if (scare.stage == 2) {
        // Stage 2: el monitor byetraza3 gamed (violent shake) w 3aleh el message
        SceneObject& monitor = scene1.objects[monitorIndex];
        const float t = scare.timer;
        monitor.animPositionOffset = glm::vec3(0.03f * std::sin(t * 53.0f),
                                               0.02f * std::sin(t * 71.0f + 1.0f),
                                               0.03f * std::cos(t * 61.0f));
        monitor.animRotationOffsetDeg = glm::vec3(3.0f * std::sin(t * 67.0f),
                                                  4.0f * std::sin(t * 43.0f),
                                                  5.0f * std::cos(t * 59.0f));
        if (scare.timer < SCARE_MESSAGE_SEC)
            return;

        Animation::restoreObject(monitor);
        CameraController::releaseOverride();
        app.player = scare.savedPlayer;

        // Ba3d ma el player shaf el message: horror mode yeshta3'al le wa2t mo7added
        scare.horrorBefore = app.horrorEnabled;
        app.horrorEnabled = true;
        scare.stage = 3;
        scare.timer = 0.0f;
        return;
    }

    // Stage 3: horror for SCARE_HORROR_SEC, then back to how it was before the scare
    if (scare.timer >= SCARE_HORROR_SEC) {
        app.horrorEnabled = scare.horrorBefore;
        scare.stage = 0;
        scare.timer = 0.0f;
    }
}

} // namespace Interaction
