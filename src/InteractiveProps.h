#ifndef AVENGERS_INTERACTIVE_PROPS_H
#define AVENGERS_INTERACTIVE_PROPS_H

#include "Common.h"
#include "Scene.h"
#include "shader.h"

// Yousef owns InteractiveProps.* — extra pieces for the Scene 1 interactions
// that are more than a transform offset: ceiling fans and the monitor screen.
namespace InteractiveProps {
    // Ids used by Scene1 when it configures the interactive objects.
    extern const char* const FAN_PART_ID;
    extern const char* const MONITOR_ID;
    extern const char* const PHONE_BASE_ID;
    extern const char* const PHONE_HANDSET_ID;
    extern const char* const DOOR_ID;

    // The waiting-room OBJ stores four ceiling fans as ONE part. This splits it
    // into four objects (same id) so each fan spins around its own hub.
    void splitCeilingFans(LoadedScene& scene);

    // Takes the black handset out of the reception phone part into its own object
    // (PHONE_HANDSET_ID) so it can be picked up while the phone base stays on the desk.
    void splitPhoneHandset(LoadedScene& scene);

    // The source door has its handle on the hinge edge. This mirrors the handle mesh
    // to the free edge (local -Z) so the door opens from the handle side.
    void moveDoorHandleToFreeEdge(LoadedScene& scene);

    // Spins every fan part while fanOn is true (speeds up / slows down smoothly).
    void updateFans(SceneInfo& scene, bool fanOn, float deltaTime);

    // Creates the monitor screen quad + generated screen images. Call after GL init.
    bool initScreen();
    void shutdownScreen();

    // Draws the monitor screen (black / booting / desktop). The shader must be the
    // unlit model shader with view + projection already set.
    void drawMonitorScreen(Shader& shader, const SceneInfo& scene, const AppState& app);
}

#endif
