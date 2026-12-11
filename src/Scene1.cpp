#include "Scene1.h"
#include "InteractiveProps.h"

#include <fstream>
#include <iostream>
#include <limits>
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

bool loadParts(LoadedScene& scene)
{
    const std::string assetDirectory =
        "assets/local_downloads/scene1_waiting_room/";
    std::ifstream manifest(assetDirectory + "scene1_parts.tsv");
    if (!manifest) {
        std::cerr << "Scene1: missing split-object manifest at "
                  << assetDirectory << "scene1_parts.tsv\n"
                  << "Run scripts\\split_obj_objects.py with the supplied waiting-room OBJ.\n";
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
            scene.info.groundModelIndex = modelIndex;
            scene.info.groundPosition = originalPosition;
        }
    }

    if (scene.info.objects.empty() || floorModelIndex < 0) {
        std::cerr << "Scene1: manifest must contain room parts and Floor_Cube.010\n";
        return false;
    }
    return true;
}

// Yousef: extra imported props for the Scene 1 interactions (CC0, Grab3D).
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

void loadPlayerModel(LoadedScene& scene)
{
    const std::string modelPath =
        "assets/local_downloads/player_detective/Detective.fbx";
    std::ifstream modelFile(modelPath, std::ios::binary);
    if (!modelFile) {
        std::cerr << "Scene1: Detective player asset not found; using player proxy.\n";
        return;
    }

    std::unique_ptr<Model> playerModel = std::make_unique<Model>(modelPath);
    if (playerModel->meshes.empty()) {
        std::cerr << "Scene1: Detective player model failed to load; using player proxy.\n";
        return;
    }

    glm::vec3 minimum(std::numeric_limits<float>::max());
    glm::vec3 maximum(std::numeric_limits<float>::lowest());
    for (const Mesh& mesh : playerModel->meshes) {
        for (const Vertex& vertex : mesh.vertices) {
            minimum = glm::min(minimum, vertex.Position);
            maximum = glm::max(maximum, vertex.Position);
        }
    }

    const float modelHeight = maximum.y - minimum.y;
    if (modelHeight <= 0.0001f) {
        std::cerr << "Scene1: Detective player model has invalid height; using player proxy.\n";
        return;
    }

    const float scale = 1.8f / modelHeight;
    const glm::vec3 modelCenter(
        (minimum.x + maximum.x) * 0.5f,
        minimum.y,
        (minimum.z + maximum.z) * 0.5f);
    for (Mesh& mesh : playerModel->meshes) {
        for (Vertex& vertex : mesh.vertices) {
            const glm::vec3 centeredPosition = vertex.Position - modelCenter;
            const glm::vec3 centeredNormal = vertex.Normal;
            // Hena bn3aks etgah el model 3ashan yebos nafs etgah el player.
            vertex.Position = glm::vec3(
                -centeredPosition.x, centeredPosition.y, -centeredPosition.z) * scale;
            vertex.Normal = glm::vec3(
                -centeredNormal.x, centeredNormal.y, -centeredNormal.z);
        }
        mesh.updateVertexData();
    }

    scene.playerModelIndex = static_cast<int>(scene.models.size());
    scene.models.push_back(std::move(playerModel));
    std::cout << "Scene1: loaded Detective as a static player model; "
                 "sitting/walking animations are not included.\n";
}

} // namespace

bool load(LoadedScene& out)
{
    // Expected: out is SceneSystem::scene1().
    if (!SceneSystem::initScene1(out))
        return false;
    if (!loadParts(out))
        return false;
    loadPlayerModel(out);
    InteractiveProps::splitCeilingFans(out);
    InteractiveProps::splitPhoneHandset(out);
    InteractiveProps::moveDoorHandleToFreeEdge(out);
    if (!loadInteractionProps(out))
        return false;
    configureInteractions(out);
    return true;
}

void configureInteractions(LoadedScene& scene)
{
    // Yousef: the four Scene 1 interactions (door, phone, monitor, fan switch).
    glm::vec3 switchPosition(0.0f);
    int found = 0;
    for (SceneObject& object : scene.info.objects) {
        if (object.id == "door_cube_013") {
            ++found;
            object.interactive = true;
            object.interactionRange = 3.0f;
            object.animationType = AnimationType::DoorCreak;
            object.animationDurationSec = 7.0f;
            // Hinge = room-side face (+X) at the door's +Z edge (local, door is 0.15 x 3.0 x 1.86)
            object.pivotOffset = glm::vec3(0.076f, 0.0f, 0.931f);
            // Camera close to the wall so the player body does not block the doorway
            object.focusCamera.position = glm::vec3(-8.0f, 1.7f, 4.3f);
            object.focusCamera.target = glm::vec3(-9.2f, 0.5f, 7.4f);
        } else if (object.id == InteractiveProps::PHONE_BASE_ID) {
            object.skipHorrorMotion = true; // stays still so the handset fits back on it
        } else if (object.id == InteractiveProps::PHONE_HANDSET_ID) {
            // Only the black handset is picked up; the phone base stays on the desk.
            ++found;
            object.interactive = true;
            object.interactionRange = 2.5f;
            object.animationType = AnimationType::PhonePickup;
            object.animationDurationSec = 0.8f; // time to lift the handset
            object.holdUntilKeyPressed = true;
            object.focusCamera.position = object.basePosition + glm::vec3(1.2f, 0.65f, -0.1f);
            object.focusCamera.target = object.basePosition + glm::vec3(0.1f, 0.2f, -0.1f);
        } else if (object.id == InteractiveProps::MONITOR_ID) {
            ++found;
            object.interactive = true;
            object.interactionRange = 2.5f;
            object.animationType = AnimationType::MonitorPower;
            object.animationDurationSec = 3.0f; // off -> boot logo -> desktop
            object.holdUntilKeyPressed = true;
            // Screen center is ~0.43 above the base; camera sits 0.95 in front of it,
            // on the receptionist side (-X) because the screen faces the desk chairs.
            object.focusCamera.position = object.basePosition + glm::vec3(-1.0f, 0.45f, 0.0f);
            object.focusCamera.target = object.basePosition + glm::vec3(-0.05f, 0.43f, 0.0f);
        } else if (object.id == "fan_switch") {
            ++found;
            object.interactive = true;
            object.interactionRange = 2.0f;
            object.animationType = AnimationType::FanSwitch;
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
