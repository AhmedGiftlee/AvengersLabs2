#include "Animation.h"

#include <cmath>

#include <glm/gtc/matrix_transform.hpp>

namespace Animation {

namespace {
    const float PI = 3.14159265f;

    // Door / phone / switch sizes for the special Scene 1 interactions.
    // [ANIM] TUNING NUMBERS: how far / how high each object moves (change these first).
    const float DOOR_OPEN_DEG = 80.0f;
    const float PHONE_LIFT_HEIGHT = 0.3f;
    const float PHONE_TILT_DEG = 25.0f;
    const float PHONE_FACE_DEG = 105.0f;  // Scene 2 handset turns its cups toward the player
    const glm::vec3 SWITCH_GLOW(1.0f, 0.85f, 0.4f); // warm flash when pressed

    // Scene 2 sizes.
    const float PAPER_LIFT_HEIGHT = 0.45f;
    const float PAPER_TILT_DEG = -65.0f;   // negative = far edge up, so the paper faces you
    const float DRAWER_SLIDE = 0.38f;      // how far the drawer comes out

    // Smooth 0 -> 1 curve (slow start, slow end).
    float easeInOut(float progress)
    {
        return progress * progress * (3.0f - 2.0f * progress);
    }

    // Direction (XZ only) from the object toward its focus camera = toward the player.
    glm::vec3 towardCamera(const SceneObject& object)
    {
        glm::vec3 dir = object.focusCamera.position - object.basePosition;
        dir.y = 0.0f;
        const float len = glm::length(dir);
        return (len > 0.001f) ? dir / len : glm::vec3(1.0f, 0.0f, 0.0f);
    }

    // Pick-up motion shared by both phones and the paper: up, toward the camera, tilted.
    // tiltDeg > 0 lifts the near end (handset to the ear), < 0 lifts the far end (paper faces you).
    void liftTowardCamera(SceneObject& object, float progress, float height, float forward, float tiltDeg)
    {
        const float lift = easeInOut(progress);
        const glm::vec3 dir = towardCamera(object);
        object.animPositionOffset = dir * (forward * lift) + glm::vec3(0.0f, height * lift, 0.0f);
        // Tilt around the axis that is sideways to the player (X or Z part of the direction)
        object.animRotationOffsetDeg = glm::vec3(-tiltDeg * dir.z * lift, 0.0f, tiltDeg * dir.x * lift);
    }

    // Door angle for progress 0..1. Positive = more open.
    // Rattle (locked) -> slow creaky opening -> stays open -> SLAM -> shakes.
    // [DOOR] Door timeline: rattle -> slow creaky open -> stays open -> SLAM -> shake.
    float doorAngleDeg(float progress)
    {
        if (progress < 0.10f) {
            // El bab by-rattle shewaya ka2eno ma2fool
            const float phaseProgress = progress / 0.10f;
            return 3.0f * std::fabs(std::sin(phaseProgress * PI * 6.0f));
        }
        if (progress < 0.55f) {
            // Fat7a bate2a gedan ma3 "creak" so8ayar (stutter)
            const float phaseProgress = (progress - 0.10f) / 0.45f;
            const float stutter = 1.5f * std::sin(phaseProgress * PI * 9.0f) * (1.0f - phaseProgress);
            return DOOR_OPEN_DEG * easeInOut(phaseProgress) + stutter;
        }
        if (progress < 0.80f) {
            // El bab wa2ef maftoo7 w byet7arak shewaya lewa7do
            const float phaseProgress = (progress - 0.55f) / 0.25f;
            return DOOR_OPEN_DEG + 2.0f * std::sin(phaseProgress * PI * 2.0f);
        }
        if (progress < 0.86f) {
            // SLAM: by2fel fag2a (phaseProgress squared = byesra3 fel a5er)
            const float phaseProgress = (progress - 0.80f) / 0.06f;
            return DOOR_OPEN_DEG * (1.0f - phaseProgress * phaseProgress);
        }
        // Ba3d el slam el bab byetraza3 w yehda lehad ma yerga3 0
        const float phaseProgress = (progress - 0.86f) / 0.14f;
        return 2.5f * std::sin(phaseProgress * PI * 8.0f) * (1.0f - phaseProgress);
    }


    // Horror autonomous motion sizes (small so the room still looks realistic).
    const float HORROR_RATTLE = 0.02f;       // fast tiny shake on X
    const float HORROR_LIFT = 0.04f;         // slow float up on Y
    const float HORROR_SWAY_DEG = 6.0f;      // slow sway around Y
    const glm::vec3 HORROR_TINT(0.7f, 0.4f, 0.4f); // dark red
}

// [ANIM] This is where every interaction animation lives. While an animation plays, progress goes
// from 0 to 1, and each case below only changes the object's offsets (position, rotation, size,
// colour) and never its real position. That is why restoreObject can always put it back.
// Example: if you want the paper to also rotate, add a yaw to animRotationOffsetDeg.y in [PAPER].
void updateObjectAnimation(SceneObject& object, float elapsedSec, float durationSec)  // Translate action timing into temporary offsets that SceneSystem::drawObject reads.
{
    // Hena bn7seb progress men 0 le 1 (normalized time) 3ashan el animation te5las fe durationSec
    float progress = (durationSec > 0.0f) ? elapsedSec / durationSec : 1.0f;  // Convert elapsed time to a fraction and handle zero duration.
    if (progress < 0.0f) progress = 0.0f;  // Clamp the fraction to the starting pose.
    if (progress > 1.0f) progress = 1.0f;  // Do not animate beyond the end pose.

    // sin(PI * progress) btroo7 0 -> 1 -> 0, ya3ni el object yetla3 w yerga3 makano lewa7do
    const float curve = std::sin(PI * progress);  // Use a smooth pulse that peaks halfway through the action.

    // Bnekteb fel offsets bas — el base transform 3omro ma yet8ayar
    switch (object.animationType) {  // Read the behaviour assigned in the scene configuration.
    // [DOOR] turns around the hinge (pivotOffset) instead of the door centre
    case AnimationType::DoorCreak: {
        // Negative angle = el bab yetfete7 le gowa el room (+X)
        const float angle = -doorAngleDeg(progress);  // Get the door's current hinge angle.
        object.animRotationOffsetDeg = glm::vec3(0.0f, angle, 0.0f);  // Apply the turn around the upright axis.

        // Hena bn5aly el bab yelef 7awalen el hinge mesh 7awalen el center beta3o:
        // offset = pivot - rotate(pivot). Base rotation of the door is zero.
        const glm::vec3 pivot = object.pivotOffset * object.baseScale;  // Convert the local hinge offset to the scaled model dimensions.
        const glm::mat4 turn = glm::rotate(glm::mat4(1.0f), glm::radians(angle),  // Build the same rotation that will move the door.
                                           glm::vec3(0.0f, 1.0f, 0.0f));  // Use the vertical hinge axis.
        const glm::vec3 turnedPivot = glm::vec3(turn * glm::vec4(pivot, 0.0f));  // Rotate the offset as a direction with no translation.
        object.animPositionOffset = pivot - turnedPivot;  // Cancel the hinge displacement so the hinge stays fixed.
        break;
    }
    // [PHONE] Scene 1 handset: lift + tilt toward the camera
    case AnimationType::PhonePickup:
        // progress: 0 = el handset 3al phone, 1 = fel eed.
        // Bnerfa3o w ngebo na7yet el player w nmayelo zay ma 7ad masko.
        liftTowardCamera(object, progress, PHONE_LIFT_HEIGHT, 0.2f, PHONE_TILT_DEG);  // Move and tilt the reception handset during pickup.
        break;
    // [PHONE2] Scene 2 handset: first MOVE toward you, then ROTATE to face you
    case AnimationType::HauntedPhone: {
        // Scene 2 phone: translation el awel, ba3d keda rotation.
        // 1) awel 55%: el sama3a tetla3 w tegy na7yetak (mafeesh rotation)
        // 2) el ba2y: telef 7awalen nafsaha lehad ma wesh-ha (el sama3a) yeboslak
        // Lama el player ye2fel (progress byenzel) byelef el awel w ba3d keda yenzel.
        const float moveT = std::fmin(progress / 0.55f, 1.0f);  // Spend the first 55 percent lifting the green handset.
        const float turnT = std::fmax(0.0f, (progress - 0.55f) / 0.45f);  // Turn it during the remaining 45 percent.
        liftTowardCamera(object, moveT, PHONE_LIFT_HEIGHT, 0.2f, 0.0f);  // Lift without turning until the second phase.
        const glm::vec3 dir = towardCamera(object);  // Find which way the close-up camera faces the handset.
        const float turn = PHONE_FACE_DEG * easeInOut(turnT);  // Smooth the rotation as it approaches the player.
        // The ear/mouth cups point down on the cradle; turning around the axis sideways
        // to the player swings them up to face the camera.
        object.animRotationOffsetDeg = glm::vec3(-turn * dir.z, 0.0f, turn * dir.x);  // Tilt relative to the viewing direction.
        break;
    }
    // [PAPER] lift PAPER_LIFT_HEIGHT + forward 0.35 + tilt PAPER_TILT_DEG to face the camera
    case AnimationType::PaperPickup:
        // El wara2a tetla3 2odam el camera w tetmayel 3ashan el player ye2raha
        liftTowardCamera(object, progress, PAPER_LIFT_HEIGHT, 0.35f, PAPER_TILT_DEG);  // Move and tilt the sheet towards the close-up camera.
        break;
    // [CHAIR] one full turn around Y (change 360 for more / less)
    case AnimationType::ChairSpin: {
        // Lafa kamla (360) — el geometry centered fa el korsy byelef 7awalen nafso.
        // 360 = 0 fa mafeesh "jump" lama el animation tedrab reset.
        object.animRotationOffsetDeg = glm::vec3(0.0f, 360.0f * easeInOut(progress), 0.0f);  // Apply a full turn around the chair's centred Y axis.
        break;
    }
    // [DRAWER] slide DRAWER_SLIDE out of the desk, with a short stuck jerk first
    case AnimationType::DrawerOpen: {
        // El dorg byetla3 na7yet el player; awel 15% fe "zan2a" so8ayara (stuck drawer)
        float slide = easeInOut(progress);  // Smooth the drawer motion at its endpoints.
        if (progress < 0.15f)  // Give the first part a brief rattle.
            slide = 0.08f * std::fabs(std::sin(progress / 0.15f * PI * 3.0f));  // Use a small repeating displacement before sliding out.
        // Snap to the nearest axis so the drawer always slides straight out of the desk
        glm::vec3 out = towardCamera(object);  // Begin with a direction towards the close-up camera.
        out = (std::fabs(out.x) > std::fabs(out.z))  // Choose whichever horizontal axis is more closely aligned.
            ? glm::vec3(out.x > 0.0f ? 1.0f : -1.0f, 0.0f, 0.0f)  // Slide along X when it dominates.
            : glm::vec3(0.0f, 0.0f, out.z > 0.0f ? 1.0f : -1.0f);  // Otherwise follow the Z axis.
        object.animPositionOffset = out * (DRAWER_SLIDE * slide);  // Apply the travel distance to just the drawer.
        break;
    }
    // [FAN] switch glows; the fans spin in InteractiveProps.cpp updateFans
    case AnimationType::FanSwitch:
        // El switch nafso bynawar shewaya; el fan nafsaha btlef fel updateFans
        object.animColor = glm::mix(glm::vec3(1.0f), SWITCH_GLOW, curve);  // Blend the switch tint that Scene.cpp passes as objectTint.
        break;
    // [COMPUTER] nothing moves; the screen image changes in InteractiveProps.cpp drawMonitorScreen
    case AnimationType::MonitorPower:
        // El monitor mabyet7araksh — el screen hya elly bt-boot (InteractiveProps)
        break;
    case AnimationType::None:
    default:
        break;
    }
}

// [INTERACT] Reset: all offsets back to zero = object back to its initial state.
void restoreObject(SceneObject& object)  // Reset temporary animation values so the resting transform is visible again.
{
    object.animPositionOffset = glm::vec3(0.0f);
    object.animRotationOffsetDeg = glm::vec3(0.0f);
    object.animScaleOffset = glm::vec3(0.0f);
    object.animColor = glm::vec3(1.0f);
}

// [HORROR] When horror mode is on, every non-interactive object moves by itself: a small rattle,
// a slow float up and down, a sway, and a red tint. The sizes are the HORROR_ numbers at the top.
void updateHorrorAutonomous(SceneInfo& scene, float timeSec, bool horrorEnabled)  // Move eligible objects under the same horror flag used by the lights.
{
    for (size_t i = 0; i < scene.objects.size(); ++i) {  // Consider every object in the active room.
        SceneObject& object = scene.objects[i];  // Change the actual record read by drawObject.

        // Interactive objects bat7arak bel E bas — law 7araknaha hena hanbawaz el interaction animation
        if (object.interactive || object.skipHorrorMotion)  // Protect interactive targets and fixed pieces such as the bulb.
            continue;  // Leave those poses to their own code.

        // Law el horror mafeesh, rag3 el object le shaklo el asly
        if (!horrorEnabled) {  // The shared flag also controls the return to normal.
            restoreObject(object);  // Clear temporary tint and movement.
            continue;  // Avoid applying any new horror pose.
        }

        // Kol object leeh phase mo5talef 3ashan mayet7arakoosh kolohom ma3 ba3d
        const float phase = static_cast<float>(i) * 1.7f;  // Stagger the motion by object index so props move at different times.

        // Rattle sare3 so8ayar + float bate2 (abs 3ashan maydo5olsh fel ard)
        const float rattle = HORROR_RATTLE * std::sin(timeSec * 20.0f + phase);  // Oscillate sideways quickly.
        const float lift = HORROR_LIFT * std::fabs(std::sin(timeSec * 0.8f + phase));  // Use an absolute wave so the object only rises from rest.
        object.animPositionOffset = glm::vec3(rattle, lift, 0.0f);  // Apply the two displacements without changing the base position.

        // Sway bate2 7awalen Y
        object.animRotationOffsetDeg = glm::vec3(0.0f, HORROR_SWAY_DEG * std::sin(timeSec * 1.5f + phase), 0.0f);  // Sway gently about the vertical axis.

        // Tint dark red byenbed (pulse) ben 0 w 1
        const float pulse = 0.5f + 0.5f * std::sin(timeSec * 2.0f + phase);  // Convert the colour wave to a blend from zero to one.
        object.animColor = glm::mix(glm::vec3(1.0f), HORROR_TINT, pulse);  // The shader multiplies reflected light by this animated tint.
    }
}

} // namespace Animation
