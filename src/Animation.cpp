#include "Animation.h"

#include <cmath>

namespace Animation {

namespace {
    const float PI = 3.14159265f;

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
        if (object.interactive)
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
