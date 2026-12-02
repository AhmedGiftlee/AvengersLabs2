#ifndef AVENGERS_INTERACTION_H
#define AVENGERS_INTERACTION_H

#include "Common.h"

// Yousef owns Interaction.* — proposed interface.
namespace Interaction {
    // Uses logical player position/forward, not the overhead camera eye.
    // Returns object index or -1.
    int findNearestEligible(const SceneInfo& scene, const PlayerState& player);

    void tryStart(AppState& app, SceneInfo& scene);
    void update(AppState& app, SceneInfo& scene, float deltaTime);

    // Cancel + restore object + release camera override.
    void cancel(AppState& app, SceneInfo& scene);

    bool isActive(const AppState& app);
}

#endif
