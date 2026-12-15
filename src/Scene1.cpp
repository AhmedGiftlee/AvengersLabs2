#include "Scene1.h"
#include "InteractiveProps.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace Scene1 {

namespace {

bool parseFloat(const std::string& text, float& value)  // Parse a manifest coordinate before storing it in a GLM position.
{
    std::istringstream parser(text);
    parser >> value;
    return parser && parser.peek() == std::char_traits<char>::eof();
}

// [SCENE1] [MODEL] Loads the waiting room. Each line of scene1_parts.tsv is one part file plus
// the position where that part goes in the room.
bool loadParts(LoadedScene& scene)  // Create the objects whose IDs Lighting.cpp later searches for.
{
    const std::string assetDirectory =  // Locate the tracked waiting-room parts.
        "assets/models/local_downloads/scene1_waiting_room/";  // Resolve relative paths from the solution directory.
    std::ifstream manifest(assetDirectory + "scene1_parts.tsv");  // Open the file listing each part and its original centre.
    if (!manifest) {  // Stop before creating a partial room when the manifest is unavailable.
        std::cerr << "Scene1: missing tracked split-object manifest at "
                  << assetDirectory << "scene1_parts.tsv\n"
                  << "Restore the Scene 1 model files from the repository.\n";
        return false;
    }

    std::string line;  // Store one row of object information.
    int lineNumber = 0;  // Count rows to identify malformed entries.
    int floorModelIndex = -1;  // Remember whether a floor model was found.
    while (std::getline(manifest, line)) {  // Each data row represents one placed model.
        ++lineNumber;  // Count comments too so error locations match the source file.
        if (line.empty() || line[0] == '#')  // Ignore empty rows and comments.
            continue;  // Go directly to the next row.

        std::vector<std::string> fields;  // Collect the five expected columns.
        std::istringstream row(line);  // Read the row as a stream.
        std::string field;  // Store the current column here.
        while (std::getline(row, field, '\t'))  // Tabs separate the ID, filename and three coordinates.
            fields.push_back(field);  // Append the column while keeping its order.

        if (fields.size() != 5) {  // Check the expected column count before indexing the row.
            std::cerr << "Scene1: invalid manifest row " << lineNumber << '\n';
            return false;
        }

        glm::vec3 originalPosition;  // Reconstruct the placement of this exported part.
        if (!parseFloat(fields[2], originalPosition.x) ||  // Read the horizontal X centre.
            !parseFloat(fields[3], originalPosition.y) ||  // Read the vertical centre.
            !parseFloat(fields[4], originalPosition.z)) {  // Read depth and fail if any coordinate is invalid.
            std::cerr << "Scene1: invalid center position on manifest row "
                      << lineNumber << '\n';
            return false;
        }

        const int modelIndex = static_cast<int>(scene.models.size());  // Use the next geometry slot for this part.
        const std::string modelPath = assetDirectory + fields[1];  // Combine the folder and model filename.
        scene.models.push_back(std::make_unique<Model>(modelPath));  // Import the model directly into its owning list.
        if (scene.models.back()->meshes.empty()) {  // A part without surfaces cannot be drawn.
            std::cerr << "Scene1: failed to load part '" << fields[0]
                      << "' from " << modelPath << '\n';
            return false;
        }

        SceneObject object;  // Describe how this part should appear in the waiting room.
        object.id = fields[0];  // The exact manifest name links the window and lamp IDs to Lighting.cpp.
        object.modelIndex = modelIndex;  // Connect the placement to the imported geometry.
        // El script by3mel center lel geometry, fa basePosition bet7ot el part fe makanaha.
        object.basePosition = originalPosition;  // Use this centre as the starting point for fixture offsets.
        object.baseScale = glm::vec3(1.0f);  // Keep the exported size.
        scene.info.objects.push_back(object);  // Make the record visible to the lighting setup and draw loop.

        if (object.id == "floor_cube_010") {  // Recognise the floor by its stable manifest ID.
            floorModelIndex = modelIndex;  // Retain its slot for validation.
        }
    }

    if (scene.info.objects.empty() || floorModelIndex < 0) {  // Reject an empty room or one with no floor.
        std::cerr << "Scene1: manifest must contain room parts and Floor_Cube.010\n";
        return false;
    }
    return true;
}

// Yousef: extra imported props for the Scene 1 interactions (CC0, Grab3D).
// Yousef fix: in the source OBJ, the room-side faces of the wall's top band (y > 2.7)
// are inside-out (their normals point out of the room). On the east wall that made them
// catch the blue moonlight from the +X windows, showing a bright blue strip under the ceiling.
// Here every top-band wall face is turned to face the room centre, like the rest of the wall.
void fixWallTopBandNormals(LoadedScene& scene)  // Repair normal orientation so facing tests light the upper wall correctly.
{
    for (const SceneObject& object : scene.info.objects) {
        if (object.id != "wall_cube_008" || object.modelIndex < 0)
            continue;
        const glm::vec3 roomCenter = object.basePosition; // wall part is centred on the room
        int flipped = 0;
        for (Mesh& mesh : scene.models[object.modelIndex]->meshes) {
            std::vector<bool> flip(mesh.vertices.size(), false);
            for (size_t firstIndex = 0; firstIndex + 2 < mesh.indices.size(); firstIndex += 3) {
                const Vertex& vertexA = mesh.vertices[mesh.indices[firstIndex]];
                const Vertex& vertexB = mesh.vertices[mesh.indices[firstIndex + 1]];
                const Vertex& vertexC = mesh.vertices[mesh.indices[firstIndex + 2]];
                const float minY = std::min(vertexA.Position.y, std::min(vertexB.Position.y, vertexC.Position.y))
                                 + object.basePosition.y;
                const glm::vec3 normal = vertexA.Normal + vertexB.Normal + vertexC.Normal;
                // Only vertical faces of the band right under the ceiling
                if (minY < 2.7f || std::fabs(normal.y) > 0.5f * glm::length(normal))
                    continue;
                // Hena bnshoof el face bybos le gowa el room wala le bara
                glm::vec3 toCenter = roomCenter - (object.basePosition + (vertexA.Position + vertexB.Position + vertexC.Position) / 3.0f);
                toCenter.y = 0.0f;
                if (glm::dot(normal, toCenter) < 0.0f) {
                    flip[mesh.indices[firstIndex]] = flip[mesh.indices[firstIndex + 1]] = flip[mesh.indices[firstIndex + 2]] = true;
                    ++flipped;
                }
            }
            for (size_t i = 0; i < mesh.vertices.size(); ++i)
                if (flip[i])
                    mesh.vertices[i].Normal = -mesh.vertices[i].Normal;
            mesh.updateVertexData();
        }
        std::cout << "Scene1: turned " << flipped << " wall top-band faces to face the room\n";
    }
}

// [SCENE1] [PROPS] The two props we added for the interactions: the computer monitor and the fan
// light switch. To move one, change its position / yaw / scale in loadInteractionProps.
bool addPropModel(LoadedScene& scene, const std::string& id, const std::string& path,  // Add a separate interaction model alongside the manifest parts.
                  const glm::vec3& position, float yawDeg, float scale)
{
    std::unique_ptr<Model> model = std::make_unique<Model>(path);
    if (model->meshes.empty()) {
        std::cerr << "Scene1: failed to load prop '" << id << "' from " << path << '\n';
        return false;
    }

    SceneObject object;
    object.id = id;
    object.modelIndex = static_cast<int>(scene.models.size());
    object.basePosition = position;
    object.baseRotationDeg = glm::vec3(0.0f, yawDeg, 0.0f);
    object.baseScale = glm::vec3(scale);
    scene.models.push_back(std::move(model));
    scene.info.objects.push_back(object);
    return true;
}

bool loadInteractionProps(LoadedScene& scene)  // Load the additional waiting-room interaction assets.
{
    // Computer monitor on the reception counter, screen facing the receptionist chairs (-X).
    // Desk top is y = 0.508; scale 1.5 matches the room (doors are ~3 units tall).
    if (!addPropModel(scene, InteractiveProps::MONITOR_ID,
                      "assets/models/scene1/computer_monitor/computer-monitor.obj",
                      glm::vec3(-4.55f, 0.508f, -0.6f), -90.0f, 1.5f))
        return false;

    // Fan switch on the west wall (inner face x = -9.599), between the bench and the door.
    if (!addPropModel(scene, "fan_switch",
                      "assets/models/scene1/light_switch/light-switch.obj",
                      glm::vec3(-9.563f, 0.55f, 5.8f), 90.0f, 1.5f))
        return false;
    return true;
}

} // namespace

// [SCENE1] Loading order: room parts, then the wall fix, then splitting the fans / phone / door
// handle, then the extra props, and last the interaction settings.
bool load(LoadedScene& out)  // Assemble the waiting room before main configures its lights.
{
    // Expected: out is SceneSystem::scene1().
    if (!SceneSystem::initScene1(out))  // Start from the common defaults, including the warm point colour.
        return false;
    if (!loadParts(out))  // Register the fixtures and furniture from the manifest.
        return false;
    fixWallTopBandNormals(out);  // Correct the wall shading before drawing.
    SceneSystem::loadPlayerModel(out);  // Register the detective independently from room objects.
    InteractiveProps::splitCeilingFans(out);  // Give each ceiling fan its own pivot.
    InteractiveProps::splitPhoneHandset(out, InteractiveProps::PHONE_BASE_ID,  // Separate the handset so the base stays on the counter.
                                        InteractiveProps::PHONE_HANDSET_ID);  // Assign the ID used by the interaction settings.
    InteractiveProps::moveDoorHandleToFreeEdge(out);  // Make the handle follow the swinging side of the door.
    if (!loadInteractionProps(out))  // Require the extra interaction props to be available.
        return false;
    configureInteractions(out);  // Mark usable objects after all their IDs exist.
    return true;  // Return control to main for light setup.
}

// [SCENE1] [INTERACT] Settings for the 4 Scene 1 interactions. For each object we set how close
// the player must be (interactionRange), how directly he must face it (viewAngleThresholdDeg),
// which animation it plays, how long it takes, and where the close-up camera goes (focusCamera).
void configureInteractions(LoadedScene& scene)  // Set waiting-room interaction properties independently of lighting.
{
    // Yousef: the four Scene 1 interactions (door, phone, monitor, fan switch).
    glm::vec3 switchPosition(0.0f);
    int found = 0;
    for (SceneObject& object : scene.info.objects) {
        // [DOOR] range 3, slow creaky open + slam (Animation.cpp DoorCreak), hinge = pivotOffset
        if (object.id == "door_cube_013") {
            ++found;
            object.interactive = true;
            object.interactionRange = 3.0f;
            object.animationType = AnimationType::DoorCreak;
            object.interactName = "THE DOOR";
            object.animationDurationSec = 7.0f;
            // Hinge = room-side face (+X) at the door's +Z edge (local, door is 0.15 x 3.0 x 1.86)
            object.pivotOffset = glm::vec3(0.076f, 0.0f, 0.931f);
            // Camera close to the wall so the player body does not block the doorway
            object.focusCamera.position = glm::vec3(-8.0f, 1.7f, 4.3f);
            object.focusCamera.target = glm::vec3(-9.2f, 0.5f, 7.4f);
        } else if (object.id == InteractiveProps::PHONE_BASE_ID) {
            object.skipHorrorMotion = true; // stays still so the handset fits back on it
        // [PHONE] black handset: lift + dial; only from behind the desk (useFromSide)
        } else if (object.id == InteractiveProps::PHONE_HANDSET_ID) {
            // Only the black handset is picked up; the phone base stays on the desk.
            ++found;
            object.interactive = true;
            object.interactionRange = 2.5f;
            object.animationType = AnimationType::PhonePickup;
            object.interactName = "THE PHONE";
            object.animationDurationSec = 0.8f; // time to lift the handset
            object.holdUntilKeyPressed = true;
            // Only usable from behind the desk (receptionist side, -X)
            object.useFromSide = glm::vec3(-1.0f, 0.0f, 0.0f);
            // Camera on the receptionist side, so the handset is lifted toward the player
            object.focusCamera.position = object.basePosition + glm::vec3(-1.2f, 0.65f, -0.1f);
            object.focusCamera.target = object.basePosition + glm::vec3(-0.1f, 0.2f, -0.1f);
        // [COMPUTER] screen boots to the desktop (InteractiveProps.cpp drawMonitorScreen)
        } else if (object.id == InteractiveProps::MONITOR_ID) {
            ++found;
            object.interactive = true;
            object.interactionRange = 2.5f;
            object.animationType = AnimationType::MonitorPower;
            object.interactName = "THE COMPUTER";
            object.animationDurationSec = 3.0f; // off -> boot logo -> desktop
            object.holdUntilKeyPressed = true;
            // Only usable from behind the desk (where the screen faces)
            object.useFromSide = glm::vec3(-1.0f, 0.0f, 0.0f);
            // Screen center is ~0.43 above the base; camera sits 0.95 in front of it,
            // on the receptionist side (-X) because the screen faces the desk chairs.
            object.focusCamera.position = object.basePosition + glm::vec3(-1.0f, 0.45f, 0.0f);
            object.focusCamera.target = object.basePosition + glm::vec3(-0.05f, 0.43f, 0.0f);
        // [FAN] switch toggles the 4 ceiling fans (InteractiveProps.cpp updateFans)
        } else if (object.id == "fan_switch") {
            ++found;
            object.interactive = true;
            object.interactionRange = 2.0f;
            object.animationType = AnimationType::FanSwitch;
            object.interactName = "THE FAN SWITCH";
            object.animationDurationSec = 3.0f;
            switchPosition = object.basePosition;
        }
    }

    // El camera beta3t el switch tboss 3ala a2rab fan 3ashan el player yeshoof-ha btlef
    float nearestFanDist = 1e9f;
    glm::vec3 nearestFan(0.0f);
    for (const SceneObject& object : scene.info.objects) {
        if (object.id != InteractiveProps::FAN_PART_ID)
            continue;
        const float dist = glm::length(object.basePosition - switchPosition);
        if (dist < nearestFanDist) {
            nearestFanDist = dist;
            nearestFan = object.basePosition;
        }
    }
    for (SceneObject& object : scene.info.objects) {
        if (object.id == "fan_switch") {
            object.focusCamera.position = glm::vec3(-2.5f, 0.8f, 3.0f);
            object.focusCamera.target = nearestFan - glm::vec3(0.0f, 0.2f, 0.0f);
        }
    }

    if (found != 4)
        std::cerr << "Scene1: expected 4 interactive objects, configured " << found << '\n';
}

} // namespace Scene1
