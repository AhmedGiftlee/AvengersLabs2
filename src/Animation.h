// [ANIM] [HORROR] Object animations — see Animation.cpp.
#ifndef AVENGERS_ANIMATION_H
#define AVENGERS_ANIMATION_H

#include "Common.h"

// Yousef owns Animation.* — proposed interface.
namespace Animation {
    // Apply temporary offsets from base transform. Never permanently edit base*.
    void updateObjectAnimation(SceneObject& object, float elapsedSec, float durationSec);

    // Hena bn3mel reset lel object ba3d el animation
    void restoreObject(SceneObject& object);

    // Autonomous horror motion while horrorEnabled is true.
    void updateHorrorAutonomous(SceneInfo& scene, float timeSec, bool horrorEnabled);
}

#endif
