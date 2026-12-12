// [PROPS] Special interaction props — see InteractiveProps.cpp.
#ifndef AVENGERS_INTERACTIVE_PROPS_H
#define AVENGERS_INTERACTIVE_PROPS_H

#include "Common.h"
#include "Scene.h"
#include "shader.h"

#include <string>
#include <vector>

// Yousef owns InteractiveProps.* — extra pieces for the Scene 1 interactions
// that are more than a transform offset: ceiling fans and the monitor screen.
namespace InteractiveProps {
    // Ids used by Scene1 when it configures the interactive objects.
    extern const char* const FAN_PART_ID;
    extern const char* const MONITOR_ID;
    extern const char* const PHONE_BASE_ID;
    extern const char* const PHONE_HANDSET_ID;
    extern const char* const DOOR_ID;
    // Scene 2
    extern const char* const PHONE2_BASE_ID;
    extern const char* const PHONE2_HANDSET_ID;
    extern const char* const CART_ID;
    extern const char* const PAPER_ID;
    extern const char* const DESK_ID;
    extern const char* const DRAWER_ID;
    extern const char* const CHAIR_ID;

    // The waiting-room OBJ stores four ceiling fans as ONE part. This splits it
    // into four objects (same id) so each fan spins around its own hub.
    void splitCeilingFans(LoadedScene& scene);

    // Takes the handset out of a phone part (baseId) into its own object (handsetId)
    // so it can be picked up while the phone base stays on the desk.
    bool splitPhoneHandset(LoadedScene& scene, const std::string& baseId, const std::string& handsetId);

    // The source door has its handle on the hinge edge. This mirrors the handle mesh
    // to the free edge (local -Z) so the door opens from the handle side.
    void moveDoorHandleToFreeEdge(LoadedScene& scene);

    // Scene 2: splits the green phone handset and the cart's top paper out of the room,
    // and builds the desk's top drawer with bloody tools inside. Returns how many of the
    // 4 Scene 2 interactive objects (phone, paper, drawer, chair) are ready.
    int prepareScene2Props(LoadedScene& scene);

    // Scene 2 green phone keeps vibrating (ringing) until the player picks it up.
    void updateRingingPhone(SceneInfo& scene, const AppState& app, float timeSec);

    // Text written on the cart paper (drawn onto the paper's own texture, with blood stains).
    const std::vector<std::string>& doctorNoteLines();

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
