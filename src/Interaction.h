// [INTERACT] [911] E key logic — see Interaction.cpp.
#ifndef AVENGERS_INTERACTION_H
#define AVENGERS_INTERACTION_H

#include "Common.h"

struct GLFWwindow;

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

    // Call once per frame: finds the object E would use (same range + facing test as
    // tryStart), sets app.interaction.prompt and makes that object glow softly.
    void updatePrompt(AppState& app, SceneInfo& scene, float timeSec);

    // True while the phone is picked up: number keys dial instead of switching scenes.
    bool isPhoneOpen(const AppState& app);

    // Call once per frame. 0-9 add a digit, Backspace deletes, Enter calls.
    // Calling 911 starts the scare event instead of "PHONE IS BLOCKED NOW".
    void processPhoneKeys(GLFWwindow* window, AppState& app);

    // Call once per frame with Scene 1: runs the 911 scare
    // (4 s call -> monitor message + shake -> 5 s horror mode -> back to normal).
    void updateScare(AppState& app, SceneInfo& scene1, float deltaTime);

    // True while the call or the monitor message is playing (E and prompts are paused).
    bool isScareRunning(const AppState& app);
}

#endif
