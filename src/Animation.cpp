// ====================================================================================
//  Animation.cpp  —  HOW EACH OBJECT MOVES                                     (Yousef)
//  [ANIM] one case per animation type, t = 0..1 progress. Only offsets change; the base
//  transform never changes, so restoreObject puts everything back.   [HORROR] objects moving alone
// ====================================================================================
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
    float easeInOut(float k)
    {
        return k * k * (3.0f - 2.0f * k);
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
    void liftTowardCamera(SceneObject& object, float t, float height, float forward, float tiltDeg)
    {
        const float lift = easeInOut(t);
        const glm::vec3 dir = towardCamera(object);
        object.animPositionOffset = dir * (forward * lift) + glm::vec3(0.0f, height * lift, 0.0f);
        // Tilt around the axis that is sideways to the player (X or Z part of the direction)
        object.animRotationOffsetDeg = glm::vec3(-tiltDeg * dir.z * lift, 0.0f, tiltDeg * dir.x * lift);
    }

    // Door angle over normalized time t (0..1). Positive = more open.
    // Rattle (locked) -> slow creaky opening -> stays open -> SLAM -> shakes.
    // [DOOR] Door timeline: rattle -> slow creaky open -> stays open -> SLAM -> shake.
    float doorAngleDeg(float t)
    {
        if (t < 0.10f) {
            // El bab by-rattle shewaya ka2eno ma2fool
            const float k = t / 0.10f;
            return 3.0f * std::fabs(std::sin(k * PI * 6.0f));
        }
        if (t < 0.55f) {
            // Fat7a bate2a gedan ma3 "creak" so8ayar (stutter)
            const float k = (t - 0.10f) / 0.45f;
            const float stutter = 1.5f * std::sin(k * PI * 9.0f) * (1.0f - k);
            return DOOR_OPEN_DEG * easeInOut(k) + stutter;
        }
        if (t < 0.80f) {
            // El bab wa2ef maftoo7 w byet7arak shewaya lewa7do
            const float k = (t - 0.55f) / 0.25f;
            return DOOR_OPEN_DEG + 2.0f * std::sin(k * PI * 2.0f);
        }
        if (t < 0.86f) {
            // SLAM: by2fel fag2a (k*k = byesra3 fel a5er)
            const float k = (t - 0.80f) / 0.06f;
            return DOOR_OPEN_DEG * (1.0f - k * k);
        }
        // Ba3d el slam el bab byetraza3 w yehda lehad ma yerga3 0
        const float k = (t - 0.86f) / 0.14f;
        return 2.5f * std::sin(k * PI * 8.0f) * (1.0f - k);
    }


    // Horror autonomous motion sizes (small so the room still looks realistic).
    const float HORROR_RATTLE = 0.02f;       // fast tiny shake on X
    const float HORROR_LIFT = 0.04f;         // slow float up on Y
    const float HORROR_SWAY_DEG = 6.0f;      // slow sway around Y
    const glm::vec3 HORROR_TINT(0.7f, 0.4f, 0.4f); // dark red
}

// ====================================================================================
//  [ANIM] MAIN SWITCH: one case per AnimationType
//  position offset = animPositionOffset, rotation = animRotationOffsetDeg, size = animScaleOffset,
//  colour = animColor. Example: to ALSO ROTATE the paper, add a yaw to animRotationOffsetDeg.y in [PAPER].
// ====================================================================================
void updateObjectAnimation(SceneObject& object, float elapsedSec, float durationSec)
{
    // Hena bn7seb t men 0 le 1 (normalized time) 3ashan el animation te5las fe durationSec
    float t = (durationSec > 0.0f) ? elapsedSec / durationSec : 1.0f;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;

    // sin(PI * t) btroo7 0 -> 1 -> 0, ya3ni el object yetla3 w yerga3 makano lewa7do
    const float curve = std::sin(PI * t);

    // Bnekteb fel offsets bas — el base transform 3omro ma yet8ayar
    switch (object.animationType) {
    // [DOOR] turns around the hinge (pivotOffset) instead of the door centre
    case AnimationType::DoorCreak: {
        // Negative angle = el bab yetfete7 le gowa el room (+X)
        const float angle = -doorAngleDeg(t);
        object.animRotationOffsetDeg = glm::vec3(0.0f, angle, 0.0f);

        // Hena bn5aly el bab yelef 7awalen el hinge mesh 7awalen el center beta3o:
        // offset = pivot - rotate(pivot). Base rotation of the door is zero.
        const glm::vec3 pivot = object.pivotOffset * object.baseScale;
        const glm::mat4 turn = glm::rotate(glm::mat4(1.0f), glm::radians(angle),
                                           glm::vec3(0.0f, 1.0f, 0.0f));
        const glm::vec3 turnedPivot = glm::vec3(turn * glm::vec4(pivot, 0.0f));
        object.animPositionOffset = pivot - turnedPivot;
        break;
    }
    // [PHONE] Scene 1 handset: lift + tilt toward the camera
    case AnimationType::PhonePickup:
        // t = progress: 0 = el handset 3al phone, 1 = fel eed.
        // Bnerfa3o w ngebo na7yet el player w nmayelo zay ma 7ad masko.
        liftTowardCamera(object, t, PHONE_LIFT_HEIGHT, 0.2f, PHONE_TILT_DEG);
        break;
    // [PHONE2] Scene 2 handset: first MOVE toward you, then ROTATE to face you
    case AnimationType::HauntedPhone: {
        // Scene 2 phone: translation el awel, ba3d keda rotation.
        // 1) awel 55%: el sama3a tetla3 w tegy na7yetak (mafeesh rotation)
        // 2) el ba2y: telef 7awalen nafsaha lehad ma wesh-ha (el sama3a) yeboslak
        // Lama el player ye2fel (progress byenzel) byelef el awel w ba3d keda yenzel.
        const float moveT = std::fmin(t / 0.55f, 1.0f);
        const float turnT = std::fmax(0.0f, (t - 0.55f) / 0.45f);
        liftTowardCamera(object, moveT, PHONE_LIFT_HEIGHT, 0.2f, 0.0f);
        const glm::vec3 dir = towardCamera(object);
        const float turn = PHONE_FACE_DEG * easeInOut(turnT);
        // The ear/mouth cups point down on the cradle; turning around the axis sideways
        // to the player swings them up to face the camera.
        object.animRotationOffsetDeg = glm::vec3(-turn * dir.z, 0.0f, turn * dir.x);
        break;
    }
    // [PAPER] lift PAPER_LIFT_HEIGHT + forward 0.35 + tilt PAPER_TILT_DEG to face the camera
    case AnimationType::PaperPickup:
        // El wara2a tetla3 2odam el camera w tetmayel 3ashan el player ye2raha
        liftTowardCamera(object, t, PAPER_LIFT_HEIGHT, 0.35f, PAPER_TILT_DEG);
        break;
    // [CHAIR] one full turn around Y (change 360 for more / less)
    case AnimationType::ChairSpin: {
        // Lafa kamla (360) — el geometry centered fa el korsy byelef 7awalen nafso.
        // 360 = 0 fa mafeesh "jump" lama el animation tedrab reset.
        object.animRotationOffsetDeg = glm::vec3(0.0f, 360.0f * easeInOut(t), 0.0f);
        break;
    }
    // [DRAWER] slide DRAWER_SLIDE out of the desk, with a short stuck jerk first
    case AnimationType::DrawerOpen: {
        // El dorg byetla3 na7yet el player; awel 15% fe "zan2a" so8ayara (stuck drawer)
        float slide = easeInOut(t);
        if (t < 0.15f)
            slide = 0.08f * std::fabs(std::sin(t / 0.15f * PI * 3.0f));
        // Snap to the nearest axis so the drawer always slides straight out of the desk
        glm::vec3 out = towardCamera(object);
        out = (std::fabs(out.x) > std::fabs(out.z))
            ? glm::vec3(out.x > 0.0f ? 1.0f : -1.0f, 0.0f, 0.0f)
            : glm::vec3(0.0f, 0.0f, out.z > 0.0f ? 1.0f : -1.0f);
        object.animPositionOffset = out * (DRAWER_SLIDE * slide);
        break;
    }
    // [FAN] switch glows; the fans spin in InteractiveProps.cpp updateFans
    case AnimationType::FanSwitch:
        // El switch nafso bynawar shewaya; el fan nafsaha btlef fel updateFans
        object.animColor = glm::mix(glm::vec3(1.0f), SWITCH_GLOW, curve);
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
void restoreObject(SceneObject& object)
{
    object.animPositionOffset = glm::vec3(0.0f);
    object.animRotationOffsetDeg = glm::vec3(0.0f);
    object.animScaleOffset = glm::vec3(0.0f);
    object.animColor = glm::vec3(1.0f);
}

// ====================================================================================
//  [HORROR] OBJECTS ANIMATE ON THEIR OWN while horror mode is on (rattle, float, sway, red tint)
//  Sizes: HORROR_RATTLE / HORROR_LIFT / HORROR_SWAY_DEG / HORROR_TINT at the top of this file.
// ====================================================================================
void updateHorrorAutonomous(SceneInfo& scene, float timeSec, bool horrorEnabled)
{
    for (size_t i = 0; i < scene.objects.size(); ++i) {
        SceneObject& object = scene.objects[i];

        // Interactive objects bat7arak bel E bas — law 7araknaha hena hanbawaz el interaction animation
        if (object.interactive || object.skipHorrorMotion)
            continue;

        // Law el horror mafeesh, rag3 el object le shaklo el asly
        if (!horrorEnabled) {
            restoreObject(object);
            continue;
        }

        // Kol object leeh phase mo5talef 3ashan mayet7arakoosh kolohom ma3 ba3d
        const float phase = static_cast<float>(i) * 1.7f;

        // Rattle sare3 so8ayar + float bate2 (abs 3ashan maydo5olsh fel ard)
        const float rattle = HORROR_RATTLE * std::sin(timeSec * 20.0f + phase);
        const float lift = HORROR_LIFT * std::fabs(std::sin(timeSec * 0.8f + phase));
        object.animPositionOffset = glm::vec3(rattle, lift, 0.0f);

        // Sway bate2 7awalen Y
        object.animRotationOffsetDeg = glm::vec3(0.0f, HORROR_SWAY_DEG * std::sin(timeSec * 1.5f + phase), 0.0f);

        // Tint dark red byenbed (pulse) ben 0 w 1
        const float pulse = 0.5f + 0.5f * std::sin(timeSec * 2.0f + phase);
        object.animColor = glm::mix(glm::vec3(1.0f), HORROR_TINT, pulse);
    }
}

} // namespace Animation
