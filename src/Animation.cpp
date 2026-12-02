#include "Animation.h"

namespace Animation {

void updateObjectAnimation(SceneObject& /*object*/, float /*elapsedSec*/, float /*durationSec*/)
{
    // Yousef implements translate / rotate / scale / color variants.
}

void restoreObject(SceneObject& object)
{
    object.animPositionOffset = glm::vec3(0.0f);
    object.animRotationOffsetDeg = glm::vec3(0.0f);
    object.animScaleOffset = glm::vec3(0.0f);
    object.animColor = glm::vec3(1.0f);
}

void updateHorrorAutonomous(SceneInfo& /*scene*/, float /*timeSec*/, bool /*horrorEnabled*/)
{
    // Yousef: slow autonomous motion that must not permanently alter base transforms.
}

} // namespace Animation
