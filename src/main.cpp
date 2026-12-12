// =====================================================================================
//  main.cpp  —  PROGRAM START + GAME LOOP                                   (Ahmed)
// =====================================================================================
//  PROJECT MAP — "WHERE DO I EDIT ...?"  Search the [TAG] in the file shown.
//  Every file uses the same [TAG] comments, so Ctrl+F on a tag finds all related code.
//
//  [MOVE]       WASD walking, arrow keys looking, walk speed ....... Input.cpp, Player.cpp
//  [KEYS]       which key does what (E, 1/2, H, L, F1-F4, Esc) ...... Input.cpp, main.cpp
//  [CAMERA]     first/third person, Top/Front/Side views, shake .... CameraController.cpp
//  [COLLISION]  walls, furniture blocking, camera not in walls ..... Collision.cpp
//  [UI]         on-screen buttons, "PRESS E" prompt, phone panel ... UI.cpp
//  [LIGHT]      directional/point/spot lights, L intensity ......... Lighting.cpp, lighting.frag
//  [HORROR]     H key effects: camera shake / red lights / wobble .. CameraController, Lighting, Animation
//  [SCENE1]     waiting room layout + its 4 interactions ........... Scene1.cpp
//  [SCENE2]     Dr Room layout, props + its 4 interactions ......... Scene2.cpp
//  [INTERACT]   E key: range, viewing angle, hold, reset, prompt ... Interaction.cpp
//  [ANIM]       how each object moves (door, phone, paper, chair ..) Animation.cpp
//  [PROPS]      split parts, fans, monitor screen, paper text,
//               blood, drawer tools, ringing phone ................. InteractiveProps.cpp
//  [911]        Scene 1 911 call scare (call -> message -> horror) .. Interaction.cpp, InteractiveProps.cpp
//  [AUDIO]      music, footsteps, beeps, scream, chime, swoosh ..... Audio.cpp (+ scripts/generate_audio.py)
//  [MODEL]      loading .obj/.glb files, textures ................. model.h, mesh.h, Scene.cpp
//  [PLAYER]     Detective player model, spawn ..................... Scene.cpp, Player.cpp
//  [DRAW]       drawing every object each frame ................... main.cpp (game loop), Scene.cpp
// =====================================================================================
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

// [STATE] The whole game state (player, camera mode, horror flag, interaction) lives here.
static AppState g_app{};
static bool g_strongLighting = false; // [LIGHT] L key: starts weak, toggles weak <-> strong.

// [CAMERA] Size of each scene, used by the Top/Front/Side views to frame the whole room.
struct SceneRenderSetup {
    SceneViewBounds viewBounds{};
    glm::vec3 roomMax{0.0f};
};
static SceneRenderSetup g_scene1Render{};
static SceneRenderSetup g_scene2Render{};

// =====================================================================================
//  [CAMERA] SCENE SIZE FOR TOP / FRONT / SIDE VIEWS (+ CUTAWAY so walls don't block them)
// =====================================================================================
static glm::mat4 baseObjectMatrix(const SceneObject& object)
{
    glm::mat4 m(1.0f);
    m = glm::translate(m, object.basePosition);
    m = glm::rotate(m, glm::radians(object.baseRotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
    m = glm::rotate(m, glm::radians(object.baseRotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
    m = glm::rotate(m, glm::radians(object.baseRotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
    return glm::scale(m, object.baseScale);
}

// Measures every vertex once at start-up: the box the fixed views must show + the room shell top.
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

// [CAMERA] CUTAWAY: in Top/Front/Side the room shell hides its roof / front wall / side wall
// (shader discards those faces). 0 = normal, 1 = roof, 2 = +Z wall, 3 = +X wall.
static int cutawayModeFor(const AppState& app, const SceneObject& object)
{
    // Override beyestakhdem el room kamel; ba3d el release el fixed view terga3 cutaway.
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

// [CAMERA] CUTAWAY: Scene 1 parts hidden completely in a fixed view (ceiling + fans in Top, etc.).
static bool hideWholeObjectForCutaway(const AppState& app, const SceneObject& object)
{
    if (CameraController::hasOverride() || app.activeScene != SceneId::Scene1)
        return false;
    return (app.cameraView == CameraViewMode::Top
            && (object.id == "ceiling_cube_009" || object.id == "fan_cylinder_008"))
        || (app.cameraView == CameraViewMode::Front && object.id == "waiting_room_wall_board_cube_011")
        || (app.cameraView == CameraViewMode::Side && object.id == "windows_cube_012");
}

// =====================================================================================
//  [PLAYER] [DRAW] DRAW THE DETECTIVE PLAYER MODEL at the player position, facing his yaw
// =====================================================================================
static void drawPlayerModel(Shader& shader, LoadedScene& scene, const PlayerState& player)
{
    if (scene.playerModelIndex < 0 || scene.playerModelIndex >= static_cast<int>(scene.models.size()))
        return;
    glm::mat4 m = glm::translate(glm::mat4(1.0f), player.position);
    // yawDeg = -90 faces -Z; -yaw - 90 turns the model's front to the walking direction.
    m = glm::rotate(m, glm::radians(-player.yawDeg - 90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    shader.setMat4("model", m);
    shader.setVec3("objectTint", glm::vec3(1.0f));
    scene.models[scene.playerModelIndex]->Draw(shader);
}

static void framebufferSizeCallback(GLFWwindow* /*window*/, int width, int height)
{
    glViewport(0, 0, width, height);
}

// Prints the shader link result; the game stops if a shader failed to compile/link.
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

// =====================================================================================
//  [KEYS] ONE-PRESS KEYS EACH FRAME: Esc, 1/2, H, F1-F4 (Input.cpp), mouse buttons (UI.cpp),
//         L light intensity, E interact, phone digits
// =====================================================================================
static void processAppInput(GLFWwindow* window, int fbW, int fbH)
{
    // [KEYS] Esc quits — but not while the Scene 1 phone is up (E hangs up instead).
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS && !Interaction::isPhoneOpen(g_app))
        glfwSetWindowShouldClose(window, true);

    Input::processEdgeTriggered(window, g_app); // 1/2 scenes, H horror, F1-F4 views
    UI::processMouse(window, g_app, fbW, fbH);   // clicking the on-screen view buttons

    if (Input::wasLightingPressed()) // [LIGHT] L key
        g_strongLighting = !g_strongLighting;

    if (Input::wasInteractPressed()) // [INTERACT] E key
        Interaction::tryStart(g_app, SceneSystem::activeScene().info);
    Interaction::processPhoneKeys(window, g_app); // [911] digits / Enter / Backspace on the phone
}

int main()
{
    // =================================================================================
    //  [STARTUP] WINDOW + OPENGL 4.3 CORE
    // =================================================================================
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

    // =================================================================================
    //  [STARTUP] SHADERS + BOTH SCENES + UI + AUDIO
    // =================================================================================
    FallbackTextures::init();
    Shader modelShader("shaders/model.vert", "shaders/model.frag");          // unlit (monitor screen)
    Shader lightingShader("shaders/lighting.vert", "shaders/lighting.frag"); // [LIGHT] everything else
    if (!logShaderStatus("model", modelShader) || !logShaderStatus("lighting", lightingShader))
        return -1;

    // [SCENE1] [SCENE2] Both rooms load once; keys 1/2 only switch which one is drawn.
    if (!Scene1::load(SceneSystem::scene1()) || !Scene2::load(SceneSystem::scene2())) {
        std::cerr << "Failed to load the scenes (check the working directory / assets)\n";
        return -1;
    }
    Lighting::configureSceneSources(SceneSystem::scene1().info);

    g_scene1Render = measureSceneForCameras(SceneSystem::scene1());
    g_scene2Render = measureSceneForCameras(SceneSystem::scene2());

    // [PLAYER] Start in Scene 1, third person, at the spawn point.
    SceneSystem::setActiveScene(SceneId::Scene1);
    g_app.activeScene = SceneId::Scene1;
    g_app.cameraView = CameraViewMode::PerspectiveThirdPerson;
    g_app.previousPerspective = CameraViewMode::PerspectiveThirdPerson;
    Player::resetToSpawn(g_app.player, SceneSystem::activeScene().info.playerSpawn);

    if (!UI::init()) {
        std::cerr << "UI shader/resources failed — aborting\n";
        return -1;
    }
    Audio::init(); // [AUDIO] background music starts here
    if (!InteractiveProps::initScreen())
        std::cerr << "Monitor screen textures failed — screen stays black\n";
    Collision::rebuildSolids(SceneSystem::activeScene());

    std::cout << "Controls: WASD, arrows, E interact, F1-F4 / buttons, 1/2 scenes, "
                 "L light intensity, H horror mode, Esc quit." << std::endl;

    // =================================================================================
    //  [LOOP] GAME LOOP — runs once per frame
    //  order: input -> interactions/animations -> collision + walking -> lights -> draw -> UI
    // =================================================================================
    float lastFrame = 0.0f;
    SceneId lastAudioScene = g_app.activeScene; // [AUDIO] swoosh when this changes
    while (!glfwWindowShouldClose(window)) {
        // [MOVE] deltaTime = seconds since last frame, so speed is the same at any FPS
        const float currentFrame = static_cast<float>(glfwGetTime());
        g_app.deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;
        CameraController::setElapsedTime(currentFrame);

        // ---- [LOOP] 1. INPUT (one-press keys) --------------------------------------
        glfwGetFramebufferSize(window, &fbW, &fbH);
        processAppInput(window, fbW, fbH);
        if (g_app.activeScene != lastAudioScene) { // [AUDIO] swoosh on scene switch (1/2)
            Audio::playSwoosh();
            lastAudioScene = g_app.activeScene;
        }

        // ---- [LOOP] 2. INTERACTIONS + ANIMATIONS ------------------------------------
        Interaction::update(g_app, SceneSystem::activeScene().info, g_app.deltaTime);       // [INTERACT]
        Interaction::updateScare(g_app, SceneSystem::scene1().info, g_app.deltaTime);       // [911]
        Interaction::updatePrompt(g_app, SceneSystem::activeScene().info, currentFrame);    // [UI] prompt + glow
        Animation::updateHorrorAutonomous(SceneSystem::activeScene().info, currentFrame,
                                          g_app.horrorEnabled);                             // [HORROR] wobble
        InteractiveProps::updateFans(SceneSystem::scene1().info, g_app.fanOn, g_app.deltaTime); // [PROPS] fans
        InteractiveProps::updateRingingPhone(SceneSystem::scene2().info, g_app, currentFrame);  // [PROPS] ring

        // ---- [LOOP] 3. COLLISION + WALKING (WASD / arrows) -------------------------
        Collision::rebuildSolids(SceneSystem::activeScene()); // after animations (moving doors)
        const glm::vec3 positionBeforeMove = g_app.player.position;
        Input::processHeldKeys(window, g_app, SceneSystem::activeScene().info.bounds); // [MOVE]
        // [AUDIO] footsteps only while really walking (not during a close-up or the scare)
        const bool playerWalking = glm::length(g_app.player.position - positionBeforeMove) > 1e-4f
            && !Interaction::isActive(g_app) && !Interaction::isScareRunning(g_app);
        Audio::update(g_app.deltaTime, playerWalking);

        // ---- [LOOP] 4. LIGHTS FOR THIS FRAME (horror + L intensity) -----------------
        SceneLighting frameLights = Lighting::evaluateForFrame(
            SceneSystem::activeScene().info.lights, g_app.horrorEnabled, currentFrame);
        Lighting::applyIntensity(frameLights, g_strongLighting);

        // ---- [LOOP] 5. CAMERA -------------------------------------------------------
        glClearColor(0.08f, 0.08f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        LoadedScene& scene = SceneSystem::activeScene();
        const SceneRenderSetup& renderSetup = g_app.activeScene == SceneId::Scene1
            ? g_scene1Render : g_scene2Render;
        CameraFrame cam = CameraController::buildFrame(g_app, renderSetup.viewBounds, fbW, fbH);
        const glm::vec3 renderCameraPosition = glm::vec3(glm::inverse(cam.view)[3]);

        // ---- [LOOP] 6. [DRAW] EVERY SCENE OBJECT WITH THE LIGHTING SHADER ------------
        lightingShader.use();
        lightingShader.setMat4("projection", cam.projection);
        lightingShader.setMat4("view", cam.view);
        Lighting::updateRoomSources(lightingShader, scene.info);
        Lighting::applyUniforms(lightingShader, frameLights, renderCameraPosition);
        for (const SceneObject& obj : scene.info.objects) {
            if (obj.modelIndex < 0 || obj.modelIndex >= static_cast<int>(scene.models.size()))
                continue;
            if (hideWholeObjectForCutaway(g_app, obj))
                continue;
            // [LIGHT] glowing light sources (lamp / window / bulb) light up their own mesh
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
                // El plane malso2 fel surface el barra; el interior wel floor yefdaloo zahreen.
                lightingShader.setFloat("cutawayLimit", roomEdge - (cutawayMode == 3 ? 1.0f : 0.18f));
            }
            SceneSystem::drawObject(lightingShader, *scene.models[obj.modelIndex], obj);
        }

        // ---- [LOOP] 7. [PLAYER] BODY: hidden in first person, shown otherwise ----------
        lightingShader.setInt("cutawayMode", 0);
        lightingShader.setBool("windowMesh", false);
        lightingShader.setVec3("emissionColor", glm::vec3(0.0f));
        lightingShader.setVec3("emissionPosition", glm::vec3(0.0f));
        lightingShader.setFloat("emissionRadius", 0.0f);
        if (Player::shouldDrawBody(g_app))
            drawPlayerModel(lightingShader, scene, g_app.player);

        // ---- [LOOP] 8. [PROPS] MONITOR SCREEN (unlit, it glows) -----------------------
        modelShader.use();
        modelShader.setMat4("projection", cam.projection);
        modelShader.setMat4("view", cam.view);
        InteractiveProps::drawMonitorScreen(modelShader, scene.info, g_app);

        // ---- [LOOP] 9. [UI] 2D OVERLAY ON TOP (buttons, prompt, panels) -------------
        UI::draw(g_app, fbW, fbH);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // [SHUTDOWN] free GPU / audio resources
    UI::shutdown();
    InteractiveProps::shutdownScreen();
    Audio::shutdown();
    SceneSystem::shutdownScenes();
    FallbackTextures::shutdown();
    glfwTerminate();
    return 0;
}
