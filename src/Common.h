// ====================================================================================
//  Common.h  —  SHARED DATA TYPES used by every file
//  [STATE] AppState = the whole game state. [ANIM] AnimationType = list of object animations.
//  [INTERACT] SceneObject = one drawable object + its interaction settings (range, angle, camera).
//  [LIGHT] DirLightData / PointLightData / SpotLightData = light values sent to the shader.
// ====================================================================================
#ifndef AVENGERS_COMMON_H
#define AVENGERS_COMMON_H

#include <glm/glm.hpp>
#include <string>
#include <vector>

// Shared enums and POD types used across modules.
// These are proposed foundation contracts — see docs/INTERFACES.md.

enum class SceneId {
    Scene1 = 1,
    Scene2 = 2
};

enum class CameraViewMode {
    Top,
    Front,
    Side,
    PerspectiveFirstPerson,
    PerspectiveThirdPerson
};

// [ANIM] One value per interaction animation. The switch in Animation.cpp updateObjectAnimation has a case for each.
enum class AnimationType {
    None,
    // Yousef: special Scene 1 interactions (see Animation.cpp / Interaction.cpp)
    DoorCreak,     // slow scary hinge opening, then slams shut
    PhonePickup,   // lift the phone and dial numbers until E is pressed again
    MonitorPower,  // monitor screen boots to a desktop until E is pressed again
    FanSwitch,     // wall switch that toggles the ceiling fans
    // Yousef: Scene 2 interactions
    HauntedPhone,  // ringing phone; lift the handset, "HELP ME PLEASE" until E again
    PaperPickup,   // lift a paper toward the camera and read the notes until E again
    ChairSpin,     // office chair turns one full circle
    DrawerOpen     // drawer slides open (bloody tools inside) until E again
};

struct SceneBounds {
    float minX = -10.0f;
    float maxX = 10.0f;
    float minZ = -10.0f;
    float maxZ = 10.0f;
};

struct FocusCameraPose {
    glm::vec3 position{0.0f};
    glm::vec3 target{0.0f};
};

// Base transform stays stable; animation offsets are temporary.
// [INTERACT] [MODEL] One object in a scene: its model, transform, animation offsets and interaction settings.
struct SceneObject {
    std::string id;
    int modelIndex = -1; // index into the scene's model list (stable while scene loaded)

    glm::vec3 basePosition{0.0f};
    glm::vec3 baseRotationDeg{0.0f}; // degrees, XYZ Euler for student clarity
    glm::vec3 baseScale{1.0f};

    glm::vec3 animPositionOffset{0.0f};
    glm::vec3 animRotationOffsetDeg{0.0f};
    glm::vec3 animScaleOffset{0.0f};
    // Per-object color tint. Shader uniform name: objectTint.
    // Identity (1,1,1) preserves texture colors. Interaction color anim writes here temporarily.
    glm::vec3 animColor{1.0f, 1.0f, 1.0f};

    bool interactive = false;
    float interactionRange = 2.5f;
    float viewAngleThresholdDeg = 45.0f; // max angle between forward and object direction
    FocusCameraPose focusCamera{};
    AnimationType animationType = AnimationType::None;
    float animationDurationSec = 2.0f;

    // Local point the object turns around (door hinge). Zero = turn around the center.
    glm::vec3 pivotOffset{0.0f};
    // true = the object stays open (phone, monitor) until the player presses E again.
    bool holdUntilKeyPressed = false;
    // Continuous spin around Y (ceiling fans). Kept apart from animRotationOffsetDeg
    // so interaction/horror resets never stop a running fan.
    float spinAngleDeg = 0.0f;
    // true = horror mode does not shake this object (phone base, so the handset still fits).
    bool skipHorrorMotion = false;
    // Name shown in "PRESS E TO INTERACT WITH ..." (uppercase, e.g. "THE DOOR").
    std::string interactName;
    // Side the player must stand on to use this object (XZ direction from the object).
    // Zero = any side. Example: reception phone/computer = (-1,0,0) = behind the desk.
    glm::vec3 useFromSide{0.0f};
};

struct DirLightData {
    glm::vec3 direction{-0.2f, -1.0f, -0.3f};
    glm::vec3 ambient{0.05f};
    glm::vec3 diffuse{0.4f};
    glm::vec3 specular{0.5f};
};

struct PointLightData {
    glm::vec3 position{0.0f, 2.0f, 0.0f};
    float constant = 1.0f;
    float linear = 0.09f;
    float quadratic = 0.032f;
    glm::vec3 ambient{0.05f};
    glm::vec3 diffuse{0.8f};
    glm::vec3 specular{1.0f};
};

struct SpotLightData {
    glm::vec3 position{0.0f};
    glm::vec3 direction{0.0f, 0.0f, -1.0f};
    float cutOffDeg = 12.5f;
    float outerCutOffDeg = 17.5f;
    float constant = 1.0f;
    float linear = 0.09f;
    float quadratic = 0.032f;
    glm::vec3 ambient{0.0f};
    glm::vec3 diffuse{1.0f};
    glm::vec3 specular{1.0f};
};

// [LIGHT] The 3 lights of a scene (directional + point + spot).
struct SceneLighting {
    DirLightData directional{};
    PointLightData point{};
    SpotLightData spot{};
};

// [SCENE1] [SCENE2] Everything about one room: objects, spawn point, walk bounds, lights.
struct SceneInfo {
    SceneId id = SceneId::Scene1;
    std::vector<SceneObject> objects;
    glm::vec3 playerSpawn{0.0f, 0.0f, 3.0f};
    SceneBounds bounds{};
    SceneLighting lights{};
};

// [MOVE] [PLAYER] Player position / facing. moveSpeed = walking speed (units per second).
struct PlayerState {
    glm::vec3 position{0.0f, 0.0f, 7.0f}; // matches smoke-test spawn distance
    float yawDeg = -90.0f;   // degrees; default faces -Z
    float pitchDeg = 0.0f;   // degrees
    float eyeHeight = 1.6f;
    float moveSpeed = 3.0f;
};

// [INTERACT] What the E interaction is doing right now (which object, progress, phone digits, prompt).
struct InteractionState {
    bool active = false;
    int objectIndex = -1;
    float elapsedSec = 0.0f;
    CameraViewMode savedView = CameraViewMode::PerspectiveThirdPerson;
    PlayerState savedPlayer{};

    AnimationType activeType = AnimationType::None; // type of the object being used
    float progress = 0.0f;   // 0 = object at rest, 1 = fully open / finished
    bool holding = false;    // hold objects reached progress 1 and wait for E
    bool releasing = false;  // hold objects playing backwards after the second E

    // Phone dialing (only used while activeType == PhonePickup)
    std::string phoneDigits;
    bool phoneCallBlocked = false;

    // "PRESS E TO INTERACT WITH ..." for the object E would use right now ("" = none).
    std::string prompt;
};

// Scene 1 "call 911" scare (Yousef): calling -> monitor message -> timed horror.
// [911] Scene 1 911 scare progress (stage + timer).
struct ScareState {
    int stage = 0;            // 0 = none, 1 = calling, 2 = monitor message, 3 = timed horror
    float timer = 0.0f;       // seconds spent in the current stage
    bool horrorBefore = false; // horror flag to restore when the timed horror ends
    PlayerState savedPlayer{}; // player body hides behind the camera during the message
};

// Y-up world. Player moves primarily on XZ. Default forward is -Z.
// [STATE] Whole game state, one instance (g_app in main.cpp).
struct AppState {
    SceneId activeScene = SceneId::Scene1;
    PlayerState player{};
    CameraViewMode cameraView = CameraViewMode::PerspectiveThirdPerson;
    CameraViewMode previousPerspective =
        CameraViewMode::PerspectiveThirdPerson;
    bool horrorEnabled = false;
    float deltaTime = 0.0f;
    InteractionState interaction{};
    bool fanOn = false; // Scene 1 ceiling fans, toggled by the wall switch
    ScareState scare{}; // Scene 1 911 call event
};

#endif
