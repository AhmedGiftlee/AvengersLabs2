#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <iostream>
#include <limits>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "shader.h"
#include "Common.h"
#include "Input.h"
#include "Player.h"
#include "CameraController.h"
#include "UI.h"
#include "Interaction.h"
#include "Animation.h"
#include "Scene.h"
#include "Scene1.h"
#include "Scene2.h"
#include "Lighting.h"
#include "FallbackTextures.h"
#include "InteractiveProps.h"
#include "Audio.h"
#include "Collision.h"

static AppState g_app{};
// L switches only the light sources between weak and strong; the game starts weak.
static bool g_strongLighting = false;

// Room measurements used to frame the camera views.
struct SceneRenderSetup {
    SceneViewBounds viewBounds{};
    glm::vec3 roomMax{0.0f};
};
static SceneRenderSetup g_scene1Render{};
static SceneRenderSetup g_scene2Render{};

// Combine an object's saved position, rotation and size into one matrix.
static glm::mat4 baseObjectMatrix(const SceneObject& object)
{
    glm::mat4 matrix(1.0f);
    matrix = glm::translate(matrix, object.basePosition);
    matrix = glm::rotate(matrix, glm::radians(object.baseRotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
    matrix = glm::rotate(matrix, glm::radians(object.baseRotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
    matrix = glm::rotate(matrix, glm::radians(object.baseRotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
    return glm::scale(matrix, object.baseScale);
}

// Find the room's outer limits so fixed camera views can frame it.
static SceneRenderSetup measureSceneForCameras(const LoadedScene& scene)
{
    SceneRenderSetup setup;
    setup.viewBounds.min = glm::vec3(std::numeric_limits<float>::max());
    setup.viewBounds.max = glm::vec3(std::numeric_limits<float>::lowest());
    glm::vec3 roomMax(std::numeric_limits<float>::lowest());
    for (const SceneObject& object : scene.info.objects) {
        if (object.modelIndex < 0 || object.modelIndex >= static_cast<int>(scene.models.size()))
            continue;
        const bool roomShell = scene.info.id == SceneId::Scene1
            ? object.id == "wall_cube_008" || object.id == "ceiling_cube_009"
            : object.id == "operating_room";
        const glm::mat4 model = baseObjectMatrix(object);
        for (const Mesh& mesh : scene.models[object.modelIndex]->meshes) {
            for (const Vertex& vertex : mesh.vertices) {
                const glm::vec3 world = glm::vec3(model * glm::vec4(vertex.Position, 1.0f));
                setup.viewBounds.min = glm::min(setup.viewBounds.min, world);
                setup.viewBounds.max = glm::max(setup.viewBounds.max, world);
                if (roomShell)
                    roomMax = glm::max(roomMax, world);
            }
        }
    }
    if (setup.viewBounds.min.x > setup.viewBounds.max.x) {
        setup.viewBounds.min = glm::vec3(scene.info.bounds.minX, 0.0f, scene.info.bounds.minZ);
        setup.viewBounds.max = glm::vec3(scene.info.bounds.maxX, 6.0f, scene.info.bounds.maxZ);
    }
    setup.roomMax = roomMax.x < -1e20f ? setup.viewBounds.max : roomMax;
    return setup;
}

// Choose which part of the room shell to hide in a fixed camera view.
static int cutawayModeFor(const AppState& app, const SceneObject& object)
{

    if (CameraController::hasOverride())
        return 0;
    if (app.activeScene == SceneId::Scene1 && object.id != "wall_cube_008")
        return 0;
    if (app.activeScene == SceneId::Scene2 && object.id != "operating_room")
        return 0;
    if (app.cameraView == CameraViewMode::Top) return 1;
    if (app.cameraView == CameraViewMode::Front) return 2;
    if (app.cameraView == CameraViewMode::Side) return 3;
    return 0;
}

// Check whether a fixed view should hide this whole object.
static bool hideWholeObjectForCutaway(const AppState& app, const SceneObject& object)
{
    if (CameraController::hasOverride() || app.activeScene != SceneId::Scene1)
        return false;
    return (app.cameraView == CameraViewMode::Top
            && (object.id == "ceiling_cube_009" || object.id == "fan_cylinder_008"))
        || (app.cameraView == CameraViewMode::Front && object.id == "waiting_room_wall_board_cube_011")
        || (app.cameraView == CameraViewMode::Side && object.id == "windows_cube_012");
}

// Place and draw the detective at the player's position.
static void drawPlayerModel(Shader& shader, LoadedScene& scene, const PlayerState& player)
{
    if (scene.playerModelIndex < 0 || scene.playerModelIndex >= static_cast<int>(scene.models.size()))
        return;
    glm::mat4 matrix = glm::translate(glm::mat4(1.0f), player.position);

    matrix = glm::rotate(matrix, glm::radians(-player.yawDeg - 90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    shader.setMat4("model", matrix);
    shader.setVec3("objectTint", glm::vec3(1.0f));
    scene.models[scene.playerModelIndex]->Draw(shader);
}

static void framebufferSizeCallback(GLFWwindow* , int width, int height)
{
    glViewport(0, 0, width, height);
}

// Report whether the shader linked successfully.
static bool logShaderStatus(const char* label, const Shader& shader)
{
    const bool linked = shader.isLinked();
    std::cout << "Shader '" << label << "' linked=" << (linked ? "yes" : "NO") << std::endl;
    if (!linked) {
        char log[1024];
        glGetProgramInfoLog(shader.ID, 1024, nullptr, log);
        std::cerr << log << std::endl;
    }
    return linked;
}

// Handle app actions, including the L brightness toggle.
static void processAppInput(GLFWwindow* window, int fbW, int fbH)
{

    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS && !Interaction::isPhoneOpen(g_app))
        glfwSetWindowShouldClose(window, true);

    Input::processEdgeTriggered(window, g_app);
    UI::processMouse(window, g_app, fbW, fbH);

    // Change brightness once for each new L press.
    if (Input::wasLightingPressed())
        g_strongLighting = !g_strongLighting;

    if (Input::wasInteractPressed())
        Interaction::tryStart(g_app, SceneSystem::activeScene().info);
    Interaction::processPhoneKeys(window, g_app);
}

// Start the game, load the rooms and draw the active scene each frame.
int main()
{

    if (!glfwInit()) {
        std::cerr << "Failed to init GLFW\n";
        return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1280, 720, "AvengersLabs2 - The Forgotten Hospital", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create window (OpenGL 4.3 core)\n";
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to init GLAD\n";
        return -1;
    }

    int fbW = 0, fbH = 0;
    glfwGetFramebufferSize(window, &fbW, &fbH);
    glViewport(0, 0, fbW, fbH);
    glEnable(GL_DEPTH_TEST);
    glfwSwapInterval(1);
    std::cout << "OpenGL version: " << glGetString(GL_VERSION) << std::endl;

    FallbackTextures::init();
    Shader modelShader("shaders/model.vert", "shaders/model.frag");
    // This program runs the room and object lighting in the GLSL files.
    Shader lightingShader("shaders/lighting.vert", "shaders/lighting.frag");
    if (!logShaderStatus("model", modelShader) || !logShaderStatus("lighting", lightingShader))
        return -1;

    // Load both rooms once so switching scenes keeps their objects and lights.
    if (!Scene1::load(SceneSystem::scene1()) || !Scene2::load(SceneSystem::scene2())) {
        std::cerr << "Failed to load the scenes (check the working directory / assets)\n";
        return -1;
    }
    // Scene 1 needs its objects loaded before its fixture positions can be found.
    Lighting::configureSceneSources(SceneSystem::scene1().info);

    g_scene1Render = measureSceneForCameras(SceneSystem::scene1());
    g_scene2Render = measureSceneForCameras(SceneSystem::scene2());

    SceneSystem::setActiveScene(SceneId::Scene1);
    g_app.activeScene = SceneId::Scene1;
    g_app.cameraView = CameraViewMode::PerspectiveThirdPerson;
    g_app.previousPerspective = CameraViewMode::PerspectiveThirdPerson;
    Player::resetToSpawn(g_app.player, SceneSystem::activeScene().info.playerSpawn);

    if (!UI::init()) {
        std::cerr << "UI shader/resources failed — aborting\n";
        return -1;
    }
    Audio::init();
    if (!InteractiveProps::initScreen())
        std::cerr << "Monitor screen textures failed — screen stays black\n";
    Collision::rebuildSolids(SceneSystem::activeScene());

    std::cout << "Controls: WASD, arrows, E interact, F1-F4 / buttons, 1/2 scenes, "
                 "L light intensity, H horror mode, Esc quit." << std::endl;

    float lastFrame = 0.0f;
    SceneId lastAudioScene = g_app.activeScene;
    while (!glfwWindowShouldClose(window)) {

        const float currentFrame = static_cast<float>(glfwGetTime());
        g_app.deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;
        CameraController::setElapsedTime(currentFrame);

        glfwGetFramebufferSize(window, &fbW, &fbH);
        processAppInput(window, fbW, fbH);
        if (g_app.activeScene != lastAudioScene) {
            Audio::playSwoosh();
            lastAudioScene = g_app.activeScene;
        }

        Interaction::update(g_app, SceneSystem::activeScene().info, g_app.deltaTime);
        Interaction::updateScare(g_app, SceneSystem::scene1().info, g_app.deltaTime);
        Interaction::updatePrompt(g_app, SceneSystem::activeScene().info, currentFrame);
        Animation::updateHorrorAutonomous(SceneSystem::activeScene().info, currentFrame,
                                          g_app.horrorEnabled);
        InteractiveProps::updateFans(SceneSystem::scene1().info, g_app.fanOn, g_app.deltaTime);
        InteractiveProps::updateRingingPhone(SceneSystem::scene2().info, g_app, currentFrame);

        Collision::rebuildSolids(SceneSystem::activeScene());
        const glm::vec3 positionBeforeMove = g_app.player.position;
        Input::processHeldKeys(window, g_app, SceneSystem::activeScene().info.bounds);

        const bool playerWalking = glm::length(g_app.player.position - positionBeforeMove) > 1e-4f
            && !Interaction::isActive(g_app) && !Interaction::isScareRunning(g_app);
        Audio::update(g_app.deltaTime, playerWalking);

        // Make this frame's lights, then apply horror effects and the L brightness choice.
        // Prepare the active room lights for this frame.
        SceneLighting frameLights = Lighting::evaluateForFrame(
            SceneSystem::activeScene().info.lights, g_app.horrorEnabled, currentFrame);
        Lighting::applyIntensity(frameLights, g_strongLighting); // Apply weak or strong brightness.

        glClearColor(0.08f, 0.08f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        LoadedScene& scene = SceneSystem::activeScene();
        const SceneRenderSetup& renderSetup = g_app.activeScene == SceneId::Scene1
            ? g_scene1Render : g_scene2Render;
        CameraFrame cam = CameraController::buildFrame(g_app, renderSetup.viewBounds, fbW, fbH);
        const glm::vec3 renderCameraPosition = glm::vec3(glm::inverse(cam.view)[3]);

        // Send the camera and current room lights to the shader.
        lightingShader.use();
        lightingShader.setMat4("projection", cam.projection);
        lightingShader.setMat4("view", cam.view);
        // Send this room's window or vent and current light values to the shader.
        Lighting::updateRoomSources(lightingShader, scene.info);
        Lighting::applyUniforms(lightingShader, frameLights, renderCameraPosition);
        for (const SceneObject& obj : scene.info.objects) {
            if (obj.modelIndex < 0 || obj.modelIndex >= static_cast<int>(scene.models.size()))
                continue;
            if (hideWholeObjectForCutaway(g_app, obj))
                continue;

            // Set fixture glow for this object's draw; ordinary objects receive no glow.
            const Lighting::VisibleSource source = Lighting::visibleSource(obj, frameLights);
            lightingShader.setBool("windowMesh", obj.id == "windows_cube_012");
            lightingShader.setVec3("emissionColor", source.color);
            lightingShader.setVec3("emissionPosition", source.position);
            lightingShader.setFloat("emissionRadius", source.radius);
            const int cutawayMode = cutawayModeFor(g_app, obj);
            lightingShader.setInt("cutawayMode", cutawayMode);
            if (cutawayMode != 0) {
                const float roomEdge = cutawayMode == 1 ? renderSetup.roomMax.y
                    : cutawayMode == 2 ? renderSetup.roomMax.z : renderSetup.roomMax.x;

                lightingShader.setFloat("cutawayLimit", roomEdge - (cutawayMode == 3 ? 1.0f : 0.18f));
            }
            // Draw this model using the object placement and current lights.
            SceneSystem::drawObject(lightingShader, *scene.models[obj.modelIndex], obj);
        }

        // Clear fixture-only shader values before drawing the detective.
        lightingShader.setInt("cutawayMode", 0);
        lightingShader.setBool("windowMesh", false);
        lightingShader.setVec3("emissionColor", glm::vec3(0.0f));
        lightingShader.setVec3("emissionPosition", glm::vec3(0.0f));
        lightingShader.setFloat("emissionRadius", 0.0f);
        if (Player::shouldDrawBody(g_app))
            drawPlayerModel(lightingShader, scene, g_app.player);

        modelShader.use();
        modelShader.setMat4("projection", cam.projection);
        modelShader.setMat4("view", cam.view);
        InteractiveProps::drawMonitorScreen(modelShader, scene.info, g_app);

        UI::draw(g_app, fbW, fbH);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    UI::shutdown();
    InteractiveProps::shutdownScreen();
    Audio::shutdown();
    SceneSystem::shutdownScenes();
    FallbackTextures::shutdown();
    glfwTerminate();
    return 0;
}
