#include "Interaction.h"
#include "Animation.h"
#include "CameraController.h"
#include "Player.h"

#include <cmath>
#include <glm/glm.hpp>

namespace {

bool isValidIndex(const SceneInfo& scene, int index)
{
    return index >= 0 && index < static_cast<int>(scene.objects.size());
}

// Law el scene owner nesy y7ot focusCamera (position == target), n3mel pose default
// odam el object 3ashan glm::lookAt mayboza3sh.
FocusCameraPose focusPoseFor(const SceneObject& object)
{
    if (glm::length(object.focusCamera.position - object.focusCamera.target) > 0.001f)
        return object.focusCamera;

    FocusCameraPose pose;
    pose.target = object.basePosition + glm::vec3(0.0f, 0.5f, 0.0f);
    pose.position = object.basePosition + glm::vec3(0.0f, 1.5f, 2.5f);
    return pose;
}

// Shared ending for normal finish and cancel:
// reset object -> release override -> restore previous camera mode -> clear state.
void finishInteraction(AppState& app, SceneInfo& scene)
{
    // Hena bn3mel reset lel object ba3d el animation
    if (isValidIndex(scene, app.interaction.objectIndex))
        Animation::restoreObject(scene.objects[app.interaction.objectIndex]);

    CameraController::releaseOverride();

    // Nerga3 el camera mode elly kan abl el interaction
    app.cameraView = app.interaction.savedView;

    app.interaction.active = false;
    app.interaction.objectIndex = -1;
    app.interaction.elapsedSec = 0.0f;
}

} // namespace

namespace Interaction {

int findNearestEligible(const SceneInfo& scene, const PlayerState& player)
{
    const glm::vec3 forward = Player::forwardXZ(player);
    int bestIndex = -1;
    float bestDist = 0.0f;

    for (int i = 0; i < static_cast<int>(scene.objects.size()); ++i) {
        const SceneObject& object = scene.objects[i];
        if (!object.interactive)
            continue;

        // Hena bn7seb el distance ben el player wel object (3ala el XZ bas)
        glm::vec3 toObject = object.basePosition - player.position;
        toObject.y = 0.0f;
        const float dist = glm::length(toObject);

        // Law el player b3eed, el interaction mesh hat7sal
        if (dist > object.interactionRange)
            continue;

        // Angle check bel dot product: dot(forward, dir) = cos(angle).
        // cos akbar = angle as8ar. Law el player wa2ef 3al object nafso (dist ~ 0) nesma7.
        if (dist > 0.001f) {
            const float cosAngle = glm::dot(forward, toObject / dist);
            const float minCos = std::cos(glm::radians(object.viewAngleThresholdDeg));
            if (cosAngle < minCos)
                continue; // el player bybos b3eed 3an el object
        }

        // Ne5tar el a2rab men el eligible objects
        if (bestIndex == -1 || dist < bestDist) {
            bestIndex = i;
            bestDist = dist;
        }
    }
    return bestIndex;
}

void tryStart(AppState& app, SceneInfo& scene)
{
    // Law fe interaction sh3'ala, el E ma7sabsh
    if (app.interaction.active)
        return;

    const int index = findNearestEligible(scene, app.player);
    if (index < 0)
        return; // mafeesh object eligible -> no-op

    SceneObject& object = scene.objects[index];

    // Bn7afez 3ala el camera mode abl el interaction
    app.interaction.savedView = app.cameraView;
    app.interaction.savedPlayer = app.player;

    app.interaction.active = true;
    app.interaction.objectIndex = index;
    app.interaction.elapsedSec = 0.0f;

    // Nebda2 men state nedeef (law kan feeh horror offsets aw 7aga)
    Animation::restoreObject(object);

    // El camera troo7 lel focus pose — override mo2aqat, mesh beyghayar PlayerState
    CameraController::requestOverride(focusPoseFor(object));
}

void update(AppState& app, SceneInfo& scene, float deltaTime)
{
    if (!app.interaction.active)
        return;

    // Safety: law el index mesh valid (masalan el scene et8ayaret), ne2fel b amaan
    if (!isValidIndex(scene, app.interaction.objectIndex)) {
        finishInteraction(app, scene);
        return;
    }

    SceneObject& object = scene.objects[app.interaction.objectIndex];

    // deltaTime 3ashan el animation te5od nafs el wa2t ay kan el FPS
    app.interaction.elapsedSec += deltaTime;
    Animation::updateObjectAnimation(object, app.interaction.elapsedSec, object.animationDurationSec);

    // El animation 5elset -> restore object + camera
    if (app.interaction.elapsedSec >= object.animationDurationSec)
        finishInteraction(app, scene);
}

void cancel(AppState& app, SceneInfo& scene)
{
    // Law el player 8ayar el scene mid-interaction, cancel w restore.
    // Lazem yet3ml call ABL ma el scene tet8ayar 3ashan n-reset el object el sa7.
    if (!app.interaction.active)
        return;
    finishInteraction(app, scene);
}

bool isActive(const AppState& app)
{
    return app.interaction.active;
}

} // namespace Interaction
