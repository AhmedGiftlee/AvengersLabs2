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
// [INTERACT] Runs when an interaction ends: the object goes back to how it started, the camera
// goes back to normal navigation and the player goes back to the spot he was standing on.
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
void playInteractionSound(AnimationType type)  // Dispatch a sound using the same action type as the animation.
{
    switch (type) {  // Pick the audio helper matching this interaction.
    case AnimationType::DoorCreak: Audio::playDoorCreak(); break;  // Play the door movement cue.
    case AnimationType::MonitorPower: Audio::playComputerTyping(); break;  // Use typing for the computer interaction.
    case AnimationType::FanSwitch: Audio::playFanSwitch(); break;  // Play a switch click when toggling the fans.
    case AnimationType::HauntedPhone: Audio::playScene2PhoneScream(); break;  // Play the scream on picking up the doctor's phone.
    case AnimationType::DrawerOpen: Audio::playDrawerSlide(); break;  // Match the sound to the sliding drawer.
    case AnimationType::PaperPickup: Audio::playPaperRustle(); break;  // Play paper handling while the note lifts.
    case AnimationType::ChairSpin: Audio::playChairRoll(); break;  // Play rolling wheels for the chair.
    default: break;  // Leave actions without a mapped cue silent.
    }
}

// Keep the Scene 2 ring within the phone object's configured interaction range.
void updateScene2PhoneRing(const AppState& app, const SceneInfo& scene)  // Keep ringing tied to the green phone's actual interaction range.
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

// [INTERACT] Can the player use an object? He must be within interactionRange, facing it within
// viewAngleThresholdDeg, and (for the reception phone/computer) on the useFromSide side.
// If more than one object passes, the nearest one wins. The E key and the prompt both use this,
// so the prompt only appears when pressing E will actually work.
int findNearestEligible(const SceneInfo& scene, const PlayerState& player)  // Choose the nearest object that passes all the interaction tests.
{
    const glm::vec3 forward = Player::forwardXZ(player);  // Work in the horizontal plane so looking up does not change reach.
    int bestIndex = -1;  // A negative result means no eligible object.
    float bestDist = 0.0f;  // Keep the distance to the best match so far.

    for (int i = 0; i < static_cast<int>(scene.objects.size()); ++i) {  // Scan the placed objects in the active room.
        const SceneObject& object = scene.objects[i];  // Read each record without copying its settings.
        if (!object.interactive)  // Only consider objects enabled by scene setup.
            continue;  // Skip static scenery.

        // Hena bn7seb el distance ben el player wel object (3ala el XZ bas)
        glm::vec3 toObject = object.basePosition - player.position;  // Build an arrow from the player's feet to the object.
        toObject.y = 0.0f;  // Ignore height for the reach test.
        const float dist = glm::length(toObject);  // Measure walking-plane distance.

        // Law el player b3eed, el interaction mesh hat7sal
        if (dist > object.interactionRange)  // Compare with the object's individual range.
            continue;  // Reject objects too far away to use.

        // Side check: ba3d el objects (phone / computer el reception) mayenfa3sh
        // yet3amal ma3aha gher men wara el desk. dot(object->player, side) lazem > 0.2
        if (glm::length(object.useFromSide) > 0.001f) {  // Some props must be approached from one side.
            const glm::vec3 side = glm::normalize(glm::vec3(object.useFromSide.x, 0.0f, object.useFromSide.z));  // Normalise the allowed horizontal approach direction.
            if (glm::dot(-toObject, side) < USE_SIDE_MARGIN)  // Project the object-to-player arrow onto that direction.
                continue; // el player wa2ef odam el desk | Reject the wrong side of a counter.
        }

        // Angle check bel dot product: dot(forward, dir) = cos(angle).
        // cos akbar = angle as8ar. Law el player wa2ef 3al object nafso (dist ~ 0) nesma7.
        if (dist > 0.001f) {  // Avoid dividing by zero when standing on the object.
            const float cosAngle = glm::dot(forward, toObject / dist);  // Measure how closely the player faces the target.
            const float minCos = std::cos(glm::radians(object.viewAngleThresholdDeg));  // Convert the allowed angle to the matching cosine threshold.
            if (cosAngle < minCos)  // A lower cosine means the player is looking too far away.
                continue; // el player bybos b3eed 3an el object | Move to the next candidate.
        }

        // Ne5tar el a2rab men el eligible objects
        if (bestIndex == -1 || dist < bestDist) {  // Keep the first valid result or replace it with a closer one.
            bestIndex = i;  // Store an object index rather than its geometry slot.
            bestDist = dist;  // Remember this distance for subsequent comparisons.
        }
    }
    return bestIndex;  // Return the selected object slot or the negative sentinel.
}

// [INTERACT] E was pressed: start the nearest usable interaction, or put back a phone / paper /
// drawer that is being held. We save the camera and player, move the camera to the close-up
// and play the object's sound.
void tryStart(AppState& app, SceneInfo& scene)  // Start the nearest action or release an object being held.
{
    // Wa2t el 911 call / el message, E ma7sabsh (mayenfa3sh ye2fel el phone)
    if (isScareRunning(app))  // Prevent another action during the scripted sequence.
        return;

    if (app.interaction.active) {  // Check whether an action already owns the camera.
        // Phone/monitor: law el object maftoo7 w mestanny, E tany beyrag3o (hang up / turn off)
        if (app.interaction.holding) {  // A second E press can release a held item.
            app.interaction.holding = false;  // Leave the waiting phase.
            app.interaction.releasing = true;  // Let update play the movement backwards.
        }
        // Ay interaction tanya sh3'ala: el E ma7sabsh
        return;  // Avoid starting a second interaction on the same press.
    }

    const int index = findNearestEligible(scene, app.player);  // Find the closest object satisfying both angle and range.
    if (index < 0)  // A negative index means the player cannot interact here.
        return; // mafeesh object eligible -> no-op

    SceneObject& object = scene.objects[index];  // Use the original placed record so animation changes appear on screen.

    // Bn7afez 3ala el camera mode abl el interaction
    app.interaction.savedView = app.cameraView;  // Save the current camera mode for the return trip.
    app.interaction.savedPlayer = app.player;  // Preserve the player's position and orientation.

    app.interaction.active = true;  // Mark the close-up as active.
    app.interaction.objectIndex = index;  // Remember which record will receive animation updates.
    app.interaction.elapsedSec = 0.0f;  // Start its timer at zero.
    app.interaction.activeType = object.animationType;  // Remember the chosen behaviour across frames.
    playInteractionSound(object.animationType);  // Dispatch the matching sound once on entry.
    app.interaction.progress = 0.0f;  // Start at the rest pose.
    app.interaction.holding = false;  // Wait until fully extended before holding.
    app.interaction.releasing = false;  // The initial movement goes forwards.

    // El switch by8ayar 7alet el fans mn awel ma yedos (on <-> off)
    if (object.animationType == AnimationType::FanSwitch)  // Only the fan switch controls continuous rotation.
        app.fanOn = !app.fanOn;  // Toggle the persistent running state separately from the button animation.

    // Nebda2 men state nedeef (law kan feeh horror offsets aw 7aga)
    Animation::restoreObject(object);  // Start with the object's temporary offsets cleared.

    // El camera troo7 lel focus pose — override mo2aqat, mesh beyghayar PlayerState
    const FocusCameraPose pose = focusPoseFor(object);  // Read the camera pose assigned in the scene setup.
    CameraController::requestOverride(pose);  // The next buildFrame uses this override and lighting follows its eye.

    // savedPlayer byerga3 el player makano bel zabt lama el interaction te5las.
    hideBodyBehindCamera(app.player, pose);  // Keep the detective from blocking the close-up.
}

// [INTERACT] [ANIM] Every frame we move the animation forward. Normal objects play once and then
// reset; holdUntilKeyPressed objects (phone, paper, drawer, monitor) stop at the end until E again.
void update(AppState& app, SceneInfo& scene, float deltaTime)  // Advance the current action using elapsed seconds.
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

void cancel(AppState& app, SceneInfo& scene)  // End the old room's action before switching scenes.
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

// [UI] [INTERACT] Decides the "PRESS E TO INTERACT WITH ..." text and makes that object glow softly.
void updatePrompt(AppState& app, SceneInfo& scene, float timeSec)  // Keep the displayed E prompt consistent with object selection.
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

// [911] [PHONE] The Scene 1 phone keypad: 0-9 type a digit, Backspace deletes, Enter calls.
// Calling 911 starts the scare; any other number just shows "PHONE IS BLOCKED NOW".
void processPhoneKeys(GLFWwindow* window, AppState& app)
{
    // Bn-update el edge state kol frame 7atta law el phone ma2fool,
    // 3ashan zorar mados abl ma nerfa3 el phone mayet7esebsh.
    bool digitPressed[10] = {};
    for (int digit = 0; digit < 10; ++digit) {
        const bool down = glfwGetKey(window, GLFW_KEY_0 + digit) == GLFW_PRESS
                       || glfwGetKey(window, GLFW_KEY_KP_0 + digit) == GLFW_PRESS;
        digitPressed[digit] = keyEdge(down, s_digitWasDown[digit]);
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
    for (int digit = 0; digit < 10; ++digit) {
        if (!digitPressed[digit])
            continue;
        // Ba3d "blocked" ay rakam gdeed bybda2 number gdeed
        if (phone.phoneCallBlocked) {
            phone.phoneDigits.clear();
            phone.phoneCallBlocked = false;
        }
        if (phone.phoneDigits.size() < MAX_PHONE_DIGITS)
            phone.phoneDigits += static_cast<char>('0' + digit);
        // Kol rakam leeh beep (DTMF tone zay el telefon el 7a2y2y)
        Audio::playDigit(digit);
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

// [911] [HORROR] The 911 scare in three stages: first the call sound plays, then the camera looks
// at the monitor which shakes and shows "YOU SHOULDN'T HAVE DONE THAT" with a scream, and then
// horror mode turns on for 5 seconds before everything goes back to normal.
// The timings are SCARE_MESSAGE_SEC and SCARE_HORROR_SEC at the top of this file.
void updateScare(AppState& app, SceneInfo& scene1, float deltaTime)  // The scripted phone scare can also change the shared lighting flag.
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
        const float time = scare.timer;
        monitor.animPositionOffset = glm::vec3(0.03f * std::sin(time * 53.0f),
                                               0.02f * std::sin(time * 71.0f + 1.0f),
                                               0.03f * std::cos(time * 61.0f));
        monitor.animRotationOffsetDeg = glm::vec3(3.0f * std::sin(time * 67.0f),
                                                  4.0f * std::sin(time * 43.0f),
                                                  5.0f * std::cos(time * 59.0f));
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
