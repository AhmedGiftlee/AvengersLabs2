#ifndef AVENGERS_COMMON_H 
#define AVENGERS_COMMON_H  

#include <glm/glm.hpp>  // Use GLM vectors for positions, directions and RGB colours.
#include <string>  
#include <vector>  

enum class SceneId {  // Use named choices so the loader, input and renderer agree on the selected room.
    Scene1 = 1,  
    Scene2 = 2  
};

enum class CameraViewMode {  // CameraController builds a different view for each choice.
    Top,  // F1 looks down through the roof.
    Front,  // F2 looks through the front wall.
    Side,  // F3 looks through the side wall.
    PerspectiveFirstPerson,  // Place the eye on the player and hide the body.
    PerspectiveThirdPerson  // Follow the player from behind and show the detective.
};

// One value per interaction animation. The switch in Animation.cpp updateObjectAnimation has a case for each. Interaction selects an action here and Animation computes its pose.
enum class AnimationType { 
    None,
    DoorCreak,
    PhonePickup,
    MonitorPower,
    FanSwitch,
    HauntedPhone,  
    PaperPickup,   
    ChairSpin,     
    DrawerOpen     
};

struct SceneBounds {  // Player movement is limited to a rectangle on the horizontal XZ plane.
    float minX = -10.0f;
    float maxX = 10.0f;  
    float minZ = -10.0f; 
    float maxZ = 10.0f;  
};

struct FocusCameraPose {  // The interaction specifies both ends of the camera's sight line.
    glm::vec3 position{0.0f};  // Where to put the eye during a close-up.
    glm::vec3 target{0.0f};  // The point the eye should face.
};

struct SceneObject {  // Separate a placed object from the geometry it uses.
    std::string id;  
    int modelIndex = -1; 

    glm::vec3 basePosition{0.0f};  // Resting world location before any animation.
    glm::vec3 baseRotationDeg{0.0f}; // Resting orientation in degrees, converted to radians when drawn.
    glm::vec3 baseScale{1.0f};  // One on every axis keeps the imported dimensions.

    glm::vec3 animPositionOffset{0.0f};  
    glm::vec3 animRotationOffsetDeg{0.0f};  
    glm::vec3 animScaleOffset{0.0f};  
    // Identity (1,1,1) preserves texture colors. Interaction color anim writes here temporarily.
    glm::vec3 animColor{1.0f, 1.0f, 1.0f};  // White multiplies each texture channel by one in lighting.frag.

    bool interactive = false;  
    float interactionRange = 2.5f;  // Maximum horizontal distance for interaction.
    float viewAngleThresholdDeg = 45.0f; // max angle between forward and object direction
    FocusCameraPose focusCamera{};  
    AnimationType animationType = AnimationType::None; 
    float animationDurationSec = 2.0f;  // Time used to convert elapsed seconds to progress.
    glm::vec3 pivotOffset{0.0f};  // Move the centre of rotation to a hinge when needed.
    
    bool holdUntilKeyPressed = false;  // A held object waits at the end of its movement for another E press.
    float spinAngleDeg = 0.0f;  // Store the running fan angle separately from temporary rotation.
    bool skipHorrorMotion = false;  // Keep attached pieces aligned when other objects shake.
    std::string interactName;  // UI uses this label when the object is in reach.
    // Side the player must stand on to use this object (XZ direction from the object).
    // Zero = any side. Example: reception phone/computer = (-1,0,0) = behind the desk.
    glm::vec3 useFromSide{0.0f};  // A nonzero vector restricts which side the player can approach from.
};

struct DirLightData {  // Parallel rays use one direction everywhere in the room.
    glm::vec3 direction{-0.2f, -1.0f, -0.3f};  // says which way the light rays travel.
    glm::vec3 ambient{0.05f};  // gives surfaces some general background light, even when they face away from the light.
    glm::vec3 diffuse{0.4f};  // is the main light on a surface, strongest when the surface faces the light.
    glm::vec3 specular{0.5f};  // controls the strength of shiny highlights on objects.
};

struct PointLightData {  // A point source has a location and shines in every direction so direction variable.
    glm::vec3 position{0.0f, 2.0f, 0.0f};  
    float constant = 1.0f;  
    float linear = 0.09f;  
    float quadratic = 0.032f;  
    glm::vec3 ambient{0.05f};  
    glm::vec3 diffuse{0.8f};  
    glm::vec3 specular{1.0f};  
};

struct SpotLightData { 
    glm::vec3 position{0.0f};  // is where the lamp is. Moving it changes where the beam starts.
    glm::vec3 direction{0.0f, 0.0f, -1.0f};  
    float cutOffDeg = 12.5f;  // sets the beam’s inner angle, where it shines at full strength.
    float outerCutOffDeg = 17.5f;  // sets the wider edge of the beam. Between the inner and outer angles, the light fades gradually. Outside the outer edge, the spotlight adds no light.
    //brightness = 1 / (constant + linear × distance + quadratic × distance²), control how the beam fades with distance.
    float constant = 1.0f;  
    float linear = 0.09f;  
    float quadratic = 0.032f;  
    glm::vec3 ambient{0.0f};   
    glm::vec3 diffuse{1.0f};  
    glm::vec3 specular{1.0f};  
};
struct SceneLighting {
    DirLightData directional{};  // Window or vent light.
    PointLightData point{};  // Reception lens or cabinet bulb.
    SpotLightData spot{};  // Central lamp or hanging tube.
};

//Everything about one room: objects, spawn point, walk bounds, lights.
struct SceneInfo {  
    SceneId id = SceneId::Scene1;  
    std::vector<SceneObject> objects;  // The renderer visits these records in draw order.
    glm::vec3 playerSpawn{0.0f, 0.0f, 3.0f};  // Input resets the player here on entry.
    SceneBounds bounds{};  // Outer walking limits are separate from furniture collision.
    SceneLighting lights{};  // Keep the original colours here so H can be reversed.
};

// Player position / facing and moveSpeed 
struct PlayerState {  
    glm::vec3 position{0.0f, 0.0f, 7.0f}; 
    float yawDeg = -90.0f;   // degrees; default faces -Z
    float pitchDeg = 0.0f;   // degrees, is how much the player looks up or down. 0 means straight ahead.
    float eyeHeight = 1.6f;  // Raise the first-person camera above the feet.(y coord)
    float moveSpeed = 3.0f;  
};

// What the E interaction is doing right now (which object, progress, phone digits, prompt).
struct InteractionState { 
    bool active = false;  // True while a close-up owns control.
    int objectIndex = -1;  // Index into objects, distinct from the model slot.
    float elapsedSec = 0.0f;  // Time spent advancing this action.
    CameraViewMode savedView = CameraViewMode::PerspectiveThirdPerson;  // Remember the view to restore.
    PlayerState savedPlayer{};  // Preserve the body pose across the action.

    AnimationType activeType = AnimationType::None; // type of the object being used | Select the current animation branch.
    float progress = 0.0f;   // 0 = object at rest, 1 = fully open / finished 
    bool holding = false;    // hold objects reached progress 1 and wait for E .
    bool releasing = false;  // Move a held object back towards rest.

    // Phone dialing (only used while activeType == PhonePickup)
    std::string phoneDigits;  // The waiting-room phone collects the typed number here.
    bool phoneCallBlocked = false;  

    std::string prompt;  // "PRESS E TO INTERACT WITH ..." for the object E would use right now ("" = none).
};


// Scene 1 911 scare progress (stage + timer).
struct ScareState {  
    int stage = 0;            // 0 = none, 1 = calling, 2 = monitor message, 3 = timed horror 
    float timer = 0.0f;       // seconds spent in the current stage | Measure time in the current phase.
    bool horrorBefore = false; // Remember whether H was already enabled.
    PlayerState savedPlayer{}; // player body hides behind the camera during the message so restore the body after the scripted camera ends.
};

// Y-up world. Player moves primarily on XZ. Default forward is -Z.
struct AppState {  
    SceneId activeScene = SceneId::Scene1; 
    PlayerState player{};  // Movement writes this and camera code reads it.
    CameraViewMode cameraView = CameraViewMode::PerspectiveThirdPerson;  // Determines the view built for this frame.
    CameraViewMode previousPerspective =  // Remember which perspective to return to after a fixed view.
        CameraViewMode::PerspectiveThirdPerson;  // Begin with the follow camera as the perspective to restore.
    bool horrorEnabled = false;  // Camera, lighting and object effects read the same H state.
    float deltaTime = 0.0f;  // Seconds since the previous picture.
    InteractionState interaction{};  // saved state.
    bool fanOn = false; // Let fan rotation continue after the switch action ends.
    ScareState scare{}; 
};

#endif  
