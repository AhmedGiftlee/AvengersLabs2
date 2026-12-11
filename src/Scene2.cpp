#include "Scene2.h"

#include <iostream>
#include <filesystem>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace Scene2 {

namespace {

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
    object.modelIndex = static_cast<int>(scene.models.size());
    object.basePosition = position;
    object.baseRotationDeg = rotationDeg;
    object.baseScale = scale;
    object.animColor = glm::vec3(1.0f);

    scene.models.push_back(std::move(model));
    scene.info.objects.push_back(object);
    return true;
}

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

bool loadLocalDrRoom(LoadedScene& scene, const std::string& modelPath)
{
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

    const float roomScale = 2.60f;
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

    const std::vector<glm::vec3> originalPositions = nodePositions;
    const float sinkWallPushZ = 0.27f;

    for (std::size_t partIndex = 1; partIndex < nodePositions.size(); ++partIndex) {
        int anchorIndex = -1;
        if ((partIndex >= 16 && partIndex <= 18) ||
            (partIndex >= 20 && partIndex <= 30))
            anchorIndex = 19;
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

        // Move the sink assembly toward the inner wall on the positive Z side.
        if (partIndex == 14 || partIndex == 33)
            targetPosition.z += sinkWallPushZ;

        nodePositions[partIndex] = targetPosition;
    }

    for (std::size_t partIndex = 0; partIndex < nodeModels.size(); ++partIndex) {
        // Fixed camera views identify the room shell by this ID.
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
    }

    std::cout << "Scene2: loaded " << nodeModels.size()
              << " built-in Dr Room objects from the model nodes\n";
    return true;
}

}

bool load(LoadedScene& out)
{
    if (!SceneSystem::initScene2(out))
        out = LoadedScene{};
    out.models.clear();

    const std::string localRoomPath =
        "assets/local_downloads/scene2_dr_room/Opration_Theater.glb";
    const std::string sharedRoomPath =
        "assets/models/scene2/operating_room/scene.gltf";
    const bool useLocalRoom = std::filesystem::exists(localRoomPath);
    const float roomFloorY = useLocalRoom ? 0.0f : 0.5f;

    out.info.id = SceneId::Scene2;
    // Start inside the room so the perspective camera stays within its bounds.
    out.info.playerSpawn = useLocalRoom
        ? glm::vec3(0.32f, roomFloorY, 0.0f)
        : glm::vec3(0.0f, roomFloorY, 1.0f);
    out.info.bounds = useLocalRoom
        ? SceneBounds{-7.05f, 6.65f, -3.85f, 4.15f}
        : SceneBounds{-3.3f, 3.3f, -1.8f, 1.8f};
    out.info.objects.clear();
    out.info.groundModelIndex = -1;

    std::cout << (useLocalRoom
        ? "Scene2: using the local Dr Room model\n"
        : "Scene2: using the tracked operating-room fallback\n");

    if (useLocalRoom) {
        if (!loadLocalDrRoom(out, localRoomPath)) {
            out.info.objects.clear();
            out.models.clear();
            std::cout << "Scene2: could not split GLTF nodes in C++; loading the combined Dr Room model\n";
            if (!addModelObject(out, "operating_room", localRoomPath,
                                glm::vec3(0.0f, roomFloorY, 0.0f), glm::vec3(0.0f),
                                glm::vec3(1.0f)))
                return false;
        }
    } else if (!addModelObject(out, "operating_room", sharedRoomPath,
                               glm::vec3(0.0f, roomFloorY, 0.0f), glm::vec3(0.0f),
                               glm::vec3(1.0f))) {
        return false;
    }

    configureLighting(out);
    configureInteractions(out);
    return true;
}

void configureInteractions(LoadedScene&) {}

void configureLighting(LoadedScene& scene)
{
    // Match Scene 1's defaults so both scenes are easy to compare.
    scene.info.lights = SceneLighting{};
    scene.info.lights.point.diffuse = glm::vec3(0.8f, 0.7f, 0.6f);

}

} // namespace Scene2
