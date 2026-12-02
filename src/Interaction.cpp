#include "Interaction.h"
#include "CameraController.h"

namespace Interaction {

int findNearestEligible(const SceneInfo& /*scene*/, const PlayerState& /*player*/)
{
    // Yousef: distance + viewing-angle (dot product) checks go here.
    return -1;
}

void tryStart(AppState& /*app*/, SceneInfo& /*scene*/)
{
    // Yousef: save camera mode, request focus override, begin animation.
}

void update(AppState& /*app*/, SceneInfo& /*scene*/, float /*deltaTime*/)
{
    // Yousef: advance animation with deltaTime, then restore object + camera.
}

void cancel(AppState& app, SceneInfo& /*scene*/)
{
    // Law el player 8ayar el scene mid-interaction, cancel w restore.
    if (!app.interaction.active) return;
    app.interaction.active = false;
    app.interaction.objectIndex = -1;
    app.interaction.elapsedSec = 0.0f;
    CameraController::releaseOverride();
}

bool isActive(const AppState& app)
{
    return app.interaction.active;
}

} // namespace Interaction
