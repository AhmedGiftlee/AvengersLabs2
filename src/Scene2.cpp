#include "Scene2.h"

#include <iostream>
#include <filesystem>
#include <memory>
#include <string>
#include <utility>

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

void configureInteractiveObject(SceneObject& object, AnimationType animationType)
{
    object.interactive = true;
    object.interactionRange = 2.5f;
    object.viewAngleThresholdDeg = 45.0f;
    object.animationType = animationType;
    object.animationDurationSec = 2.0f;
    object.focusCamera.position = object.basePosition + glm::vec3(0.0f, 1.2f, 2.0f);
    object.focusCamera.target = object.basePosition + glm::vec3(0.0f, 0.6f, 0.0f);
}

}

bool load(LoadedScene& out)
{
    if (!SceneSystem::initScene2(out))
        out = LoadedScene{};

    const std::string localRoomPath =
        "assets/local_downloads/scene2_dr_room/importable/scene.gltf";
    const std::string sharedRoomPath =
        "assets/models/scene2/operating_room/scene.gltf";
    const bool useLocalRoom = std::filesystem::exists(localRoomPath);
    const std::string roomModelPath = useLocalRoom ? localRoomPath : sharedRoomPath;
    const float roomFloorY = useLocalRoom ? 0.0f : 0.5f;

    out.info.id = SceneId::Scene2;
    out.info.playerSpawn = glm::vec3(0.0f, roomFloorY, 1.0f);
    out.info.bounds = useLocalRoom
        ? SceneBounds{-2.7f, 2.4f, -1.3f, 1.55f}
        : SceneBounds{-3.3f, 3.3f, -1.8f, 1.8f};
    out.info.objects.clear();
    out.info.groundModelIndex = -1;

    std::cout << (useLocalRoom
        ? "Scene2: using the local Dr Room model\n"
        : "Scene2: using the tracked operating-room fallback\n");

    if (!addModelObject(out, "operating_room",
                        roomModelPath,
                        glm::vec3(0.0f, roomFloorY, 0.0f), glm::vec3(0.0f),
                        glm::vec3(1.0f)))
        return false;

    // Grab3D props already use the project's Y-up coordinate system.
    const glm::vec3 importedRotation(0.0f);

    if (!addModelObject(out, "specimen_container",
                        "assets/models/scene2/specimen_container/test-tube-rack.obj",
                        glm::vec3(2.35f, 1.08f, 0.0f), importedRotation,
                        glm::vec3(1.0f)))
        return false;


    if (!addModelObject(out, "ventilation_fan",
                        "assets/models/scene2/ventilation_fan/industrial-fan.obj",
                        glm::vec3(-2.7f, 1.4f, -1.1f), importedRotation,
                        glm::vec3(0.55f)))
        return false;

    if (!addModelObject(out, "medical_storage_box",
                        "assets/models/scene2/medical_storage_box/first-aid-kit.obj",
                        glm::vec3(-1.7f, roomFloorY, 0.8f), importedRotation,
                        glm::vec3(1.4f)))
        return false;

    if (!addModelObject(out, "operating_table",
                        "assets/models/scene2/operating_table/operating-table.obj",
                        glm::vec3(-1.5f, roomFloorY, 0.6f), glm::vec3(0.0f),
                        glm::vec3(1.0f)))
        return false;

    if (!addModelObject(out, "iv_stand",
                        "assets/models/scene2/iv_stand/iv-stand.obj",
                        glm::vec3(-2.3f, roomFloorY, 1.1f), glm::vec3(0.0f),
                        glm::vec3(1.0f)))
        return false;

    if (!addModelObject(out, "medical_monitor",
                        "assets/models/scene2/medical_monitor/patient-monitor.obj",
                        glm::vec3(-0.3f, roomFloorY, -1.0f), glm::vec3(0.0f),
                        glm::vec3(1.0f)))
        return false;

    // Rests on the built-in counter near the +Z wall (counter top about y=1.43).
    if (!addModelObject(out, "microscope",
                        "assets/models/scene2/microscope/microscope.obj",
                        glm::vec3(0.77f, 1.43f, 1.64f), glm::vec3(0.0f, 180.0f, 0.0f),
                        glm::vec3(1.0f)))
        return false;

    configureLighting(out);
    configureInteractions(out);
    return true;
}

void configureInteractions(LoadedScene& scene)
{
    for (SceneObject& object : scene.info.objects) {
        if (object.id == "medical_monitor")
            configureInteractiveObject(object, AnimationType::Color);
        else if (object.id == "specimen_container")
            configureInteractiveObject(object, AnimationType::Translate);
        else if (object.id == "ventilation_fan")
            configureInteractiveObject(object, AnimationType::Rotate);
        else if (object.id == "medical_storage_box")
            configureInteractiveObject(object, AnimationType::Scale);
    }
}

void configureLighting(LoadedScene& scene)
{
    SceneLighting& lights = scene.info.lights;

    lights.directional.direction = glm::normalize(glm::vec3(-0.25f, -1.0f, -0.3f));
    lights.directional.ambient = glm::vec3(0.04f, 0.05f, 0.08f);
    lights.directional.diffuse = glm::vec3(0.24f, 0.28f, 0.38f);
    lights.directional.specular = glm::vec3(0.25f);

    lights.point.position = glm::vec3(0.0f, 2.4f, 0.0f);
    lights.point.constant = 1.0f;
    lights.point.linear = 0.09f;
    lights.point.quadratic = 0.032f;
    lights.point.ambient = glm::vec3(0.08f, 0.04f, 0.02f);
    lights.point.diffuse = glm::vec3(0.9f, 0.48f, 0.22f);
    lights.point.specular = glm::vec3(0.8f, 0.55f, 0.35f);

    lights.spot.position = glm::vec3(0.0f, 2.4f, 1.5f);
    lights.spot.direction = glm::normalize(glm::vec3(0.0f, -0.35f, -1.0f));
    lights.spot.cutOffDeg = 12.5f;
    lights.spot.outerCutOffDeg = 17.5f;
    lights.spot.constant = 1.0f;
    lights.spot.linear = 0.09f;
    lights.spot.quadratic = 0.032f;
    lights.spot.ambient = glm::vec3(0.01f, 0.01f, 0.02f);
    lights.spot.diffuse = glm::vec3(0.35f, 0.5f, 0.85f);
    lights.spot.specular = glm::vec3(0.5f, 0.6f, 0.9f);
}

} // namespace Scene2
