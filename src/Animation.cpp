#include "Animation.h"

#include <cmath>

#include <glm/gtc/matrix_transform.hpp>

namespace Animation {

namespace {
    const float PI = 3.14159265f;

    // Door / phone / switch sizes for the special Scene 1 interactions.
    const float DOOR_OPEN_DEG = 80.0f;
    const float PHONE_LIFT_HEIGHT = 0.3f;
    const float PHONE_TILT_DEG = 25.0f;
    const glm::vec3 SWITCH_GLOW(1.0f, 0.85f, 0.4f); // warm flash when pressed

    // Smooth 0 -> 1 curve (slow start, slow end).
    float easeInOut(float k)
    {
        return k * k * (3.0f - 2.0f * k);
    }

    // Door angle over normalized time t (0..1). Positive = more open.
    // Rattle (locked) -> slow creaky opening -> stays open -> SLAM -> shakes.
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

    // Default interaction effect sizes (simple fixed values for all objects).
    const float TRANSLATE_HEIGHT = 0.5f;     // world units up
    const float ROTATE_ANGLE_DEG = 90.0f;    // around Y (zay el bab)
    const float SCALE_GROW = 0.3f;           // +30% of base scale
    const glm::vec3 INTERACT_COLOR(1.0f, 0.2f, 0.2f); // red pulse

    // Horror autonomous motion sizes (small so the room still looks realistic).
    const float HORROR_RATTLE = 0.02f;       // fast tiny shake on X
    const float HORROR_LIFT = 0.04f;         // slow float up on Y
    const float HORROR_SWAY_DEG = 6.0f;      // slow sway around Y
    const glm::vec3 HORROR_TINT(0.7f, 0.4f, 0.4f); // dark red
}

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
    case AnimationType::Translate:
        object.animPositionOffset = glm::vec3(0.0f, TRANSLATE_HEIGHT * curve, 0.0f);
        break;
    case AnimationType::Rotate:
        object.animRotationOffsetDeg = glm::vec3(0.0f, ROTATE_ANGLE_DEG * curve, 0.0f);
        break;
    case AnimationType::Scale:
        // Proportional lel base scale 3ashan el objects el soghayara matkbarsh awi
        object.animScaleOffset = object.baseScale * (SCALE_GROW * curve);
        break;
    case AnimationType::Color:
        // mix ben white (no tint) w red 7asab el curve
        object.animColor = glm::mix(glm::vec3(1.0f), INTERACT_COLOR, curve);
        break;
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
    case AnimationType::PhonePickup: {
        // t = progress: 0 = el handset 3al phone, 1 = fel eed.
        // Bnerfa3o w ngebo na7yet el player (+X) w nmayelo zay ma 7ad masko.
        const float lift = easeInOut(t);
        object.animPositionOffset = glm::vec3(0.2f * lift, PHONE_LIFT_HEIGHT * lift, 0.0f);
        object.animRotationOffsetDeg = glm::vec3(0.0f, 0.0f, PHONE_TILT_DEG * lift);
        break;
    }
    case AnimationType::FanSwitch:
        // El switch nafso bynawar shewaya; el fan nafsaha btlef fel updateFans
        object.animColor = glm::mix(glm::vec3(1.0f), SWITCH_GLOW, curve);
        break;
    case AnimationType::MonitorPower:
        // El monitor mabyet7araksh — el screen hya elly bt-boot (InteractiveProps)
        break;
    case AnimationType::None:
    default:
        break;
    }
}

void restoreObject(SceneObject& object)
{
    object.animPositionOffset = glm::vec3(0.0f);
    object.animRotationOffsetDeg = glm::vec3(0.0f);
    object.animScaleOffset = glm::vec3(0.0f);
    object.animColor = glm::vec3(1.0f);
}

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
