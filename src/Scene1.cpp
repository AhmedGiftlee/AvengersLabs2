// ====================================================================================
//  Scene1.cpp  —  SCENE 1: WAITING ROOM                        (Mostafa + Yousef)
//  [SCENE1] loads the 51 waiting-room parts + monitor + light switch
//  [INTERACT] configureInteractions = the 4 Scene 1 interactions: DOOR, PHONE, COMPUTER, FAN SWITCH
//  (how each one MOVES is in Animation.cpp, what each one DOES on E is in Interaction.cpp)
// ====================================================================================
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

bool parseFloat(const std::string& text, float& value)
{
    std::istringstream parser(text);
    parser >> value;
    return parser && parser.peek() == std::char_traits<char>::eof();
}

// ====================================================================================
//  [SCENE1] [MODEL] LOAD THE WAITING ROOM PARTS
//  Reads scene1_parts.tsv: one line = one part file + its position in the room.
// ====================================================================================
bool loadParts(LoadedScene& scene)
{
    const std::string assetDirectory =
        "assets/models/local_downloads/scene1_waiting_room/";
    std::ifstream manifest(assetDirectory + "scene1_parts.tsv");
    if (!manifest) {
        std::cerr << "Scene1: missing tracked split-object manifest at "
                  << assetDirectory << "scene1_parts.tsv\n"
                  << "Restore the Scene 1 model files from the repository.\n";
        return false;
    }

    std::string line;
    int lineNumber = 0;
    int floorModelIndex = -1;
    while (std::getline(manifest, line)) {
        ++lineNumber;
        if (line.empty() || line[0] == '#')
            continue;

        std::vector<std::string> fields;
        std::istringstream row(line);
        std::string field;
        while (std::getline(row, field, '\t'))
            fields.push_back(field);

        if (fields.size() != 5) {
            std::cerr << "Scene1: invalid manifest row " << lineNumber << '\n';
            return false;
        }

        glm::vec3 originalPosition;
        if (!parseFloat(fields[2], originalPosition.x) ||
            !parseFloat(fields[3], originalPosition.y) ||
            !parseFloat(fields[4], originalPosition.z)) {
            std::cerr << "Scene1: invalid center position on manifest row "
                      << lineNumber << '\n';
            return false;
        }

        const int modelIndex = static_cast<int>(scene.models.size());
        const std::string modelPath = assetDirectory + fields[1];
        scene.models.push_back(std::make_unique<Model>(modelPath));
        if (scene.models.back()->meshes.empty()) {
            std::cerr << "Scene1: failed to load part '" << fields[0]
                      << "' from " << modelPath << '\n';
            return false;
        }

        SceneObject object;
        object.id = fields[0];
        object.modelIndex = modelIndex;
        // El script by3mel center lel geometry, fa basePosition bet7ot el part fe makanaha.
        object.basePosition = originalPosition;
        object.baseScale = glm::vec3(1.0f);
        scene.info.objects.push_back(object);

        if (object.id == "floor_cube_010") {
            floorModelIndex = modelIndex;
        }
    }

    if (scene.info.objects.empty() || floorModelIndex < 0) {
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
void fixWallTopBandNormals(LoadedScene& scene)
{
    for (const SceneObject& object : scene.info.objects) {
        if (object.id != "wall_cube_008" || object.modelIndex < 0)
            continue;
        const glm::vec3 roomCenter = object.basePosition; // wall part is centred on the room
        int flipped = 0;
        for (Mesh& mesh : scene.models[object.modelIndex]->meshes) {
            std::vector<bool> flip(mesh.vertices.size(), false);
            for (size_t t = 0; t + 2 < mesh.indices.size(); t += 3) {
                const Vertex& a = mesh.vertices[mesh.indices[t]];
                const Vertex& b = mesh.vertices[mesh.indices[t + 1]];
                const Vertex& c = mesh.vertices[mesh.indices[t + 2]];
                const float minY = std::min(a.Position.y, std::min(b.Position.y, c.Position.y))
                                 + object.basePosition.y;
                const glm::vec3 normal = a.Normal + b.Normal + c.Normal;
                // Only vertical faces of the band right under the ceiling
                if (minY < 2.7f || std::fabs(normal.y) > 0.5f * glm::length(normal))
                    continue;
                // Hena bnshoof el face bybos le gowa el room wala le bara
                glm::vec3 toCenter = roomCenter - (object.basePosition + (a.Position + b.Position + c.Position) / 3.0f);
                toCenter.y = 0.0f;
                if (glm::dot(normal, toCenter) < 0.0f) {
                    flip[mesh.indices[t]] = flip[mesh.indices[t + 1]] = flip[mesh.indices[t + 2]] = true;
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

// ====================================================================================
//  [SCENE1] [PROPS] EXTRA PROPS: COMPUTER MONITOR + FAN LIGHT SWITCH
//  To move them: change the glm::vec3 position / yaw / scale in loadInteractionProps below.
// ====================================================================================
bool addPropModel(LoadedScene& scene, const std::string& id, const std::string& path,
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

bool loadInteractionProps(LoadedScene& scene)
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

// ====================================================================================
//  [SCENE1] LOAD ORDER: parts -> wall fix -> split fans/phone/door handle -> props -> interactions
// ====================================================================================
bool load(LoadedScene& out)
{
    // Expected: out is SceneSystem::scene1().
    if (!SceneSystem::initScene1(out))
        return false;
    if (!loadParts(out))
        return false;
    fixWallTopBandNormals(out);
    SceneSystem::loadPlayerModel(out);
    InteractiveProps::splitCeilingFans(out);
    InteractiveProps::splitPhoneHandset(out, InteractiveProps::PHONE_BASE_ID,
                                        InteractiveProps::PHONE_HANDSET_ID);
    InteractiveProps::moveDoorHandleToFreeEdge(out);
    if (!loadInteractionProps(out))
        return false;
    configureInteractions(out);
    return true;
}

// ====================================================================================
//  [SCENE1] [INTERACT] THE 4 SCENE 1 INTERACTIONS
//  Per object: interactionRange (distance), viewAngleThresholdDeg (angle), animation type,
//  animationDurationSec (speed), focusCamera (close-up camera position + target).
// ====================================================================================
void configureInteractions(LoadedScene& scene)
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
