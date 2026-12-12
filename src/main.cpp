#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/matrix_inverse.hpp>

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
static bool g_strongLighting = false; // Start weak and toggle once per L press.

struct SceneRenderSetup {
    SceneViewBounds viewBounds{};
    glm::vec3 roomMax{0.0f};
};

static SceneRenderSetup g_scene1Render{};
static SceneRenderSetup g_scene2Render{};

static glm::mat4 baseObjectMatrix(const SceneObject& object)
{
    glm::mat4 m(1.0f);
    m = glm::translate(m, object.basePosition);
    m = glm::rotate(m, glm::radians(object.baseRotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
    m = glm::rotate(m, glm::radians(object.baseRotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
    m = glm::rotate(m, glm::radians(object.baseRotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
    return glm::scale(m, object.baseScale);
}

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

static bool hideWholeObjectForCutaway(const AppState& app, const SceneObject& object)
{
    if (CameraController::hasOverride() || app.activeScene != SceneId::Scene1)
        return false;
    // Ceiling/fan/window/decor are independent OBJ parts; keep furniture and interactives.
    return (app.cameraView == CameraViewMode::Top
            && (object.id == "ceiling_cube_009" || object.id == "fan_cylinder_008"))
        || (app.cameraView == CameraViewMode::Front && object.id == "waiting_room_wall_board_cube_011")
        || (app.cameraView == CameraViewMode::Side && object.id == "windows_cube_012");
}

// ---------------------------------------------------------------------------
// SMOKE-TEST ONLY: temporary colored cube standing in for the final player model.
// Not a hospital asset. Mostafa coordinates the real player import later.
// ---------------------------------------------------------------------------
static unsigned int g_proxyVao = 0;
static unsigned int g_proxyVbo = 0;
static unsigned int g_proxyEbo = 0;
static unsigned int g_proxyDiffuse = 0;

static void initPlayerProxyMesh()
{
    // Unit cube centered at origin, size 1. Scaled/translated when drawn.
    const float v[] = {
        // pos
        -0.5f, 0.0f, -0.5f,  0.5f, 0.0f, -0.5f,  0.5f, 1.0f, -0.5f,  -0.5f, 1.0f, -0.5f,
        -0.5f, 0.0f,  0.5f,  0.5f, 0.0f,  0.5f,  0.5f, 1.0f,  0.5f,  -0.5f, 1.0f,  0.5f,
    };
    const unsigned int idx[] = {
        0,1,2, 0,2,3,  4,5,6, 4,6,7,
        0,4,7, 0,7,3,  1,5,6, 1,6,2,
        3,2,6, 3,6,7,  0,1,5, 0,5,4
    };

    glGenVertexArrays(1, &g_proxyVao);
    glGenBuffers(1, &g_proxyVbo);
    glGenBuffers(1, &g_proxyEbo);
    glBindVertexArray(g_proxyVao);
    glBindBuffer(GL_ARRAY_BUFFER, g_proxyVbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g_proxyEbo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(idx), idx, GL_STATIC_DRAW);
    // model.vert expects loc0 pos, loc1 normal, loc2 uv — provide pos only + zero others via stride hack:
    // Upload interleaved fake: we only have pos; set attrib 0 and disable 1/2 with dummy.
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    // Constant attributes for unused normal/uv so shader still links/runs.
    glDisableVertexAttribArray(1);
    glVertexAttrib3f(1, 0.0f, 1.0f, 0.0f);
    glDisableVertexAttribArray(2);
    glVertexAttrib2f(2, 0.0f, 0.0f);
    glBindVertexArray(0);

    glGenTextures(1, &g_proxyDiffuse);
    glBindTexture(GL_TEXTURE_2D, g_proxyDiffuse);
    const unsigned char white[] = {255, 255, 255, 255};
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glBindTexture(GL_TEXTURE_2D, 0);
}

static void shutdownPlayerProxyMesh()
{
    if (g_proxyVbo) glDeleteBuffers(1, &g_proxyVbo);
    if (g_proxyEbo) glDeleteBuffers(1, &g_proxyEbo);
    if (g_proxyVao) glDeleteVertexArrays(1, &g_proxyVao);
    if (g_proxyDiffuse) glDeleteTextures(1, &g_proxyDiffuse);
    g_proxyVao = g_proxyVbo = g_proxyEbo = 0;
    g_proxyDiffuse = 0;
}

static void drawPlayerProxy(Shader& shader, const PlayerState& player)
{
    // Body ~1.7 tall, slightly thick — temporary stand-in only.
    glm::mat4 m(1.0f);
    m = glm::translate(m, player.position);
    // yawDeg=-90 faces -Z; this correction aligns the proxy "front" with forwardXZ.
    m = glm::rotate(m, glm::radians(-player.yawDeg - 90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    m = glm::scale(m, glm::vec3(0.5f, 1.7f, 0.4f));
    shader.setMat4("model", m);
    shader.setVec3("objectTint", glm::vec3(0.25f, 0.85f, 1.0f)); // cyan marker

    glActiveTexture(GL_TEXTURE0);
    // Hena el proxy beyakhod white diffuse 3ashan el cyan marker yeban fel fixed views.
    glBindTexture(GL_TEXTURE_2D, g_proxyDiffuse);
    shader.setInt("material.texture_diffuse1", 0);

    glBindVertexArray(g_proxyVao);
    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

// Integration point for Mostafa's imported player model.
// If LoadedScene::playerModelIndex >= 0, draw that Assimp model; else cyan proxy.
// Mostafa should supply: model path loaded into models[], playerModelIndex,
// ground alignment (feet at y=0), uniform scale, and forward-axis yaw correction.
static void drawPlayerRepresentation(Shader& shader, LoadedScene& scene, const PlayerState& player)
{
    if (scene.playerModelIndex >= 0
        && scene.playerModelIndex < static_cast<int>(scene.models.size())
        && scene.models[scene.playerModelIndex]) {
        glm::mat4 m(1.0f);
        m = glm::translate(m, player.position);
        // Same yaw convention as proxy until Mostafa documents a different forward axis.
        m = glm::rotate(m, glm::radians(-player.yawDeg - 90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        m = glm::scale(m, glm::vec3(1.0f)); // placeholder scale — Mostafa retunes per asset
        shader.setMat4("model", m);
        shader.setVec3("objectTint", glm::vec3(1.0f));
        scene.models[scene.playerModelIndex]->Draw(shader);
        return;
    }
    drawPlayerProxy(shader, player);
}

static void framebufferSizeCallback(GLFWwindow* /*window*/, int width, int height)
{
    glViewport(0, 0, width, height);
}

static bool runHorrorLightingStateTests()
{
    bool ok = true;
    LoadedScene& s1 = SceneSystem::scene1();
    LoadedScene& s2 = SceneSystem::scene2();

    const glm::vec3 s1Point = s1.info.lights.point.diffuse;
    const glm::vec3 s2Point = s2.info.lights.point.diffuse;

    auto nearlyEqual = [](const glm::vec3& a, const glm::vec3& b) {
        return glm::length(a - b) < 1e-5f;
    };

    // Only the direct lights and their reflections should change with L.
    for (const LoadedScene* scene : {&s1, &s2}) {
        SceneLighting weak = Lighting::evaluateForFrame(scene->info.lights, false, 0.0f);
        SceneLighting strong = weak;
        Lighting::applyIntensity(weak, false);
        Lighting::applyIntensity(strong, true);
        if (!nearlyEqual(strong.directional.ambient, weak.directional.ambient) ||
            !nearlyEqual(strong.point.ambient, weak.point.ambient) ||
            !nearlyEqual(strong.spot.ambient, weak.spot.ambient) ||
            !nearlyEqual(strong.directional.diffuse, weak.directional.diffuse * 2.0f) ||
            !nearlyEqual(strong.point.diffuse, weak.point.diffuse * 2.0f) ||
            !nearlyEqual(strong.spot.diffuse, weak.spot.diffuse * 2.0f)) {
            std::cerr << "Lighting test fail: L should double direct light and preserve ambient light\n";
            ok = false;
        }
    }

    {
        SceneLighting f1 = Lighting::evaluateForFrame(s1.info.lights, true, 1.0f);
        if (nearlyEqual(f1.directional.diffuse, s1.info.lights.directional.diffuse) ||
            nearlyEqual(f1.spot.diffuse, s1.info.lights.spot.diffuse) ||
            nearlyEqual(f1.point.diffuse, s1Point)) {
            std::cerr << "Horror test fail: Scene1 horror frame should differ from normal\n";
            ok = false;
        }
        (void)Lighting::evaluateForFrame(s2.info.lights, true, 1.0f);
        SceneLighting off2 = Lighting::evaluateForFrame(s2.info.lights, false, 1.0f);
        if (!nearlyEqual(off2.point.diffuse, s2Point)) {
            std::cerr << "Horror test fail: Scene2 H-off must restore Scene2 normal lights\n";
            ok = false;
        }
        if (!nearlyEqual(s1.info.lights.point.diffuse, s1Point) ||
            !nearlyEqual(s2.info.lights.point.diffuse, s2Point)) {
            std::cerr << "Horror test fail: stored normal lights mutated in sequence 1\n";
            ok = false;
        }
    }

    {
        (void)Lighting::evaluateForFrame(s2.info.lights, true, 2.0f);
        (void)Lighting::evaluateForFrame(s1.info.lights, true, 2.0f);
        SceneLighting off1 = Lighting::evaluateForFrame(s1.info.lights, false, 2.0f);
        if (!nearlyEqual(off1.point.diffuse, s1Point)) {
            std::cerr << "Horror test fail: Scene1 H-off must restore Scene1 normal lights\n";
            ok = false;
        }
        if (!nearlyEqual(s1.info.lights.point.diffuse, s1Point) ||
            !nearlyEqual(s2.info.lights.point.diffuse, s2Point)) {
            std::cerr << "Horror test fail: stored normal lights mutated in sequence 2\n";
            ok = false;
        }
    }

    for (int i = 0; i < 8; ++i) {
        const bool horror = (i % 2) == 0;
        LoadedScene& sc = (i % 3 == 0) ? s2 : s1;
        (void)Lighting::evaluateForFrame(sc.info.lights, horror, static_cast<float>(i));
    }
    if (!nearlyEqual(s1.info.lights.point.diffuse, s1Point) ||
        !nearlyEqual(s2.info.lights.point.diffuse, s2Point)) {
        std::cerr << "Horror test fail: repeated toggles mutated stored normals\n";
        ok = false;
    }

    if (!nearlyEqual(s1Point, s2Point)) {
        std::cerr << "Horror test fail: Scene1/Scene2 baselines should match for shared lighting\n";
        ok = false;
    }

    if (ok)
        std::cout << "Horror lighting state tests: PASS" << std::endl;
    return ok;
}

static bool logShaderStatus(const char* label, const Shader& shader)
{
    const bool linked = shader.isLinked();
    GLint nAttached = 0;
    glGetProgramiv(shader.ID, GL_ATTACHED_SHADERS, &nAttached);
    std::cout << "Shader '" << label << "' linked=" << (linked ? "yes" : "NO")
              << " attachedShaders=" << nAttached << std::endl;
    if (!linked) {
        char log[1024];
        glGetProgramInfoLog(shader.ID, 1024, nullptr, log);
        std::cerr << log << std::endl;
    }
    return linked;
}

static const char* cameraModeName(CameraViewMode mode)
{
    switch (mode) {
    case CameraViewMode::Top: return "Top";
    case CameraViewMode::Front: return "Front";
    case CameraViewMode::Side: return "Side";
    case CameraViewMode::PerspectiveFirstPerson: return "FirstPerson";
    case CameraViewMode::PerspectiveThirdPerson: return "ThirdPerson";
    }
    return "?";
}

static void processAppInput(GLFWwindow* window, int fbW, int fbH)
{
    // Esc does not quit while the phone is up (players press it to "close" the phone; E hangs up).
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS && !Interaction::isPhoneOpen(g_app))
        glfwSetWindowShouldClose(window, true);

    // Edges first (scene switch / interact start). WASD runs later after Collision::rebuildSolids.
    Input::processEdgeTriggered(window, g_app);
    UI::processMouse(window, g_app, fbW, fbH);

    if (Input::wasLightingPressed()) {
        g_strongLighting = !g_strongLighting;
        std::cout << "Light intensity: " << (g_strongLighting ? "STRONG" : "WEAK") << std::endl;
    }

    if (Input::wasInteractPressed())
        Interaction::tryStart(g_app, SceneSystem::activeScene().info);
    Interaction::processPhoneKeys(window, g_app);
}

int main()
{
    if (!glfwInit()) {
        std::cerr << "Failed to init GLFW\n";
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    const int screenW = 1280, screenH = 720;
    GLFWwindow* window = glfwCreateWindow(screenW, screenH, "AvengersLabs2 - The Forgotten Hospital", nullptr, nullptr);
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
    initPlayerProxyMesh();

    Shader modelShader("shaders/model.vert", "shaders/model.frag");
    Shader lightingShader("shaders/lighting.vert", "shaders/lighting.frag");
    if (!logShaderStatus("model", modelShader) || !logShaderStatus("lighting", lightingShader)) {
        std::cerr << "Shader link failed — aborting\n";
        return -1;
    }

    if (!Scene1::load(SceneSystem::scene1()) || !Scene2::load(SceneSystem::scene2())) {
        std::cerr << "Failed to load foundation smoke-test scenes\n";
        return -1;
    }
    Lighting::configureSceneSources(SceneSystem::scene1().info);

    // El player mesh feeh dera3 w lebsa; el collision width byemassel el body mesh kol el silhouette.
    const LoadedScene& playerScene = SceneSystem::scene1();
    if (playerScene.playerModelIndex >= 0) {
        glm::vec3 playerMin(std::numeric_limits<float>::max());
        glm::vec3 playerMax(std::numeric_limits<float>::lowest());
        for (const Mesh& mesh : playerScene.models[playerScene.playerModelIndex]->meshes) {
            for (const Vertex& vertex : mesh.vertices) {
                playerMin = glm::min(playerMin, vertex.Position);
                playerMax = glm::max(playerMax, vertex.Position);
            }
        }
        const glm::vec3 span = playerMax - playerMin;
        std::cout << "Detective visual bounds: X=" << span.x << " Y=" << span.y
                  << " Z=" << span.z << "; collision XZ width="
                  << 2.0f * (Collision::playerSettings().radius - Collision::playerSettings().skin)
                  << std::endl;
    }

    if (&SceneSystem::activeScene() != &SceneSystem::scene1()) {
        std::cerr << "Scene ownership fail: activeScene != scene1 after init\n";
        return -1;
    }
    int operatingRoomMeshes = 0;
    for (const SceneObject& object : SceneSystem::scene2().info.objects) {
        if (object.id == "operating_room" && object.modelIndex >= 0
            && object.modelIndex < static_cast<int>(SceneSystem::scene2().models.size()))
            operatingRoomMeshes = static_cast<int>(
                SceneSystem::scene2().models[object.modelIndex]->meshes.size());
    }
    std::cout << "Scene1 objects=" << SceneSystem::scene1().info.objects.size()
              << " Scene2 room meshes=" << operatingRoomMeshes << std::endl;

    g_scene1Render = measureSceneForCameras(SceneSystem::scene1());
    g_scene2Render = measureSceneForCameras(SceneSystem::scene2());
    {
        bool framingOk = true;
        const SceneRenderSetup* setups[] = { &g_scene1Render, &g_scene2Render };
        const CameraViewMode modes[] = {
            CameraViewMode::Top, CameraViewMode::Front, CameraViewMode::Side
        };
        const int sizes[][2] = { {1280, 720}, {720, 1280}, {320, 240} };
        for (const SceneRenderSetup* setup : setups) {
            for (CameraViewMode mode : modes) {
                AppState testState{};
                testState.cameraView = mode;
                for (const auto& size : sizes) {
                    const CameraFrame frame = CameraController::buildFrame(
                        testState, setup->viewBounds, size[0], size[1]);
                    for (int x = 0; x < 2; ++x)
                    for (int y = 0; y < 2; ++y)
                    for (int z = 0; z < 2; ++z) {
                        const glm::vec3 corner(
                            x ? setup->viewBounds.max.x : setup->viewBounds.min.x,
                            y ? setup->viewBounds.max.y : setup->viewBounds.min.y,
                            z ? setup->viewBounds.max.z : setup->viewBounds.min.z);
                        const glm::vec4 clip = frame.projection * frame.view * glm::vec4(corner, 1.0f);
                        if (!std::isfinite(clip.x) || !std::isfinite(clip.y) || !std::isfinite(clip.z)
                            || std::abs(clip.x / clip.w) > 0.92f
                            || std::abs(clip.y / clip.w) > 0.92f
                            || std::abs(clip.z / clip.w) > 1.0f)
                            framingOk = false;
                    }
                }
            }
        }
        if (!framingOk) {
            std::cerr << "Fixed camera framing test: FAIL\n";
            return -1;
        }
        std::cout << "Fixed camera framing test: PASS (both scenes, 3 views, 3 aspect ratios)\n";
    }
    {
        AppState testState{};
        SceneObject wall; wall.id = "wall_cube_008";
        SceneObject ceiling; ceiling.id = "ceiling_cube_009";
        SceneObject ceilingFan; ceilingFan.id = "fan_cylinder_008";
        SceneObject windowPart; windowPart.id = "windows_cube_012";
        SceneObject room; room.id = "operating_room";
        SceneObject furniture; furniture.id = "operating_table";
        bool ok = true;
        testState.activeScene = SceneId::Scene1;
        testState.cameraView = CameraViewMode::Top;
        ok &= cutawayModeFor(testState, wall) == 1
            && hideWholeObjectForCutaway(testState, ceiling)
            && hideWholeObjectForCutaway(testState, ceilingFan);
        testState.cameraView = CameraViewMode::Front;
        ok &= cutawayModeFor(testState, wall) == 2
            && !hideWholeObjectForCutaway(testState, ceiling);
        testState.cameraView = CameraViewMode::Side;
        ok &= cutawayModeFor(testState, wall) == 3
            && hideWholeObjectForCutaway(testState, windowPart);
        testState.activeScene = SceneId::Scene2;
        for (CameraViewMode mode : {CameraViewMode::Top, CameraViewMode::Front, CameraViewMode::Side}) {
            testState.cameraView = mode;
            ok &= cutawayModeFor(testState, room) != 0
                && cutawayModeFor(testState, furniture) == 0;
        }
        for (CameraViewMode mode : {CameraViewMode::PerspectiveFirstPerson,
                                    CameraViewMode::PerspectiveThirdPerson}) {
            testState.cameraView = mode;
            ok &= cutawayModeFor(testState, room) == 0;
        }
        testState.cameraView = CameraViewMode::Front;
        CameraController::requestOverride(FocusCameraPose{
            glm::vec3(0.0f, 1.0f, 3.0f), glm::vec3(0.0f)});
        ok &= cutawayModeFor(testState, room) == 0;
        CameraController::releaseOverride();
        ok &= cutawayModeFor(testState, room) == 2;
        if (!ok) {
            std::cerr << "Cutaway camera mode test: FAIL\n";
            return -1;
        }
        std::cout << "Cutaway camera mode test: PASS\n";
    }

    if (!runHorrorLightingStateTests())
        return -1;

    // Deterministic Batch 1 / 1.1 math checks (reuse production helpers; no GUI).
    {
        auto fail = [](const char* msg) {
            std::cerr << "Player/camera math test fail: " << msg << "\n";
            return false;
        };
        bool ok = true;

        // --- Pitch upper / lower limits ---
        PlayerState pitchP{};
        pitchP.pitchDeg = 0.0f;
        Player::applyLook(pitchP, 0.0f, 500.0f);
        if (pitchP.pitchDeg > 89.0f + 1e-3f)
            ok = fail("upper pitch clamp (+89)");
        Player::applyLook(pitchP, 0.0f, -1000.0f);
        if (pitchP.pitchDeg < -89.0f - 1e-3f)
            ok = fail("lower pitch clamp (-89)");

        // --- Looking up/down must not change Y when moving (production move) ---
        for (float pitch : {60.0f, -60.0f, 89.0f, -89.0f}) {
            PlayerState p{};
            p.yawDeg = -90.0f;
            p.pitchDeg = pitch;
            p.position = glm::vec3(0.0f, 0.0f, 0.0f);
            p.moveSpeed = 1.0f;
            const float y0 = p.position.y;
            Player::move(p, Player::forwardXZ(p), 1.0f);
            if (std::abs(p.position.y - y0) > 1e-5f)
                ok = fail("horizontal move while pitched must keep Y");
            if (std::abs(Player::forwardXZ(p).y) > 1e-5f)
                ok = fail("forwardXZ must stay horizontal");
        }

        // --- Diagonal normalization (same distance as axis-aligned for dt=1, speed=1) ---
        {
            PlayerState axis{};
            axis.yawDeg = -90.0f;
            axis.position = glm::vec3(0.0f);
            axis.moveSpeed = 1.0f;
            Player::move(axis, Player::forwardXZ(axis), 1.0f);
            const float axisDist = glm::length(axis.position);

            PlayerState diag{};
            diag.yawDeg = -90.0f;
            diag.position = glm::vec3(0.0f);
            diag.moveSpeed = 1.0f;
            // Same normalization Input uses: normalize(forward + right)
            glm::vec3 dir = Player::forwardXZ(diag) + Player::rightXZ(diag);
            dir = dir / std::sqrt(glm::dot(dir, dir));
            Player::move(diag, dir, 1.0f);
            const float diagDist = glm::length(diag.position);
            if (std::abs(diagDist - axisDist) > 1e-3f)
                ok = fail("diagonal normalized distance != axis distance");
            if (std::abs(diagDist - diag.moveSpeed) > 1e-3f)
                ok = fail("diagonal distance != moveSpeed * dt");
        }

        // --- Frame-rate independence: distance ∝ deltaTime ---
        {
            PlayerState a{}, b{};
            a.yawDeg = b.yawDeg = 0.0f;
            a.position = b.position = glm::vec3(0.0f);
            a.moveSpeed = b.moveSpeed = 4.0f;
            const glm::vec3 f = Player::forwardXZ(a);
            Player::move(a, f, 0.016f);
            Player::move(b, f, 0.050f);
            const float da = glm::length(a.position);
            const float db = glm::length(b.position);
            const float expectedRatio = 0.050f / 0.016f;
            if (std::abs((db / da) - expectedRatio) > 1e-3f)
                ok = fail("deltaTime scale mismatch");
        }

        // --- All four horizontal boundaries ---
        {
            SceneBounds b{-5.0f, 5.0f, -8.0f, 8.0f};
            PlayerState p{};
            p.position = glm::vec3(-100.0f, 0.0f, 0.0f);
            Player::clampToBounds(p, b);
            if (p.position.x < b.minX - 1e-5f)
                ok = fail("minX boundary");
            p.position = glm::vec3(100.0f, 0.0f, 0.0f);
            Player::clampToBounds(p, b);
            if (p.position.x > b.maxX + 1e-5f)
                ok = fail("maxX boundary");
            p.position = glm::vec3(0.0f, 0.0f, -100.0f);
            Player::clampToBounds(p, b);
            if (p.position.z < b.minZ - 1e-5f)
                ok = fail("minZ boundary");
            p.position = glm::vec3(0.0f, 0.0f, 100.0f);
            Player::clampToBounds(p, b);
            if (p.position.z > b.maxZ + 1e-5f)
                ok = fail("maxZ boundary");
        }

        // --- Zero width / height framebuffer → finite projection ---
        {
            AppState st{};
            st.cameraView = CameraViewMode::PerspectiveThirdPerson;
            st.player.position = glm::vec3(0.0f, 0.0f, 3.0f);
            SceneBounds bounds{-10.0f, 10.0f, -10.0f, 10.0f};
            auto finiteMat = [](const glm::mat4& m) {
                for (int c = 0; c < 4; ++c)
                    for (int r = 0; r < 4; ++r)
                        if (!std::isfinite(m[c][r]))
                            return false;
                return true;
            };
            CameraFrame zw = CameraController::buildFrame(st, bounds, 0, 720);
            CameraFrame zh = CameraController::buildFrame(st, bounds, 1280, 0);
            CameraFrame zz = CameraController::buildFrame(st, bounds, 0, 0);
            if (!finiteMat(zw.projection) || !finiteMat(zh.projection) || !finiteMat(zz.projection))
                ok = fail("zero framebuffer aspect must keep finite projection");
            // Fixed views also safe
            st.cameraView = CameraViewMode::Top;
            CameraFrame topZ = CameraController::buildFrame(st, bounds, 0, 0);
            if (!finiteMat(topZ.projection))
                ok = fail("Top view zero framebuffer");
        }

        // --- Third-person eye responds to different pitch values ---
        {
            PlayerState p{};
            p.position = glm::vec3(0.0f, 0.0f, 0.0f);
            p.yawDeg = -90.0f; // faces -Z
            p.pitchDeg = 0.0f;
            glm::vec3 eye0, tgt0, eyeUp, tgtUp, eyeDn, tgtDn;
            CameraController::computeThirdPersonEyeTarget(p, eye0, tgt0);
            p.pitchDeg = 35.0f;
            CameraController::computeThirdPersonEyeTarget(p, eyeUp, tgtUp);
            p.pitchDeg = -25.0f;
            CameraController::computeThirdPersonEyeTarget(p, eyeDn, tgtDn);

            if (glm::length(eyeUp - eye0) < 1e-3f)
                ok = fail("TP eye must change when pitch increases");
            if (glm::length(eyeDn - eye0) < 1e-3f)
                ok = fail("TP eye must change when pitch decreases");
            // Looking up → boom rotates; eye should be lower than looking down
            if (!(eyeUp.y < eyeDn.y))
                ok = fail("TP look-up eye should be lower than look-down eye");
            // Target stays on upper body; player XZ unchanged by helper
            if (std::abs(tgt0.y - CameraController::thirdPersonSettings().lookAtHeight) > 1e-4f)
                ok = fail("TP target height");
            if (eye0.y < p.position.y + CameraController::thirdPersonSettings().minEyeAboveFeet - 1e-4f)
                ok = fail("TP eye below min clearance");
            // Extreme logical pitch still clamped for TP orbit (no underground)
            p.pitchDeg = 89.0f;
            glm::vec3 eyeHi, tgtHi;
            CameraController::computeThirdPersonEyeTarget(p, eyeHi, tgtHi);
            if (eyeHi.y < p.position.y + CameraController::thirdPersonSettings().minEyeAboveFeet - 1e-4f)
                ok = fail("TP eye underground at high pitch");
        }

        if (!ok)
            return -1;
        std::cout << "Player/camera math tests: PASS" << std::endl;
    }

    // Batch 2: interaction camera override contract (deterministic; no GUI).
    {
        auto fail = [](const char* msg) {
            std::cerr << "Override test fail: " << msg << "\n";
            return false;
        };
        bool ok = true;
        AppState st{};
        st.player.position = glm::vec3(1.0f, 0.0f, 2.0f);
        st.player.yawDeg = -45.0f;
        st.player.pitchDeg = 10.0f;
        st.cameraView = CameraViewMode::PerspectiveThirdPerson;
        st.previousPerspective = CameraViewMode::PerspectiveThirdPerson;
        const PlayerState playerBefore = st.player;
        const CameraViewMode viewBefore = st.cameraView;
        const CameraViewMode prevBefore = st.previousPerspective;

        FocusCameraPose pose{};
        pose.position = glm::vec3(3.0f, 2.0f, 3.0f);
        pose.target = glm::vec3(0.0f, 1.0f, 0.0f);
        CameraController::requestOverride(pose);
        if (!CameraController::hasOverride())
            ok = fail("hasOverride after request");

        SceneBounds bounds{-10.0f, 10.0f, -10.0f, 10.0f};
        CameraFrame framed = CameraController::buildFrame(st, bounds, 1280, 720);
        if (glm::length(framed.renderPosition - pose.position) > 1e-4f)
            ok = fail("override eye should match requested position");

        // Logical player + mode untouched
        if (glm::length(st.player.position - playerBefore.position) > 1e-6f
            || std::abs(st.player.yawDeg - playerBefore.yawDeg) > 1e-6f
            || std::abs(st.player.pitchDeg - playerBefore.pitchDeg) > 1e-6f)
            ok = fail("requestOverride must not change PlayerState");
        if (st.cameraView != viewBefore || st.previousPerspective != prevBefore)
            ok = fail("requestOverride must not change cameraView/previousPerspective");

        // Repeated request updates pose only — still no AppState mutation
        FocusCameraPose pose2 = pose;
        pose2.position = glm::vec3(5.0f, 2.5f, 1.0f);
        CameraController::requestOverride(pose2);
        if (st.cameraView != viewBefore || st.previousPerspective != prevBefore)
            ok = fail("repeated override must not overwrite saved camera mode fields");
        CameraFrame framed2 = CameraController::buildFrame(st, bounds, 1280, 720);
        if (glm::length(framed2.renderPosition - pose2.position) > 1e-4f)
            ok = fail("repeated override should use latest pose");

        // F-keys ignored while override active
        CameraController::applyCameraButton(st, CameraButtonId::Top);
        if (st.cameraView != viewBefore)
            ok = fail("camera buttons ignored during override");

        CameraController::releaseOverride();
        if (CameraController::hasOverride())
            ok = fail("releaseOverride");
        CameraFrame restored = CameraController::buildFrame(st, bounds, 1280, 720);
        if (glm::length(restored.renderPosition - pose2.position) < 0.1f)
            ok = fail("after release, frame should leave override eye");
        if (st.cameraView != viewBefore)
            ok = fail("release keeps cameraView (Yousef restores savedView via cancel)");

        // Degenerate pose (position == target) must still produce finite matrices
        FocusCameraPose bad{};
        bad.position = glm::vec3(0.0f, 1.0f, 0.0f);
        bad.target = bad.position;
        CameraController::requestOverride(bad);
        CameraFrame safeF = CameraController::buildFrame(st, bounds, 800, 600);
        bool finite = true;
        for (int c = 0; c < 4; ++c)
            for (int r = 0; r < 4; ++r)
                if (!std::isfinite(safeF.view[c][r]) || !std::isfinite(safeF.projection[c][r]))
                    finite = false;
        if (!finite)
            ok = fail("degenerate override pose must stay finite");
        CameraController::releaseOverride();

        // shouldDrawBody: hidden in FP, visible in TP and during override
        st.cameraView = CameraViewMode::PerspectiveFirstPerson;
        if (Player::shouldDrawBody(st))
            ok = fail("FP should hide body");
        st.cameraView = CameraViewMode::PerspectiveThirdPerson;
        if (!Player::shouldDrawBody(st))
            ok = fail("TP should show body");
        CameraController::requestOverride(pose);
        st.cameraView = CameraViewMode::PerspectiveFirstPerson;
        if (!Player::shouldDrawBody(st))
            ok = fail("override should show body even if mode is FP");
        CameraController::releaseOverride();

        if (!ok)
            return -1;
        std::cout << "Interaction camera override tests: PASS" << std::endl;
    }

    SceneSystem::setActiveScene(SceneId::Scene1);
    g_app.activeScene = SceneId::Scene1;
    g_app.cameraView = CameraViewMode::PerspectiveThirdPerson;
    g_app.previousPerspective = CameraViewMode::PerspectiveThirdPerson;
    Player::resetToSpawn(g_app.player, SceneSystem::activeScene().info.playerSpawn);

    // UI layout math tests (no GUI) — same helper used by draw + mouse.
    {
        auto fail = [](const char* msg) {
            std::cerr << "UI layout test fail: " << msg << "\n";
            return false;
        };
        bool ok = true;
        const int widths[] = { 320, 640, 800, 1280 };
        for (int w : widths) {
            const int h = 720;
            if (!UI::layoutFitsFramebuffer(w, h))
                ok = fail("buttons must fit framebuffer");
            UiButtonRect buttons[4];
            UI::computeCameraButtonLayout(w, h, buttons);
            // At 320 expect 2x2 (F3 below F1); at >=520 expect one row (same Y).
            if (w < 520) {
                if (!(buttons[2].y < buttons[0].y - 1.0f))
                    ok = fail("320px should use 2x2 grid");
            } else {
                if (std::abs(buttons[0].y - buttons[3].y) > 1e-3f)
                    ok = fail("wide layout should be one row");
            }
            // Hitboxes identical for any caller of computeCameraButtonLayout
            UiButtonRect again[4];
            UI::computeCameraButtonLayout(w, h, again);
            for (int i = 0; i < 4; ++i) {
                if (std::abs(buttons[i].x - again[i].x) > 1e-5f
                    || std::abs(buttons[i].y - again[i].y) > 1e-5f
                    || std::abs(buttons[i].w - again[i].w) > 1e-5f
                    || std::abs(buttons[i].h - again[i].h) > 1e-5f)
                    ok = fail("layout not deterministic");
            }
        }
        if (!UI::layoutFitsFramebuffer(0, 720) && !UI::layoutFitsFramebuffer(1280, 0)) {
            // expected false — already covered; just ensure no crash via compute
            UiButtonRect empty[4];
            UI::computeCameraButtonLayout(0, 0, empty);
        } else {
            ok = fail("zero framebuffer must not report fit");
        }
        if (!ok)
            return -1;
        std::cout << "UI layout tests: PASS" << std::endl;
    }

    // Batch 3: horror camera shake (production buildFrame + computeHorrorOffset).
    {
        auto fail = [](const char* msg) {
            std::cerr << "Horror camera test fail: " << msg << "\n";
            return false;
        };
        auto finiteMat = [](const glm::mat4& m) {
            for (int c = 0; c < 4; ++c)
                for (int r = 0; r < 4; ++r)
                    if (!std::isfinite(m[c][r]))
                        return false;
            return true;
        };
        bool ok = true;
        SceneBounds bounds{-10.0f, 10.0f, -10.0f, 10.0f};
        AppState st{};
        st.player.position = glm::vec3(1.0f, 0.0f, 3.0f);
        st.player.yawDeg = -90.0f;
        st.player.pitchDeg = 12.0f;
        st.cameraView = CameraViewMode::PerspectiveThirdPerson;
        st.horrorEnabled = false;
        const PlayerState playerSnap = st.player;

        CameraController::setElapsedTime(1.25f);
        CameraFrame normal = CameraController::buildFrame(st, bounds, 1280, 720);
        // C01 baseline recorded with horror off above.
        st.horrorEnabled = true;
        CameraFrame shaken = CameraController::buildFrame(st, bounds, 1280, 720);
        const float shakeDist = glm::length(shaken.renderPosition - normal.renderPosition);
        if (shakeDist < 1e-4f)
            ok = fail("C02 horror should offset camera from normal pose");

        // C03 changes over time
        CameraController::setElapsedTime(1.40f);
        CameraFrame shaken2 = CameraController::buildFrame(st, bounds, 1280, 720);
        if (glm::length(shaken2.renderPosition - shaken.renderPosition) < 1e-5f)
            ok = fail("C03 shake must change over time");

        // C04 bounded
        const float amp = CameraController::horrorShakeSettings().amplitudePersp;
        const float maxOff = CameraController::horrorShakeSettings().maxOffset;
        for (float t = 0.0f; t < 10.0f; t += 0.07f) {
            glm::vec3 o = CameraController::computeHorrorOffset(t, amp);
            if (glm::length(o) > maxOff + 1e-4f)
                ok = fail("C04 offset exceeded maxOffset");
        }

        // C05 / C06 player unchanged
        if (glm::length(st.player.position - playerSnap.position) > 1e-6f
            || std::abs(st.player.yawDeg - playerSnap.yawDeg) > 1e-6f
            || std::abs(st.player.pitchDeg - playerSnap.pitchDeg) > 1e-6f)
            ok = fail("C05/C06 PlayerState must stay unchanged");

        // C07 no accumulation: same time → same eye
        CameraController::setElapsedTime(2.0f);
        CameraFrame a = CameraController::buildFrame(st, bounds, 1280, 720);
        CameraFrame b = CameraController::buildFrame(st, bounds, 1280, 720);
        if (glm::length(a.renderPosition - b.renderPosition) > 1e-5f)
            ok = fail("C07 repeated frames at same time must not accumulate");

        // C08 off restores normal
        st.horrorEnabled = false;
        CameraController::setElapsedTime(1.25f);
        CameraFrame restored = CameraController::buildFrame(st, bounds, 1280, 720);
        if (glm::length(restored.renderPosition - normal.renderPosition) > 1e-4f)
            ok = fail("C08 horror off must match normal camera");

        // C09–C11 finite matrices all modes with horror on
        st.horrorEnabled = true;
        CameraController::setElapsedTime(3.1f);
        const CameraViewMode modes[] = {
            CameraViewMode::PerspectiveFirstPerson,
            CameraViewMode::PerspectiveThirdPerson,
            CameraViewMode::Top,
            CameraViewMode::Front,
            CameraViewMode::Side
        };
        for (CameraViewMode mode : modes) {
            st.cameraView = mode;
            CameraFrame f = CameraController::buildFrame(st, bounds, 1280, 720);
            if (!finiteMat(f.view) || !finiteMat(f.projection))
                ok = fail("C09-C11 camera matrices must stay finite");
        }

        // C12 / C13: baseline BEFORE override → override differs → release matches baseline
        st.cameraView = CameraViewMode::PerspectiveThirdPerson;
        st.horrorEnabled = true;
        const float c13Time = 1.37f;
        CameraController::setElapsedTime(c13Time);
        const PlayerState c13Player = st.player;
        const CameraViewMode c13View = st.cameraView;
        CameraFrame beforeOverride = CameraController::buildFrame(st, bounds, 1280, 720);

        FocusCameraPose pose{};
        pose.position = glm::vec3(4.0f, 2.0f, 4.0f);
        pose.target = glm::vec3(0.0f, 1.0f, 0.0f);
        CameraController::requestOverride(pose);
        CameraFrame duringOverride = CameraController::buildFrame(st, bounds, 1280, 720);
        if (glm::length(duringOverride.renderPosition - beforeOverride.renderPosition) < 0.05f)
            ok = fail("C12 override frame must differ from normal (pre-override) frame");

        CameraController::releaseOverride();
        // Identical elapsed time, player, fb, horror for baseline vs restored.
        st.player = c13Player;
        st.cameraView = c13View;
        st.horrorEnabled = true;
        CameraController::setElapsedTime(c13Time);
        CameraFrame afterRelease = CameraController::buildFrame(st, bounds, 1280, 720);
        if (glm::length(afterRelease.renderPosition - beforeOverride.renderPosition) > 1e-4f)
            ok = fail("C13 release must restore the pre-override normal camera");

        // C14: real Input::switchScene preserves horrorEnabled (restore SceneSystem after)
        {
            const SceneId sceneBefore = SceneSystem::activeScene().info.id;
            AppState sw{};
            sw.activeScene = SceneId::Scene1;
            sw.horrorEnabled = true;
            sw.cameraView = CameraViewMode::PerspectiveThirdPerson;
            sw.previousPerspective = CameraViewMode::PerspectiveThirdPerson;
            SceneSystem::setActiveScene(SceneId::Scene1);
            Input::switchScene(sw, SceneId::Scene2);
            if (!sw.horrorEnabled || sw.activeScene != SceneId::Scene2)
                ok = fail("C14 switchScene Scene1→2 must keep horrorEnabled");
            Input::switchScene(sw, SceneId::Scene1);
            if (!sw.horrorEnabled || sw.activeScene != SceneId::Scene1)
                ok = fail("C14 switchScene Scene2→1 must keep horrorEnabled");
            SceneSystem::setActiveScene(sceneBefore);
        }

        // C15 toggle drift
        st.cameraView = CameraViewMode::PerspectiveThirdPerson;
        st.player = playerSnap;
        st.horrorEnabled = false;
        CameraController::setElapsedTime(0.5f);
        CameraFrame base = CameraController::buildFrame(st, bounds, 1280, 720);
        for (int i = 0; i < 20; ++i) {
            st.horrorEnabled = !st.horrorEnabled;
            (void)CameraController::buildFrame(st, bounds, 1280, 720);
        }
        st.horrorEnabled = false;
        CameraFrame end = CameraController::buildFrame(st, bounds, 1280, 720);
        if (glm::length(end.renderPosition - base.renderPosition) > 1e-4f)
            ok = fail("C15 toggles must not leave permanent camera drift");
        if (glm::length(st.player.position - playerSnap.position) > 1e-6f)
            ok = fail("C15 player must not drift");

        CameraController::releaseOverride();
        if (!ok)
            return -1;
        std::cout << "Horror camera shake tests: PASS" << std::endl;
    }

    // Player + camera AABB collision (production Collision::* helpers).
    {
        auto fail = [](const char* msg) {
            std::cerr << "Collision test fail: " << msg << "\n";
            return false;
        };
        bool ok = true;

        SceneBounds room{-5.0f, 5.0f, -5.0f, 5.0f};
        std::vector<CollisionSolid> empty;
        std::vector<CollisionSolid> furniture;
        {
            CollisionSolid desk;
            desk.objectId = "test_desk";
            desk.world.min = glm::vec3(-0.5f, 0.0f, -0.5f);
            desk.world.max = glm::vec3(0.5f, 1.0f, 0.5f);
            furniture.push_back(desk);
        }
        std::vector<CollisionSolid> wallOnly;
        {
            CollisionSolid wall;
            wall.objectId = "wall_slab_+Z";
            wall.architecture = true;
            wall.world.min = glm::vec3(-5.0f, -1.0f, 4.7f);
            wall.world.max = glm::vec3(5.0f, 3.0f, 5.3f);
            wallOnly.push_back(wall);
        }

        // P01: free movement with no obstacle
        {
            PlayerState p{};
            p.position = glm::vec3(0.0f, 0.0f, 0.0f);
            p.moveSpeed = 2.0f;
            p.yawDeg = -90.0f; // faces -Z
            Collision::movePlayer(p, glm::vec3(0.0f, 0.0f, -1.0f), 0.5f, room, empty);
            if (std::abs(p.position.z + 1.0f) > 1e-3f)
                ok = fail("P01 free move should travel moveSpeed*dt");
        }

        // P02: blocked by solid furniture
        {
            PlayerState p{};
            p.position = glm::vec3(0.0f, 0.0f, 1.2f);
            p.moveSpeed = 3.0f;
            const glm::vec3 before = p.position;
            Collision::movePlayer(p, glm::vec3(0.0f, 0.0f, -1.0f), 1.0f, room, furniture);
            if (p.position.z < 0.75f)
                ok = fail("P02 should stop before desk");
            if (p.position.z >= before.z - 1e-4f)
                ok = fail("P02 should still move toward desk until contact");
        }

        // P03: blocked by wall slab
        {
            PlayerState p{};
            p.position = glm::vec3(0.0f, 0.0f, 4.0f);
            p.moveSpeed = 5.0f;
            Collision::movePlayer(p, glm::vec3(0.0f, 0.0f, 1.0f), 1.0f, room, wallOnly);
            if (p.position.z > 4.55f)
                ok = fail("P03 wall must block +Z motion");
        }

        // P04: slide along obstacle (Z blocked, X free)
        {
            PlayerState p{};
            p.position = glm::vec3(-1.2f, 0.0f, 0.0f);
            p.moveSpeed = 2.0f;
            // Move toward +X and into desk (+Z component into box from side)
            Collision::movePlayer(p, glm::normalize(glm::vec3(1.0f, 0.0f, 0.0f)), 0.5f, room, furniture);
            if (p.position.x <= -1.2f + 0.1f)
                ok = fail("P04 slide along X should advance");
            PlayerState into{};
            into.position = glm::vec3(0.0f, 0.0f, 1.2f);
            into.moveSpeed = 2.0f;
            const float z0 = into.position.z;
            Collision::movePlayer(into, glm::normalize(glm::vec3(1.0f, 0.0f, -1.0f)), 0.5f, room, furniture);
            if (into.position.x <= 0.1f)
                ok = fail("P04 diagonal: X component should slide");
            if (into.position.z < 0.7f)
                ok = fail("P04 diagonal: Z into desk should stay blocked");
            (void)z0;
        }

        // P05: diagonal cannot bypass by combining axes in one step
        {
            PlayerState p{};
            p.position = glm::vec3(0.0f, 0.0f, 1.2f);
            p.moveSpeed = 10.0f;
            Collision::movePlayer(p, glm::normalize(glm::vec3(1.0f, 0.0f, -1.0f)), 0.2f, room, furniture);
            if (Collision::playerOverlapsSolids(Collision::playerAabbAt(p.position), furniture))
                ok = fail("P05 diagonal must not end inside desk");
        }

        // P06: large deltaTime cannot tunnel through thin wall
        {
            std::vector<CollisionSolid> thin;
            CollisionSolid w;
            w.objectId = "thin";
            w.world.min = glm::vec3(-2.0f, 0.0f, -0.05f);
            w.world.max = glm::vec3(2.0f, 2.0f, 0.05f);
            thin.push_back(w);
            PlayerState p{};
            p.position = glm::vec3(0.0f, 0.0f, 1.0f);
            p.moveSpeed = 20.0f; // would jump ~4 units in one frame without subdivision
            Collision::movePlayer(p, glm::vec3(0.0f, 0.0f, -1.0f), 0.2f, room, thin);
            if (p.position.z < -0.2f)
                ok = fail("P06 must not tunnel past thin obstacle");
        }

        // P07: floor / overhead boxes do not block walking (height band / classification)
        {
            std::vector<CollisionSolid> floorLike;
            // Pure floor under feet — max.y below player band start after classification;
            // here we test raw overlap helper: a floor at y<-0.05 with no vertical overlap
            CollisionSolid floorBox;
            floorBox.objectId = "floor";
            floorBox.world.min = glm::vec3(-2.0f, -1.0f, -2.0f);
            floorBox.world.max = glm::vec3(2.0f, -0.05f, 2.0f);
            floorLike.push_back(floorBox);
            CollisionSolid overhead;
            overhead.objectId = "ceiling_fixture";
            overhead.world.min = glm::vec3(-0.5f, 2.5f, -0.5f);
            overhead.world.max = glm::vec3(0.5f, 3.0f, 0.5f);
            floorLike.push_back(overhead);

            PlayerState p{};
            p.position = glm::vec3(0.0f, 0.0f, 0.0f);
            p.moveSpeed = 2.0f;
            Collision::movePlayer(p, glm::vec3(0.0f, 0.0f, -1.0f), 0.5f, room, floorLike);
            // Floor AABB overlaps player feet (y=0..1.7 vs floor max -0.05) — NO overlap in Y.
            // Overhead min y=2.5 > player max y=1.7 — no overlap.
            if (std::abs(p.position.z + 1.0f) > 1e-3f)
                ok = fail("P07 floor/overhead must not block XZ walk");
        }

        // P08: both scene spawns clear; Scene2 must include furniture (not only 4 slabs)
        Collision::rebuildSolids(SceneSystem::scene1());
        if (!Collision::isSpawnClear(SceneSystem::scene1().info.playerSpawn, Collision::solids()))
            ok = fail("P08 Scene1 spawn overlaps a solid");
        const size_t scene1SolidCount = Collision::solids().size();
        if (Collision::countFurnitureSolids() < 1)
            ok = fail("P08 Scene1 expected furniture solids");

        Collision::rebuildSolids(SceneSystem::scene2());
        if (!Collision::isSpawnClear(SceneSystem::scene2().info.playerSpawn, Collision::solids()))
            ok = fail("P08 Scene2 spawn overlaps a solid");
        const size_t scene2SolidCount = Collision::solids().size();
        const int scene2Furniture = Collision::countFurnitureSolids();
        if (scene2Furniture < 3)
            ok = fail("P08 Scene2 must include major furniture collision (not slabs only)");
        // Walkable route near spawn: short free move must advance
        {
            PlayerState walk{};
            walk.position = SceneSystem::scene2().info.playerSpawn;
            walk.moveSpeed = 2.0f;
            const glm::vec3 before = walk.position;
            Collision::movePlayer(walk, glm::vec3(0.0f, 0.0f, -1.0f), 0.25f,
                                  SceneSystem::scene2().info.bounds, Collision::solids());
            if (glm::length(glm::vec2(walk.position.x - before.x, walk.position.z - before.z)) < 0.15f)
                ok = fail("P08 Scene2 spawn must have a walkable route");
            // At least one furniture solid near room center (operating table / cabinets)
            bool furnitureNearCenter = false;
            const glm::vec3 center(
                0.5f * (SceneSystem::scene2().info.bounds.minX + SceneSystem::scene2().info.bounds.maxX),
                walk.position.y + 0.8f,
                0.5f * (SceneSystem::scene2().info.bounds.minZ + SceneSystem::scene2().info.bounds.maxZ));
            for (const CollisionSolid& s : Collision::solids()) {
                if (s.architecture)
                    continue;
                const glm::vec3 c = s.world.center();
                if (glm::length(glm::vec2(c.x - center.x, c.z - center.z)) < 2.5f) {
                    furnitureNearCenter = true;
                    break;
                }
            }
            if (!furnitureNearCenter)
                ok = fail("P08 Scene2 expected furniture near room center");
        }

        // P09: switching rebuild selects different / scene-specific solids
        Collision::rebuildSolids(SceneSystem::scene1());
        if (Collision::solids().size() != scene1SolidCount)
            ok = fail("P09 Scene1 rebuild must restore Scene1 solids");
        Collision::rebuildSolids(SceneSystem::scene2());
        if (Collision::solids().size() != scene2SolidCount)
            ok = fail("P09 Scene2 rebuild must restore Scene2 solids");
        // At least wall slabs exist in both
        if (Collision::solids().size() < 4)
            ok = fail("P09 expected at least 4 wall slabs");

        // P10: cutaway-hidden walls still collide (architecture slabs present regardless of camera)
        {
            bool foundArch = false;
            for (const CollisionSolid& s : Collision::solids()) {
                if (s.architecture) {
                    foundArch = true;
                    break;
                }
            }
            if (!foundArch)
                ok = fail("P10 architecture wall slabs missing");
            // Simulate Top cutaway: rebuild still keeps slabs — movement blocked at +Z wall
            Collision::rebuildSolids(SceneSystem::scene1());
            PlayerState p{};
            p.position = glm::vec3(0.0f, -1.0f, SceneSystem::scene1().info.bounds.maxZ - 0.5f);
            p.moveSpeed = 8.0f;
            const float zBefore = p.position.z;
            Collision::movePlayer(p, glm::vec3(0.0f, 0.0f, 1.0f), 1.0f,
                                  SceneSystem::scene1().info.bounds, Collision::solids());
            if (p.position.z > zBefore + 0.45f)
                ok = fail("P10 wall slab must still block even if cutaway would hide mesh");
        }

        // Hena bnemshi waypoint be nafs movePlayer beta3 el game, mesh teleport lel target.
        auto walkTo = [](PlayerState& p, const glm::vec3& destination,
                         const SceneBounds& bounds, const std::vector<CollisionSolid>& boxes) {
            glm::vec3 delta = destination - p.position;
            delta.y = 0.0f;
            const float distance = glm::length(delta);
            if (distance > 0.001f)
                Collision::movePlayer(p, delta / distance, distance / p.moveSpeed, bounds, boxes);
            return glm::length(glm::vec2(p.position.x - destination.x,
                                          p.position.z - destination.z)) < 0.10f;
        };

        // P11-P14: compound U, valid/narrow passages, and diagonal entry.
        {
            SceneBounds testRoom{-4.0f, 4.0f, -4.0f, 4.0f};
            auto box = [](const char* id, float x0, float x1, float z0, float z1) {
                CollisionSolid s;
                s.objectId = id;
                s.world.min = glm::vec3(x0, -0.1f, z0);
                s.world.max = glm::vec3(x1, 2.0f, z1);
                return s;
            };
            std::vector<CollisionSolid> u = {
                box("u_left", -1.0f, -0.5f, -1.0f, 1.0f),
                box("u_right", 0.5f, 1.0f, -1.0f, 1.0f),
                box("u_back", -1.0f, 1.0f, -1.0f, -0.5f),
            };
            PlayerState p{};
            p.position = glm::vec3(0.0f, 0.0f, 2.0f);
            p.moveSpeed = 2.0f;
            if (!walkTo(p, glm::vec3(0.0f, 0.0f, 0.0f), testRoom, u))
                ok = fail("P11 U opening should admit player");
            Collision::movePlayer(p, glm::vec3(0, 0, -1), 1.0f, testRoom, u);
            if (p.position.z < -0.3f)
                ok = fail("P11 solid U back should block player");
            p.position = glm::vec3(2.0f, 0.0f, 0.0f);
            Collision::movePlayer(p, glm::vec3(-1, 0, 0), 1.0f, testRoom, u);
            if (p.position.x < 1.2f)
                ok = fail("P11 solid U side should block player");

            std::vector<CollisionSolid> wide = {
                box("left", -1.0f, -0.4f, -1.0f, 1.0f),
                box("right", 0.4f, 1.0f, -1.0f, 1.0f),
            };
            p.position = glm::vec3(0.0f, 0.0f, 2.0f);
            if (!walkTo(p, glm::vec3(0.0f, 0.0f, -2.0f), testRoom, wide))
                ok = fail("P12 measured 0.8-wide passage should be traversable");
            std::vector<CollisionSolid> narrow = {
                box("left", -1.0f, -0.22f, -1.0f, 1.0f),
                box("right", 0.22f, 1.0f, -1.0f, 1.0f),
            };
            p.position = glm::vec3(0.0f, 0.0f, 2.0f);
            Collision::movePlayer(p, glm::vec3(0, 0, -1), 2.0f, testRoom, narrow);
            if (p.position.z < 1.0f || Collision::playerOverlapsSolids(Collision::playerAabbAt(p.position), narrow))
                ok = fail("P13 0.44-wide passage must remain blocked");
            p.position = glm::vec3(0.5f, 0.0f, 2.0f);
            Collision::movePlayer(p, glm::normalize(glm::vec3(-1, 0, -1)), 0.3f, testRoom, wide);
            if (!walkTo(p, glm::vec3(p.position.x, 0.0f, -2.0f), testRoom, wide))
                ok = fail("P14 diagonal entry must slide into valid passage");
        }

        // P15-P17: production Scene 1 solids. North reception opening is at Z 1.00..2.157.
        Collision::rebuildSolids(SceneSystem::scene1());
        const std::vector<CollisionSolid> scene1Boxes = Collision::solids();
        int receptionParts = 0;
        for (const CollisionSolid& s : scene1Boxes) {
            if (s.objectId == "reception_cube_001")
                ok = fail("P15 coarse reception collider must be absent");
            if (s.objectId.find("reception_cube_001#") == 0)
                ++receptionParts;
        }
        if (receptionParts != 7)
            ok = fail("P15 expected seven reception sections");
        // Recreate the former one-box result from the actual loaded reception mesh.
        for (const SceneObject& object : SceneSystem::scene1().info.objects) {
            if (object.id != "reception_cube_001")
                continue;
            CollisionSolid oldReception;
            oldReception.objectId = object.id;
            oldReception.world = Collision::computeObjectWorldAabb(SceneSystem::scene1(), object);
            PlayerState oldRoute{};
            oldRoute.position = glm::vec3(-3.0f, -1.0f, 1.70f);
            oldRoute.moveSpeed = 2.0f;
            Collision::movePlayer(oldRoute, glm::vec3(-1, 0, 0), 1.5f,
                                  SceneSystem::scene1().info.bounds, {oldReception});
            if (oldRoute.position.x < -3.3f)
                ok = fail("P15 former reception object AABB should reproduce blocked opening");
            break;
        }
        {
            const SceneBounds& bounds = SceneSystem::scene1().info.bounds;
            PlayerState p{};
            p.position = glm::vec3(-3.0f, -1.0f, 1.70f);
            p.moveSpeed = 2.0f;
            if (!Collision::isSpawnClear(p.position, scene1Boxes)
                || !walkTo(p, glm::vec3(-6.0f, -1.0f, 1.70f), bounds, scene1Boxes)
                || !walkTo(p, glm::vec3(-6.0f, -1.0f, 0.0f), bounds, scene1Boxes)
                || !walkTo(p, glm::vec3(-6.0f, -1.0f, -1.7f), bounds, scene1Boxes)
                || !walkTo(p, glm::vec3(-6.0f, -1.0f, 0.0f), bounds, scene1Boxes)
                || !walkTo(p, glm::vec3(-6.0f, -1.0f, 1.70f), bounds, scene1Boxes)
                || !walkTo(p, glm::vec3(-3.0f, -1.0f, 1.70f), bounds, scene1Boxes))
                ok = fail("P16 reception entry, interior, and return route");
            p.position = glm::vec3(-3.0f, -1.0f, 0.0f);
            Collision::movePlayer(p, glm::vec3(-1, 0, 0), 1.0f, bounds, scene1Boxes);
            if (p.position.x < -3.3f)
                ok = fail("P17 solid reception center must block player");
            p.position = glm::vec3(-3.0f, -1.0f, 3.0f);
            Collision::movePlayer(p, glm::vec3(-1, 0, 0), 1.0f, bounds, scene1Boxes);
            if (p.position.x < -3.3f)
                ok = fail("P17 solid reception wing must block player");
            // P26: the apparent front-side gap in Ahmed's second screenshot is counter.
            p.position = glm::vec3(-3.0f, -1.0f, -2.0f);
            Collision::movePlayer(p, glm::vec3(-1, 0, 0), 1.0f, bounds, scene1Boxes);
            if (p.position.x < -3.3f)
                ok = fail("P26 front counter bridge must block outside-to-inside");
            p.position = glm::vec3(-6.0f, -1.0f, -2.0f);
            Collision::movePlayer(p, glm::vec3(1, 0, 0), 1.0f, bounds, scene1Boxes);
            if (p.position.x > -5.75f)
                ok = fail("P26 front counter bridge must block inside-to-outside");
        }

        // P23: enter from the real spawn, then walk past the counter to the receptionist chair.
        {
            const SceneBounds& bounds = SceneSystem::scene1().info.bounds;
            PlayerState p{};
            p.position = SceneSystem::scene1().info.playerSpawn;
            p.moveSpeed = 2.0f;
            if (!walkTo(p, glm::vec3(-3.0f, -1.0f, 7.0f), bounds, scene1Boxes)
                || !walkTo(p, glm::vec3(-3.0f, -1.0f, 1.70f), bounds, scene1Boxes)
                || !walkTo(p, glm::vec3(-6.0f, -1.0f, 1.70f), bounds, scene1Boxes)
                || !walkTo(p, glm::vec3(-6.0f, -1.0f, 0.0f), bounds, scene1Boxes)
                || !walkTo(p, glm::vec3(-8.0f, -1.0f, 0.0f), bounds, scene1Boxes)
                || !walkTo(p, glm::vec3(-8.0f, -1.0f, 1.13f), bounds, scene1Boxes)
                || !walkTo(p, glm::vec3(-7.6f, -1.0f, 1.13f), bounds, scene1Boxes))
                ok = fail("P23 spawn-to-receptionist-chair route");
        }
        // P24: Ahmed's logged position faces the south-back opening in the OBJ.
        {
            const SceneBounds& bounds = SceneSystem::scene1().info.bounds;
            PlayerState p{};
            p.position = glm::vec3(-8.25859f, -1.0f, -4.54974f);
            p.moveSpeed = 2.0f;
            if (!Collision::isSpawnClear(p.position, scene1Boxes)
                || !walkTo(p, glm::vec3(-8.25859f, -1.0f, -2.5f), bounds, scene1Boxes)
                || !walkTo(p, glm::vec3(-8.25859f, -1.0f, -1.3f), bounds, scene1Boxes)
                || !walkTo(p, glm::vec3(-7.6f, -1.0f, -1.3f), bounds, scene1Boxes)
                || !walkTo(p, glm::vec3(-8.25859f, -1.0f, -1.3f), bounds, scene1Boxes)
                || !walkTo(p, glm::vec3(-8.25859f, -1.0f, -4.54974f), bounds, scene1Boxes))
                ok = fail("P24 logged south reception opening and chair route");
            p.position = glm::vec3(-7.0f, -1.0f, -4.55f);
            Collision::movePlayer(p, glm::vec3(0, 0, 1), 1.0f, bounds, scene1Boxes);
            if (p.position.z > -4.45f)
                ok = fail("P25 solid east section beside south opening");
        }

        // P18-P19: actual loaded Dr Room node solids, beside and into the operating furniture.
        Collision::rebuildSolids(SceneSystem::scene2());
        const std::vector<CollisionSolid> scene2Boxes = Collision::solids();
        // C10: vertical separation lets the player pass beneath node 11 while
        // its overhead mesh remains a third-person camera blocker.
        const CollisionSolid* node11Overhead = nullptr;
        for (const CollisionSolid& s : scene2Boxes) {
            if (s.objectId == "dr_room_node_11_mesh_0") {
                node11Overhead = &s;
                break;
            }
        }
        if (!node11Overhead) {
            ok = fail("C10 Dr Room overhead camera solid missing");
        } else {
            const glm::vec3 focus(2.7f, 1.4f, -2.1f);
            const glm::vec3 desiredEye(2.7f, 3.5f, -3.0f);
            float tHit = 1.0f;
            if (Collision::playerOverlapsSolids(Collision::playerAabbAt(glm::vec3(2.7f, 0.0f, -2.1f)),
                                                {*node11Overhead})
                || !Collision::segmentHitsAabb(focus, desiredEye, node11Overhead->world, tHit)
                || Collision::pointInsideAabb(
                    Collision::resolveThirdPersonEye(focus, desiredEye, scene2Boxes),
                    node11Overhead->world))
                ok = fail("C10 overhead must spare player but block camera");
        }
        {
            const SceneBounds& bounds = SceneSystem::scene2().info.bounds;
            PlayerState p{};
            p.position = SceneSystem::scene2().info.playerSpawn;
            p.moveSpeed = 2.0f;
            if (!walkTo(p, glm::vec3(-2.7f, 0.0f, 0.0f), bounds, scene2Boxes)
                || !walkTo(p, glm::vec3(-2.7f, 0.0f, 1.7f), bounds, scene2Boxes)
                || !walkTo(p, glm::vec3(-2.7f, 0.0f, 0.0f), bounds, scene2Boxes))
                ok = fail("P18 Dr Room route beside furniture should stay open");
            p.position = SceneSystem::scene2().info.playerSpawn;
            if (!walkTo(p, glm::vec3(2.7f, 0.0f, 0.0f), bounds, scene2Boxes))
                ok = fail("P19 setup route to operating furniture");
            if (!walkTo(p, glm::vec3(2.7f, 0.0f, -2.10f), bounds, scene2Boxes))
                ok = fail("P22 clear floor beneath Dr Room overhead mesh");
            Collision::movePlayer(p, glm::vec3(0, 0, -1), 1.5f, bounds, scene2Boxes);
            if (p.position.z < -2.25f)
                ok = fail("P19 operating furniture must block movement");
        }

        // P20: the reachable inner reception positions satisfy production interaction distance/angle.
        {
            PlayerState p{};
            p.position = glm::vec3(-6.0f, -1.0f, -1.7f);
            p.yawDeg = 0.0f;
            const int phone = Interaction::findNearestEligible(SceneSystem::scene1().info, p);
            if (phone < 0 || SceneSystem::scene1().info.objects[phone].id != InteractiveProps::PHONE_HANDSET_ID)
                ok = fail("P20 phone should be accessible inside reception");
            p.position = glm::vec3(-6.0f, -1.0f, 0.0f);
            const int monitor = Interaction::findNearestEligible(SceneSystem::scene1().info, p);
            if (monitor < 0 || SceneSystem::scene1().info.objects[monitor].id != InteractiveProps::MONITOR_ID)
                ok = fail("P20 monitor should be accessible inside reception");

            p.position = SceneSystem::scene1().info.playerSpawn;
            p.moveSpeed = 2.0f;
            p.yawDeg = 180.0f; // face the west wall after walking to the doorway
            if (!walkTo(p, glm::vec3(-8.0f, -1.0f, 7.0f),
                        SceneSystem::scene1().info.bounds, scene1Boxes))
                ok = fail("P20 route to west door");
            const int door = Interaction::findNearestEligible(SceneSystem::scene1().info, p);
            if (door < 0 || SceneSystem::scene1().info.objects[door].id != "door_cube_013")
                ok = fail("P20 west door interaction should be reachable");
            if (!walkTo(p, glm::vec3(-8.0f, -1.0f, 5.8f),
                        SceneSystem::scene1().info.bounds, scene1Boxes))
                ok = fail("P20 route to fan switch");
            const int fanSwitch = Interaction::findNearestEligible(SceneSystem::scene1().info, p);
            if (fanSwitch < 0 || SceneSystem::scene1().info.objects[fanSwitch].id != "fan_switch")
                ok = fail("P20 fan switch interaction should be reachable");
        }
        // P21: both waiting-room chair rows leave a walkable strip beside their tables.
        {
            const SceneBounds& bounds = SceneSystem::scene1().info.bounds;
            PlayerState p{};
            p.moveSpeed = 2.0f;
            p.position = glm::vec3(6.0f, -1.0f, 0.64f);
            if (!walkTo(p, glm::vec3(2.0f, -1.0f, 0.64f), bounds, scene1Boxes)
                || !walkTo(p, glm::vec3(6.0f, -1.0f, 0.64f), bounds, scene1Boxes))
                ok = fail("P21 first waiting chair/table strip");
            p.position = glm::vec3(6.0f, -1.0f, 6.78f);
            if (!walkTo(p, glm::vec3(2.0f, -1.0f, 6.78f), bounds, scene1Boxes)
                || !walkTo(p, glm::vec3(6.0f, -1.0f, 6.78f), bounds, scene1Boxes))
                ok = fail("P21 second waiting chair/table strip");
        }
        std::cout << "Collision route tests P11-P26: " << (ok ? "PASS" : "FAIL") << std::endl;

        // C01: TP retains distance in open space
        {
            Collision::rebuildSolids(SceneSystem::scene1());
            // Use empty solids for open-space distance check
            PlayerState pl{};
            pl.position = glm::vec3(0.0f, -1.0f, 0.0f);
            pl.yawDeg = -90.0f;
            pl.pitchDeg = 0.0f;
            glm::vec3 eye{}, tgt{};
            CameraController::computeThirdPersonEyeTarget(pl, eye, tgt);
            const float want = glm::length(eye - tgt);
            const glm::vec3 resolved = Collision::resolveThirdPersonEye(tgt, eye, empty);
            if (std::abs(glm::length(resolved - tgt) - want) > 1e-3f)
                ok = fail("C01 open space should keep TP distance");
        }

        // C02 / C03: wall shortens then restores
        {
            glm::vec3 focus(0.0f, 1.4f, 0.0f);
            glm::vec3 desired(0.0f, 1.4f, 3.5f);
            glm::vec3 blocked = Collision::resolveThirdPersonEye(focus, desired, wallOnly);
            // wall at z~5 — desired at z=3.5 may not hit; place wall between
            std::vector<CollisionSolid> midWall;
            CollisionSolid w;
            w.world.min = glm::vec3(-2.0f, 0.0f, 1.5f);
            w.world.max = glm::vec3(2.0f, 3.0f, 1.8f);
            w.architecture = true;
            midWall.push_back(w);
            blocked = Collision::resolveThirdPersonEye(focus, desired, midWall);
            const float blockedDist = glm::length(blocked - focus);
            if (blockedDist >= 3.4f)
                ok = fail("C02 obstructed TP must shorten");
            const glm::vec3 restored = Collision::resolveThirdPersonEye(focus, desired, empty);
            if (std::abs(glm::length(restored - focus) - 3.5f) > 1e-3f)
                ok = fail("C03 clearing obstacle restores distance");
        }

        // C04: close-wall / zero-space fallback — eye must stay OUTSIDE all solids
        {
            auto outsideAll = [](const glm::vec3& p, const std::vector<CollisionSolid>& boxes) {
                for (const CollisionSolid& s : boxes) {
                    if (s.world.valid() && Collision::pointInsideAabb(p, s.world))
                        return false;
                }
                return true;
            };
            auto eyeOk = [&](const glm::vec3& eye, const glm::vec3& focus,
                             const std::vector<CollisionSolid>& boxes, const char* tag) {
                if (!std::isfinite(eye.x) || !std::isfinite(eye.y) || !std::isfinite(eye.z))
                    return fail(tag);
                if (!outsideAll(eye, boxes))
                    return fail(tag);
                if (glm::length(eye - focus) < 1e-4f)
                    return fail(tag);
                const glm::mat4 view = glm::lookAt(eye, focus, glm::vec3(0.0f, 1.0f, 0.0f));
                for (int c = 0; c < 4; ++c)
                    for (int r = 0; r < 4; ++r)
                        if (!std::isfinite(view[c][r]))
                            return fail(tag);
                return true;
            };

            std::vector<CollisionSolid> close;
            CollisionSolid w;
            w.objectId = "c04_wall";
            w.world.min = glm::vec3(-2.0f, 0.0f, 0.2f);
            w.world.max = glm::vec3(2.0f, 3.0f, 0.5f);
            close.push_back(w);
            const glm::vec3 desired(0.0f, 1.4f, 3.5f);

            // A: Focus Z=0, wall Z=0.20–0.50 — normal first-hit safeMax
            {
                glm::vec3 focus(0.0f, 1.4f, 0.0f);
                glm::vec3 eye = Collision::resolveThirdPersonEye(focus, desired, close);
                if (!eyeOk(eye, focus, close, "C04A eye unsafe at focus Z=0"))
                    ok = false;
                const float eyeDist = glm::length(eye - focus);
                const float safeMax = 0.2f - Collision::cameraSettings().safetyMargin;
                if (eyeDist > std::max(0.0f, safeMax) + 1e-3f)
                    ok = fail("C04A eye distance must not exceed collision-safe max");
                std::cout << "C04A eye=(" << eye.x << "," << eye.y << "," << eye.z << ")\n";
            }

            // B: Focus Z=0.1995 — old 0.001 fallback put eye at 0.2005 inside wall
            {
                glm::vec3 focus(0.0f, 1.4f, 0.1995f);
                glm::vec3 eye = Collision::resolveThirdPersonEye(focus, desired, close);
                if (!eyeOk(eye, focus, close, "C04B eye unsafe at focus Z=0.1995"))
                    ok = false;
                std::cout << "C04B eye=(" << eye.x << "," << eye.y << "," << eye.z << ")\n";
            }

            // C: Focus Z=0.35 inside the wall
            {
                glm::vec3 focus(0.0f, 1.4f, 0.35f);
                glm::vec3 eye = Collision::resolveThirdPersonEye(focus, desired, close);
                if (!eyeOk(eye, focus, close, "C04C eye unsafe with focus inside wall"))
                    ok = false;
                std::cout << "C04C eye=(" << eye.x << "," << eye.y << "," << eye.z << ")\n";
            }

            // D: Identical focus and desired eye
            {
                glm::vec3 focus(0.0f, 1.4f, 0.0f);
                glm::vec3 eye = Collision::resolveThirdPersonEye(focus, focus, close);
                if (!eyeOk(eye, focus, close, "C04D coincident focus/desired must separate safely"))
                    ok = false;
                std::cout << "C04D eye=(" << eye.x << "," << eye.y << "," << eye.z << ")\n";
            }

            // E: Horror offset then production re-clamp near the same wall
            {
                glm::vec3 focus(0.0f, 1.4f, 0.0f);
                glm::vec3 safeEye = Collision::resolveThirdPersonEye(focus, desired, close);
                glm::vec3 shaken = safeEye + CameraController::computeHorrorOffset(2.5f, 0.088f);
                glm::vec3 reclamped = Collision::resolveThirdPersonEye(focus, shaken, close);
                if (!eyeOk(reclamped, focus, close, "C04E horror re-clamp eye unsafe"))
                    ok = false;
                std::cout << "C04E eye=(" << reclamped.x << "," << reclamped.y << "," << reclamped.z << ")\n";
            }

            // F: Extra solid blocks the simple opposite-boom fallback
            {
                std::vector<CollisionSolid> dual = close;
                CollisionSolid back;
                back.objectId = "c04_back_blocker";
                // Hena el extra box bey2fel awwel fallback candidate 3and Z=0.1495.
                back.world.min = glm::vec3(-2.0f, 0.0f, -0.30f);
                back.world.max = glm::vec3(2.0f, 3.0f, 0.18f);
                dual.push_back(back);
                glm::vec3 focus(0.0f, 1.4f, 0.1995f);
                const glm::vec3 preferred = focus - glm::vec3(0.0f, 0.0f, Collision::cameraSettings().lookAtEpsilon);
                if (!Collision::pointInsideAabb(preferred, back.world))
                    ok = fail("C04F extra box must obstruct first fallback candidate");
                glm::vec3 eye = Collision::resolveThirdPersonEye(focus, desired, dual);
                if (!eyeOk(eye, focus, dual, "C04F eye unsafe when opposite fallback blocked"))
                    ok = false;
                if (glm::length(eye - preferred) < 1e-4f)
                    ok = fail("C04F resolver accepted the obstructed fallback candidate");
                std::cout << "C04F eye=(" << eye.x << "," << eye.y << "," << eye.z << ")\n";
            }
        }

        // C04G: real perspective frames must use a valid up when an inside focus exits vertically.
        {
            auto frameValid = [&](const CameraFrame& frame, const glm::vec3& focus,
                                  const std::vector<CollisionSolid>& boxes, const char* tag) {
                for (const CollisionSolid& solid : boxes)
                    if (Collision::pointInsideAabb(frame.renderPosition, solid.world))
                        return fail(tag);
                const glm::vec3 viewDirection = focus - frame.renderPosition;
                if (glm::dot(viewDirection, viewDirection) < 1e-8f)
                    return fail(tag);
                for (int c = 0; c < 4; ++c)
                    for (int r = 0; r < 4; ++r)
                        if (!std::isfinite(frame.view[c][r]) || !std::isfinite(frame.projection[c][r]))
                            return fail(tag);
                const glm::vec3 cameraUp = glm::vec3(glm::inverse(frame.view)[1]);
                if (!std::isfinite(cameraUp.x) || !std::isfinite(cameraUp.y) || !std::isfinite(cameraUp.z)
                    || !(glm::dot(cameraUp, cameraUp) > 0.5f))
                    return fail(tag);
                if (std::abs(glm::dot(glm::normalize(viewDirection), glm::normalize(cameraUp))) > 0.1f)
                    return fail(tag);
                return true;
            };
            AppState st{};
            st.player.position = glm::vec3(0.0f);
            st.player.yawDeg = -90.0f;
            st.player.pitchDeg = 0.0f;
            st.cameraView = CameraViewMode::PerspectiveThirdPerson;
            st.horrorEnabled = false;
            const glm::vec3 focus = st.player.position
                + glm::vec3(0.0f, CameraController::thirdPersonSettings().lookAtHeight, 0.0f);
            for (int direction = 0; direction < 2; ++direction) {
                CollisionSolid shelf;
                shelf.objectId = "test_horizontal_shelf";
                shelf.world.min = glm::vec3(-2.0f, direction == 0 ? 1.20f : 1.38f, -2.0f);
                shelf.world.max = glm::vec3(2.0f, direction == 0 ? 1.42f : 1.60f, 2.0f);
                std::vector<CollisionSolid> shelfOnly{ shelf };
                Collision::replaceSolidsForTest(shelfOnly);
                CameraFrame frame = CameraController::buildFrame(st, SceneSystem::scene1().info.bounds, 1280, 720);
                if (!frameValid(frame, focus, shelfOnly, "C04G horizontal-solid perspective frame invalid"))
                    ok = false;
                if (direction == 0 && frame.renderPosition.y <= focus.y)
                    ok = fail("C04G expected eye above focus");
                if (direction == 1 && frame.renderPosition.y >= focus.y)
                    ok = fail("C04G expected eye below focus");
                std::cout << "C04G " << (direction == 0 ? "above" : "below")
                          << " eyeY=" << frame.renderPosition.y << "\n";
            }
            // Pitch 88 degrees is nearly parallel to world up, through the real FP camera path.
            Collision::replaceSolidsForTest(empty);
            st.cameraView = CameraViewMode::PerspectiveFirstPerson;
            st.player.pitchDeg = 88.0f;
            const glm::vec3 fpTarget = Player::eyePosition(st.player) + Player::lookDirection(st.player);
            CameraFrame nearVertical = CameraController::buildFrame(st, SceneSystem::scene1().info.bounds, 1280, 720);
            if (std::abs(glm::dot(Player::lookDirection(st.player), glm::vec3(0.0f, 1.0f, 0.0f))) < 0.999f)
                ok = fail("C04G FP fixture must be nearly parallel to world up");
            if (!frameValid(nearVertical, fpTarget, empty, "C04G near-parallel FP view invalid"))
                ok = false;
            std::cout << "C04G FP pitch=" << st.player.pitchDeg << " view=finite\n";
            Collision::rebuildSolids(SceneSystem::scene1());
        }

        // C05: FP uses collision-safe player (spawn clear + eye finite)
        {
            Collision::rebuildSolids(SceneSystem::scene1());
            AppState st{};
            st.player = {};
            st.player.position = SceneSystem::scene1().info.playerSpawn;
            st.cameraView = CameraViewMode::PerspectiveFirstPerson;
            st.horrorEnabled = false;
            CameraController::setElapsedTime(1.0f);
            CameraFrame fp = CameraController::buildFrame(st, SceneSystem::scene1().info.bounds, 1280, 720);
            if (!std::isfinite(fp.renderPosition.x))
                ok = fail("C05 FP eye must be finite");
        }

        // C06: fixed cameras unaffected — inject a huge blocker into Collision::solids
        {
            Collision::rebuildSolids(SceneSystem::scene1());
            AppState st{};
            st.player.position = SceneSystem::scene1().info.playerSpawn;
            st.horrorEnabled = false;
            CameraController::setElapsedTime(0.0f);

            st.cameraView = CameraViewMode::Top;
            CameraFrame topA = CameraController::buildFrame(st, g_scene1Render.viewBounds, 1280, 720);
            st.cameraView = CameraViewMode::Front;
            CameraFrame frontA = CameraController::buildFrame(st, g_scene1Render.viewBounds, 1280, 720);
            st.cameraView = CameraViewMode::Side;
            CameraFrame sideA = CameraController::buildFrame(st, g_scene1Render.viewBounds, 1280, 720);

            std::vector<CollisionSolid> blocked = Collision::solids();
            CollisionSolid filler;
            filler.objectId = "test_full_blocker";
            filler.world.min = g_scene1Render.viewBounds.min - glm::vec3(1.0f);
            filler.world.max = g_scene1Render.viewBounds.max + glm::vec3(1.0f);
            blocked.push_back(filler);
            Collision::replaceSolidsForTest(std::move(blocked));

            st.cameraView = CameraViewMode::Top;
            CameraFrame topB = CameraController::buildFrame(st, g_scene1Render.viewBounds, 1280, 720);
            st.cameraView = CameraViewMode::Front;
            CameraFrame frontB = CameraController::buildFrame(st, g_scene1Render.viewBounds, 1280, 720);
            st.cameraView = CameraViewMode::Side;
            CameraFrame sideB = CameraController::buildFrame(st, g_scene1Render.viewBounds, 1280, 720);

            if (glm::length(topA.renderPosition - topB.renderPosition) > 1e-3f
                || glm::length(frontA.renderPosition - frontB.renderPosition) > 1e-3f
                || glm::length(sideA.renderPosition - sideB.renderPosition) > 1e-3f)
                ok = fail("C06 fixed cameras must ignore perspective collision solids");
            if (topA.renderPosition.y < g_scene1Render.viewBounds.max.y)
                ok = fail("C06 Top camera must remain above the room");

            Collision::rebuildSolids(SceneSystem::scene1());
        }

        // C07: authored Scene1 door override pose preserved when eye is valid
        {
            Collision::rebuildSolids(SceneSystem::scene1());
            FocusCameraPose doorPose{};
            bool foundDoor = false;
            for (const SceneObject& obj : SceneSystem::scene1().info.objects) {
                if (obj.id == "door_cube_013") {
                    doorPose = obj.focusCamera;
                    foundDoor = true;
                    break;
                }
            }
            if (!foundDoor)
                ok = fail("C07 door_cube_013 focusCamera missing");

            AppState st{};
            st.player.position = SceneSystem::scene1().info.playerSpawn;
            st.cameraView = CameraViewMode::PerspectiveThirdPerson;
            const CameraViewMode before = st.cameraView;
            CameraController::requestOverride(doorPose);
            if (!CameraController::hasOverride())
                ok = fail("C07 override missing");
            CameraFrame framed = CameraController::buildFrame(st, SceneSystem::scene1().info.bounds, 1280, 720);
            if (!std::isfinite(framed.renderPosition.x))
                ok = fail("C07 door override frame invalid");
            // Authored eye must be kept (target may sit on wall slab — boom resolve must NOT collapse).
            if (glm::length(framed.renderPosition - doorPose.position) > 0.15f)
                ok = fail("C07 door authored eye must be preserved");
            CameraController::releaseOverride();
            if (CameraController::hasOverride())
                ok = fail("C07 release failed");
            st.cameraView = before;
            CameraFrame restored = CameraController::buildFrame(st, SceneSystem::scene1().info.bounds, 1280, 720);
            if (!std::isfinite(restored.renderPosition.x))
                ok = fail("C07 restored camera invalid");
        }

        // C08: horror shake does not accumulate; close-wall horror stays outside solid
        {
            AppState st{};
            st.player.position = glm::vec3(0.0f);
            st.player.yawDeg = -90.0f; // TP eye points toward the +Z wall behind the player
            st.cameraView = CameraViewMode::PerspectiveThirdPerson;
            st.horrorEnabled = false;
            CameraController::setElapsedTime(2.5f);
            const PlayerState playerBefore = st.player;

            // First prove the complete production horror frame moves the eye in open space.
            Collision::replaceSolidsForTest(empty);
            CameraFrame openBase = CameraController::buildFrame(st, SceneSystem::scene1().info.bounds, 1280, 720);
            st.horrorEnabled = true;
            CameraFrame openHorror = CameraController::buildFrame(st, SceneSystem::scene1().info.bounds, 1280, 720);
            if (glm::length(openHorror.renderPosition - openBase.renderPosition) < 1e-4f)
                ok = fail("C08 production horror frame must shake in open space");
            std::cout << "C08 open-space eye shift="
                      << glm::length(openHorror.renderPosition - openBase.renderPosition) << "\n";

            // Hena bn7ot 7eeta wara el player w bn3mel buildFrame bel horror sh8al.
            std::vector<CollisionSolid> close;
            CollisionSolid w;
            w.world.min = glm::vec3(-2.0f, 0.0f, 0.2f);
            w.world.max = glm::vec3(2.0f, 3.0f, 0.5f);
            close.push_back(w);
            Collision::replaceSolidsForTest(close);
            st.horrorEnabled = false;
            CameraFrame base = CameraController::buildFrame(st, SceneSystem::scene1().info.bounds, 1280, 720);
            st.horrorEnabled = true;
            CameraFrame h1 = CameraController::buildFrame(st, SceneSystem::scene1().info.bounds, 1280, 720);
            CameraFrame h2 = CameraController::buildFrame(st, SceneSystem::scene1().info.bounds, 1280, 720);
            if (Collision::pointInsideAabb(h1.renderPosition, w.world))
                ok = fail("C08 production horror eye entered close wall");
            std::cout << "C08 near-wall horror eye=(" << h1.renderPosition.x << ","
                      << h1.renderPosition.y << "," << h1.renderPosition.z << ")\n";
            for (int c = 0; c < 4; ++c)
                for (int r = 0; r < 4; ++r) {
                    if (!std::isfinite(h1.view[c][r]) || !std::isfinite(h1.projection[c][r]))
                        ok = fail("C08 production horror view invalid");
                    if (std::abs(h1.view[c][r] - h2.view[c][r]) > 1e-4f)
                        ok = fail("C08 identical time must not accumulate shake");
                }
            if (glm::length(h1.renderPosition - h2.renderPosition) > 1e-4f)
                ok = fail("C08 identical time must not accumulate eye shake");
            if (glm::length(st.player.position - playerBefore.position) > 1e-6f
                || st.player.yawDeg != playerBefore.yawDeg || st.player.pitchDeg != playerBefore.pitchDeg)
                ok = fail("C08 horror camera must not move or turn the player");
            st.horrorEnabled = false;
            CameraFrame back = CameraController::buildFrame(st, SceneSystem::scene1().info.bounds, 1280, 720);
            if (glm::length(back.renderPosition - base.renderPosition) > 1e-3f)
                ok = fail("C08 horror off must restore collision-safe pose");
            for (int c = 0; c < 4; ++c)
                for (int r = 0; r < 4; ++r)
                    if (std::abs(back.view[c][r] - base.view[c][r]) > 1e-4f)
                        ok = fail("C08 horror off must restore normal view");
            Collision::rebuildSolids(SceneSystem::scene1());
        }

        // C09: matrices finite for all modes with solids present
        {
            Collision::rebuildSolids(SceneSystem::scene1());
            AppState st{};
            st.player.position = SceneSystem::scene1().info.playerSpawn;
            st.horrorEnabled = true;
            CameraController::setElapsedTime(4.2f);
            const CameraViewMode modes[] = {
                CameraViewMode::Top, CameraViewMode::Front, CameraViewMode::Side,
                CameraViewMode::PerspectiveFirstPerson, CameraViewMode::PerspectiveThirdPerson
            };
            for (CameraViewMode mode : modes) {
                st.cameraView = mode;
                CameraFrame f = CameraController::buildFrame(st, g_scene1Render.viewBounds, 1280, 720);
                for (int r = 0; r < 4; ++r)
                    for (int c = 0; c < 4; ++c)
                        if (!std::isfinite(f.view[c][r]) || !std::isfinite(f.projection[c][r]))
                            ok = fail("C09 non-finite camera matrix");
            }
            CameraController::releaseOverride();
        }

        // Restore active Scene1 solids for gameplay.
        Collision::rebuildSolids(SceneSystem::scene1());
        SceneSystem::setActiveScene(SceneId::Scene1);

        if (!ok)
            return -1;
        std::cout << "Player/camera collision tests: PASS" << std::endl;
    }

    if (!UI::init()) {
        std::cerr << "UI shader/resources failed — aborting\n";
        return -1;
    }
    {
        std::cout << "Shader 'ui' linked=" << (UI::isReady() ? "yes" : "NO") << std::endl;
    }
    Audio::init(); // light jazz starts here; the game stays silent if audio is unavailable
    if (!InteractiveProps::initScreen())
        std::cerr << "Monitor screen textures failed — screen stays black\n";

Collision::rebuildSolids(SceneSystem::activeScene());

std::cout << "Ahmed collision ready. Controls: WASD, arrows, F1-F4 / buttons, 1/2 scenes, L weak/strong lighting (starts WEAK), H horror mode, Esc quit."
          << std::endl;

    CameraViewMode lastLoggedView = g_app.cameraView;
    // Set AVENGERS_COLLISION_DEBUG=1 in the VS debugger environment to name blocked boxes.
#ifdef _MSC_VER
    char collisionDebug[2] = {};
    size_t collisionDebugLength = 0;
    getenv_s(&collisionDebugLength, collisionDebug, sizeof(collisionDebug),
             "AVENGERS_COLLISION_DEBUG");
    Collision::setDiagnosticsEnabled(collisionDebugLength == 2 && collisionDebug[0] == '1');
#else
    const char* collisionDebug = std::getenv("AVENGERS_COLLISION_DEBUG");
    Collision::setDiagnosticsEnabled(collisionDebug && collisionDebug[0] == '1');
#endif
    float lastFrame = 0.0f;
    SceneId lastAudioScene = g_app.activeScene; // swoosh when this changes
    while (!glfwWindowShouldClose(window)) {
        const float currentFrame = static_cast<float>(glfwGetTime());
        g_app.deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;
        CameraController::setElapsedTime(currentFrame);


        glfwGetFramebufferSize(window, &fbW, &fbH);
        processAppInput(window, fbW, fbH);
        // Swoosh lama el player ye8ayar ben scene 1 w 2 (keys 1/2)
        if (g_app.activeScene != lastAudioScene) {
            Audio::playSwoosh();
            lastAudioScene = g_app.activeScene;
        }
        Interaction::update(g_app, SceneSystem::activeScene().info, g_app.deltaTime);
        Interaction::updateScare(g_app, SceneSystem::scene1().info, g_app.deltaTime);
        Interaction::updatePrompt(g_app, SceneSystem::activeScene().info, currentFrame);
        Animation::updateHorrorAutonomous(SceneSystem::activeScene().info, currentFrame, g_app.horrorEnabled);
        InteractiveProps::updateFans(SceneSystem::scene1().info, g_app.fanOn, g_app.deltaTime);
        InteractiveProps::updateRingingPhone(SceneSystem::scene2().info, g_app, currentFrame);

        // Rebuild after animations so moving doors/props use current transforms.
        Collision::rebuildSolids(SceneSystem::activeScene());
        const glm::vec3 positionBeforeMove = g_app.player.position;
        Input::processHeldKeys(window, g_app, SceneSystem::activeScene().info.bounds);
        // Footsteps bas lama el player byetmesha fe3lan (mesh wa2t el close-up / el scare)
        const bool playerWalking = glm::length(g_app.player.position - positionBeforeMove) > 1e-4f
            && !Interaction::isActive(g_app) && !Interaction::isScareRunning(g_app);
        Audio::update(g_app.deltaTime, playerWalking);

        // Apply the selected level after the horror effect without changing the saved lights.
        SceneLighting frameLights = Lighting::evaluateForFrame(
            SceneSystem::activeScene().info.lights, g_app.horrorEnabled, currentFrame);
        Lighting::applyIntensity(frameLights, g_strongLighting);

        if (g_app.cameraView != lastLoggedView) {
            std::cout << "Camera mode: " << cameraModeName(g_app.cameraView) << std::endl;
            lastLoggedView = g_app.cameraView;
        }

        glClearColor(0.08f, 0.08f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        LoadedScene& scene = SceneSystem::activeScene();
        const SceneRenderSetup& renderSetup = g_app.activeScene == SceneId::Scene1
            ? g_scene1Render : g_scene2Render;
        CameraFrame cam = CameraController::buildFrame(g_app, renderSetup.viewBounds, fbW, fbH);

        // Use the eye from this frame's view matrix for every camera mode and override.
        const glm::vec3 renderCameraPosition = glm::vec3(glm::inverse(cam.view)[3]);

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

        // Player body: hidden in FP; shown in TP / fixed / interaction override.
        lightingShader.setInt("cutawayMode", 0);
        lightingShader.setBool("windowMesh", false);
        lightingShader.setVec3("emissionColor", glm::vec3(0.0f));
        lightingShader.setVec3("emissionPosition", glm::vec3(0.0f));
        lightingShader.setFloat("emissionRadius", 0.0f);
        if (Player::shouldDrawBody(g_app))
            drawPlayerRepresentation(lightingShader, scene, g_app.player);

        // Monitor screen glows, so it uses the unlit model shader (Yousef).
        modelShader.use();
        modelShader.setMat4("projection", cam.projection);
        modelShader.setMat4("view", cam.view);
        InteractiveProps::drawMonitorScreen(modelShader, scene.info, g_app);

        // UI after 3D — restores depth/blend so the next frame's 3D stays correct.
        UI::draw(g_app, fbW, fbH);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    UI::shutdown();
    InteractiveProps::shutdownScreen();
    Audio::shutdown();
    shutdownPlayerProxyMesh();
    SceneSystem::shutdownScenes();
    FallbackTextures::shutdown();
    glfwTerminate();
    return 0;
}
