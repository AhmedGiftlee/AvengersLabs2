#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <cmath>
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

static AppState g_app{};
static bool g_lightingAnimationEnabled = false; // Press L to animate the point light intensity.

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

    // Test animation without changing the saved scene lights.
    SceneLighting animated = s1.info.lights;
    Lighting::updateAnimatedIntensities(animated, 1.0f);
    if (nearlyEqual(animated.point.diffuse, s1Point) ||
        !nearlyEqual(s1.info.lights.point.diffuse, s1Point)) {
        std::cerr << "Lighting test fail: animation must change only the frame copy\n";
        ok = false;
    }

    {
        SceneLighting f1 = Lighting::evaluateForFrame(s1.info.lights, true, 1.0f);
        if (nearlyEqual(f1.point.diffuse, s1Point)) {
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

    LoadedScene& scene = SceneSystem::activeScene();
    Input::processHeldKeys(window, g_app, scene.info.bounds);
    Input::processEdgeTriggered(window, g_app);
    UI::processMouse(window, g_app, fbW, fbH);

    if (Input::wasLightingPressed()) {
        g_lightingAnimationEnabled = !g_lightingAnimationEnabled;
        std::cout << "Lighting animation: "
                  << (g_lightingAnimationEnabled ? "ON" : "OFF") << std::endl;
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

    if (!UI::init()) {
        std::cerr << "UI shader/resources failed — aborting\n";
        return -1;
    }
    {
        std::cout << "Shader 'ui' linked=" << (UI::isReady() ? "yes" : "NO") << std::endl;
    }
    if (!InteractiveProps::initScreen())
        std::cerr << "Monitor screen textures failed — screen stays black\n";

    std::cout << "Ahmed Batch 3 ready. Controls: WASD, arrows, F1-F4 / buttons, 1/2 scenes, L toggle lighting animation (starts OFF), H horror mode, Esc quit."
              << std::endl;

    CameraViewMode lastLoggedView = g_app.cameraView;
    float lastFrame = 0.0f;
    while (!glfwWindowShouldClose(window)) {
        const float currentFrame = static_cast<float>(glfwGetTime());
        g_app.deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;
        CameraController::setElapsedTime(currentFrame);


        glfwGetFramebufferSize(window, &fbW, &fbH);
        processAppInput(window, fbW, fbH);
        Interaction::update(g_app, SceneSystem::activeScene().info, g_app.deltaTime);
        Animation::updateHorrorAutonomous(SceneSystem::activeScene().info, currentFrame, g_app.horrorEnabled);
        InteractiveProps::updateFans(SceneSystem::scene1().info, g_app.fanOn, g_app.deltaTime);

        // Derive temporary horror lights; do not mutate SceneInfo::lights.
        // Animate a temporary copy so both scenes keep their authored light settings.
        SceneLighting frameLights = SceneSystem::activeScene().info.lights;
        if (g_lightingAnimationEnabled)
            Lighting::updateAnimatedIntensities(frameLights, currentFrame);
        frameLights = Lighting::evaluateForFrame(
            frameLights, g_app.horrorEnabled, currentFrame);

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
        Lighting::applyUniforms(lightingShader, frameLights, renderCameraPosition);

        for (const SceneObject& obj : scene.info.objects) {
            if (obj.modelIndex < 0 || obj.modelIndex >= static_cast<int>(scene.models.size()))
                continue;
            if (hideWholeObjectForCutaway(g_app, obj))
                continue;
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
    shutdownPlayerProxyMesh();
    SceneSystem::shutdownScenes();
    FallbackTextures::shutdown();
    glfwTerminate();
    return 0;
}
