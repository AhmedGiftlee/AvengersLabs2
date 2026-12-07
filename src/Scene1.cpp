#include "Scene1.h"

#include <fstream>
#include <iostream>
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
        "assets/local_downloads/scene1_waiting_room/scene1_waiting_room/";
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

} // namespace

bool load(LoadedScene& out)
{
    // Expected: out is SceneSystem::scene1().
    if (!SceneSystem::initScene1(out))
        return false;
    if (!loadParts(out))
        return false;
    configureInteractions(out);
    return true;
}

void configureInteractions(LoadedScene& scene)
{
    bool foundDoor = false;
    bool foundPhone = false;
    for (SceneObject& object : scene.info.objects) {
        if (object.id == "door_cube_013") {
            foundDoor = true;
            object.interactive = true;
            object.interactionRange = 2.5f;
            object.animationType = AnimationType::Rotate;
            object.animationDurationSec = 2.0f;
            object.focusCamera.position = object.basePosition + glm::vec3(0.0f, 1.0f, 2.5f);
            object.focusCamera.target = object.basePosition;
        } else if (object.id == "reception_phone_cube_020") {
            foundPhone = true;
            object.interactive = true;
            object.interactionRange = 2.0f;
            object.animationType = AnimationType::Rotate;
            object.animationDurationSec = 2.0f;
            object.focusCamera.position = object.basePosition + glm::vec3(0.0f, 0.8f, 1.2f);
            object.focusCamera.target = object.basePosition;
        }
    }
    if (!foundDoor || !foundPhone)
        std::cerr << "Scene1: supplied model must include a door and reception phone part\n";
    std::cerr << "Scene1: wheelchair and table-lamp interactables are not in this model.\n";
}

} // namespace Scene1
