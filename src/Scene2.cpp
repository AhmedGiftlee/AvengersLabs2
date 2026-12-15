#include "Scene2.h"
#include "Lighting.h"
#include "InteractiveProps.h"

#include <iostream>
#include <filesystem>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace Scene2 {

namespace {

// Load a model from a file and save its position, rotation and size in the room.
bool addModelObject(LoadedScene& scene, const std::string& id, const std::string& path,
                    const glm::vec3& position, const glm::vec3& rotationDeg,
                    const glm::vec3& scale)
{
    std::unique_ptr<Model> model = std::make_unique<Model>(path);
    if (model->meshes.empty()) {
        std::cerr << "Scene2: failed to load model at " << path << '\n';
        return false;
    }

    SceneObject object;
    object.id = id;
    object.modelIndex = static_cast<int>(scene.models.size()); // Link this object to the model slot added below.
    object.basePosition = position;
    object.baseRotationDeg = rotationDeg;
    object.baseScale = scale;
    object.animColor = glm::vec3(1.0f);

    scene.models.push_back(std::move(model));
    scene.info.objects.push_back(object);
    return true;
}

// Place a room part that has already been loaded.
bool addLoadedModelObject(LoadedScene& scene, const std::string& id,
                          std::unique_ptr<Model> model,
                          const glm::vec3& position)
{
    if (!model || model->meshes.empty())
        return false;

    SceneObject object;
    object.id = id;
    object.modelIndex = static_cast<int>(scene.models.size());
    object.basePosition = position;
    object.baseRotationDeg = glm::vec3(0.0f);
    object.baseScale = glm::vec3(1.0f);
    object.animColor = glm::vec3(1.0f);

    scene.models.push_back(std::move(model));
    scene.info.objects.push_back(object);
    return true;
}

// Add the table, stand, monitor, trolley, microscope and specimen container.
void addSeparateProps(LoadedScene& scene, float floorY)
{
    const float scale = 1.25f;
    const glm::vec3 size(scale);
    const glm::vec3 cart(1.4f, floorY, -1.4f);
    const float cartTop = floorY + 0.9f * scale;
    struct Prop {
        const char* id;
        const char* path;
        glm::vec3 position;
        float yawDeg;
    };
    const Prop props[6] = {

        { "operating_table", "assets/models/scene2/operating_table/operating-table.obj",
          glm::vec3(4.6f, floorY, 0.3f), 0.0f },
        { "iv_stand", "assets/models/scene2/iv_stand/iv-stand.obj",
          glm::vec3(6.1f, floorY, 1.3f), 0.0f },
        { "medical_monitor", "assets/models/scene2/medical_monitor/patient-monitor.obj",
          glm::vec3(4.6f, floorY, -1.3f), 0.0f },
        { "surgical_trolley", "assets/models/scene2/surgical_trolley/medical-cart.obj",
          cart, 0.0f },
        { "microscope", "assets/models/scene2/microscope/microscope.obj",
          glm::vec3(cart.x - 0.27f, cartTop, cart.z - 0.07f), 30.0f },
        { "specimen_container", "assets/models/scene2/specimen_container/test-tube-rack.obj",
          glm::vec3(cart.x, cartTop, cart.z + 0.14f), 0.0f },
    };
    for (const Prop& prop : props) {
        if (!addModelObject(scene, prop.id, prop.path, prop.position,
                            glm::vec3(0.0f, prop.yawDeg, 0.0f), size))
            std::cerr << "Scene2: prop '" << prop.id << "' skipped\n";
    }
}

// Give the bulb and tube texture coordinates and apply their glass images.
void textureGlass(Model& model, const char* file)
{
    const unsigned int image = TextureFromFile(file, model.directory, "texture_diffuse");
    if (!image || image == FallbackTextures::missingDiffuse())
        return;

    for (Mesh& mesh : model.meshes) {
        glm::vec2 halfSize(0.001f);
        // Project each vertex position into 2D texture coordinates.
        for (Vertex& vertex : mesh.vertices) {
            const glm::vec3& position = vertex.Position;
            vertex.TexCoords = glm::vec2(position.x, position.y + position.z);
            halfSize = glm::max(halfSize, glm::abs(vertex.TexCoords));
        }
        for (Vertex& vertex : mesh.vertices)
            vertex.TexCoords = 0.5f + 0.49f * vertex.TexCoords / halfSize;
        mesh.updateVertexData();

        // Replace only the loader's plain generated image, leaving real textures alone.
        for (Texture& texture : mesh.textures) {
            if (texture.path == "<generated-material-texture>") {
                glDeleteTextures(1, &texture.id);
                texture = {image, "texture_diffuse", file};
            }
        }
    }
}

// Split the room into movable parts, widen the shell and reposition its contents.
bool loadLocalDrRoom(LoadedScene& scene, const std::string& modelPath)
{
    // These lists use matching indices: each part, its position, and its imported name.
    std::vector<std::unique_ptr<Model>> nodeModels;
    std::vector<glm::vec3> nodePositions;
    std::vector<std::string> nodeNames;
    if (!Model::loadNodeParts(modelPath, nodeModels, nodePositions, nodeNames))
        return false;

    if (nodeModels.size() <= 33) {
        std::cerr << "Scene2: expected the room shell and sink assembly nodes, found "
                  << nodeModels.size() << '\n';
        return false;
    }

    textureGlass(*nodeModels[6], "bulb_glass.png");
    textureGlass(*nodeModels[9], "tube_glass.png");

    // Widen the room on X and Z while keeping its height unchanged.
    const float roomScale = 2.60f; // Widen the room along X and Z.
    const glm::vec3 roomCenter = nodePositions[0];
    for (Mesh& mesh : nodeModels[0]->meshes) {
        for (Vertex& vertex : mesh.vertices) {
            vertex.Position.x *= roomScale;
            vertex.Position.z *= roomScale;
            vertex.Normal = glm::normalize(glm::vec3(
                vertex.Normal.x / roomScale, vertex.Normal.y,
                vertex.Normal.z / roomScale));
        }
        mesh.updateVertexData();
    }

    // Keep original positions so each part can be moved from the same starting layout.
    const std::vector<glm::vec3> originalPositions = nodePositions;
    const float sinkWallPushZ = 0.27f; // Move the sink parts toward the wall.

    for (std::size_t partIndex = 1; partIndex < nodePositions.size(); ++partIndex) {
        // Attached parts follow their wall or fixture anchor when the room is widened.
        int anchorIndex = -1; // Follow this part when moving an attached object; -1 means none.
        if ((partIndex >= 16 && partIndex <= 18) ||
            (partIndex >= 20 && partIndex <= 30))
            anchorIndex = 19;

        else if (partIndex == 6)
            anchorIndex = 12;
        else if (partIndex == 33)
            anchorIndex = 14;
        else if (partIndex == 32)
            anchorIndex = 34;

        glm::vec3 targetPosition;
        if (anchorIndex >= 0) {
            const glm::vec3& anchor = originalPositions[anchorIndex];
            const glm::vec3 scaledAnchor(
                roomCenter.x + (anchor.x - roomCenter.x) * roomScale,
                anchor.y,
                roomCenter.z + (anchor.z - roomCenter.z) * roomScale);
            targetPosition = originalPositions[partIndex] +
                             (scaledAnchor - anchor);
        } else {
            const glm::vec3& originalPosition = originalPositions[partIndex];
            targetPosition = glm::vec3(
                roomCenter.x + (originalPosition.x - roomCenter.x) * roomScale,
                originalPosition.y,
                roomCenter.z + (originalPosition.z - roomCenter.z) * roomScale);
        }

        // Push the sink assembly closer to the wall.
        if (partIndex == 14 || partIndex == 33)
            targetPosition.z += sinkWallPushZ;

        nodePositions[partIndex] = targetPosition;
    }

    for (std::size_t partIndex = 0; partIndex < nodeModels.size(); ++partIndex) {

        // Give each imported part a stable ID so lighting can find its fixtures.
        std::string id = "operating_room";
        if (partIndex > 0) {
            std::string nodeNumber = std::to_string(partIndex);
            if (nodeNumber.size() < 2)
                nodeNumber = "0" + nodeNumber;
            id = "dr_room_node_" + nodeNumber;
        }

        if (!addLoadedModelObject(scene, id, std::move(nodeModels[partIndex]),
                                  nodePositions[partIndex]))
            return false;

        // Keep the shell and light fixtures fixed during horror motion.
        if (partIndex == 0 || partIndex == 3 || partIndex == 6 || partIndex == 12 || partIndex == 8 || partIndex == 9)
            scene.info.objects.back().skipHorrorMotion = true;
    }

    std::cout << "Scene2: loaded " << nodeModels.size()
              << " built-in Dr Room objects from the model nodes\n";
    return true;
}

}

// Load Scene 2, set the walking area and spawn, then prepare its props and lights.
bool load(LoadedScene& out)
{
    if (!SceneSystem::initScene2(out))
        return false;

    // Load the room from the copy stored in the repository.
    const std::string roomPath =
        "assets/models/scene2/dr_room/Opration_Theater.glb";
    const float roomFloorY = 0.0f;
    if (!std::filesystem::exists(roomPath)) {
        std::cerr << "Scene2: required Dr Room model is missing at " << roomPath << '\n';
        return false;
    }

    out.info.id = SceneId::Scene2;

    // The player starts here; bounds below limit walking on the floor.
    out.info.playerSpawn = glm::vec3(0.32f, roomFloorY, 0.0f); // Start the player inside the room.
    out.info.bounds = SceneBounds{-7.05f, 6.65f, -3.85f, 4.15f}; // Limit walking to the floor area.
    out.info.objects.clear();

    std::cout << "Scene2: using the Dr Room model from repository assets\n";
    // If node splitting fails, keep the same room usable as one model.
    if (!loadLocalDrRoom(out, roomPath)) {
        out.info.objects.clear();
        out.models.clear();
        std::cout << "Scene2: could not split the Dr Room nodes; loading the same room as one model\n";
        if (!addModelObject(out, "operating_room", roomPath,
                            glm::vec3(0.0f, roomFloorY, 0.0f), glm::vec3(0.0f),
                            glm::vec3(1.0f)))
            return false;
    }

    // Finish scene setup after the imported room parts are registered.
    addSeparateProps(out, roomFloorY);
    configureLighting(out);
    configureInteractions(out);
    SceneSystem::loadPlayerModel(out);
    return true;
}

void configureInteractions(LoadedScene& scene)
{

    const int ready = InteractiveProps::prepareScene2Props(scene);

    int found = 0;
    for (SceneObject& object : scene.info.objects) {

        if (object.id == InteractiveProps::PHONE2_HANDSET_ID) {
            ++found;
            object.interactive = true;
            object.interactionRange = 2.0f;
            object.animationType = AnimationType::HauntedPhone;
            object.interactName = "THE GREEN PHONE";
            object.animationDurationSec = 1.6f;
            object.holdUntilKeyPressed = true;

            object.focusCamera.position = object.basePosition + glm::vec3(0.15f, 0.6f, -1.05f);
            object.focusCamera.target = object.basePosition + glm::vec3(0.0f, 0.3f, -0.25f);

        } else if (object.id == InteractiveProps::PAPER_ID) {
            ++found;
            object.interactive = true;
            object.interactionRange = 2.0f;
            object.animationType = AnimationType::PaperPickup;
            object.interactName = "THE PAPER";
            object.animationDurationSec = 1.0f;
            object.holdUntilKeyPressed = true;

            object.focusCamera.position = object.basePosition + glm::vec3(0.0f, 0.62f, -0.71f);
            object.focusCamera.target = object.basePosition + glm::vec3(0.0f, 0.45f, -0.35f);

        } else if (object.id == InteractiveProps::CHAIR_ID) {
            ++found;
            object.interactive = true;
            object.interactionRange = 2.0f;
            object.animationType = AnimationType::ChairSpin;
            object.interactName = "THE CHAIR";
            object.animationDurationSec = 3.0f;
            object.focusCamera.position = object.basePosition + glm::vec3(1.4f, 0.9f, -1.2f);
            object.focusCamera.target = object.basePosition + glm::vec3(0.0f, -0.1f, 0.0f);

        } else if (object.id == InteractiveProps::DRAWER_ID) {
            ++found;
            object.interactive = true;
            object.interactionRange = 1.8f;
            object.animationType = AnimationType::DrawerOpen;
            object.interactName = "THE DRAWER";
            object.animationDurationSec = 1.4f;
            object.holdUntilKeyPressed = true;

            object.focusCamera.position = object.basePosition + glm::vec3(0.0f, 0.75f, -0.85f);
            object.focusCamera.target = object.basePosition + glm::vec3(0.0f, -0.06f, -0.15f);
        } else if (object.id == InteractiveProps::PHONE2_BASE_ID
                   || object.id == InteractiveProps::DESK_ID
                   || object.id == InteractiveProps::CART_ID) {

            object.skipHorrorMotion = true;
        }
    }

    if (ready != 4 || found != 4)
        std::cerr << "Scene2: expected 4 interactive objects, prepared " << ready
                  << ", configured " << found << '\n';
}

// Start with default lights, then set their positions and colors in Lighting.cpp.
void configureLighting(LoadedScene& scene)
{
    scene.info.lights = SceneLighting{};
    Lighting::configureSceneSources(scene.info);
}

}
