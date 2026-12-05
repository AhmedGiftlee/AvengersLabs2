#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <cmath>
#include <iostream>
#include <vector>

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

static AppState g_app{};

// ---------------------------------------------------------------------------
// SMOKE-TEST ONLY: temporary colored cube standing in for the final player model.
// Not a hospital asset. Mostafa coordinates the real player import later.
// ---------------------------------------------------------------------------
static unsigned int g_proxyVao = 0;
static unsigned int g_proxyVbo = 0;
static unsigned int g_proxyEbo = 0;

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
}

static void shutdownPlayerProxyMesh()
{
    if (g_proxyVbo) glDeleteBuffers(1, &g_proxyVbo);
    if (g_proxyEbo) glDeleteBuffers(1, &g_proxyEbo);
    if (g_proxyVao) glDeleteVertexArrays(1, &g_proxyVao);
    g_proxyVao = g_proxyVbo = g_proxyEbo = 0;
}

static void drawPlayerProxy(Shader& shader, const PlayerState& player)
{
    // Body ~1.7 tall, slightly thick — temporary stand-in only.
    glm::mat4 m(1.0f);
    m = glm::translate(m, player.position);
    m = glm::rotate(m, glm::radians(-player.yawDeg - 90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    m = glm::scale(m, glm::vec3(0.5f, 1.7f, 0.4f));
    shader.setMat4("model", m);
    shader.setVec3("objectTint", glm::vec3(0.25f, 0.85f, 1.0f)); // cyan marker

    // model.frag samples a diffuse texture — bind shared gray then tint.
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, FallbackTextures::defaultSpecular());
    shader.setInt("material.texture_diffuse1", 0);

    glBindVertexArray(g_proxyVao);
    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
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

    if (nearlyEqual(s1Point, s2Point)) {
        std::cerr << "Horror test fail: Scene1/Scene2 baselines should differ for this smoke test\n";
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

static void processAppInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    LoadedScene& scene = SceneSystem::activeScene();
    Input::processHeldKeys(window, g_app, scene.info.bounds);
    Input::processEdgeTriggered(window, g_app);

    if (Input::wasInteractPressed())
        Interaction::tryStart(g_app, SceneSystem::activeScene().info);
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
    std::cout << "Scene1 meshes=" << SceneSystem::scene1().models[0]->meshes.size()
              << " Scene2 meshes=" << SceneSystem::scene2().models[0]->meshes.size() << std::endl;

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

    SceneSystem::setActiveScene(SceneId::Scene1);
    g_app.activeScene = SceneId::Scene1;
    g_app.cameraView = CameraViewMode::PerspectiveThirdPerson;
    g_app.previousPerspective = CameraViewMode::PerspectiveThirdPerson;
    Player::resetToSpawn(g_app.player, SceneSystem::activeScene().info.playerSpawn);

    UI::init();

    std::cout << "Ahmed Batch 1.1 ready. Controls: WASD move, arrows look (TP pitch), F1/F2/F3/F4 cameras, 1/2 scenes, H horror, Esc quit."
              << std::endl;

    CameraViewMode lastLoggedView = g_app.cameraView;
    float lastFrame = 0.0f;
    while (!glfwWindowShouldClose(window)) {
        const float currentFrame = static_cast<float>(glfwGetTime());
        g_app.deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processAppInput(window);
        Interaction::update(g_app, SceneSystem::activeScene().info, g_app.deltaTime);
        Animation::updateHorrorAutonomous(SceneSystem::activeScene().info, currentFrame, g_app.horrorEnabled);

        SceneLighting frameLights = Lighting::evaluateForFrame(
            SceneSystem::activeScene().info.lights, g_app.horrorEnabled, currentFrame);
        (void)frameLights;

        if (g_app.cameraView != lastLoggedView) {
            std::cout << "Camera mode: " << cameraModeName(g_app.cameraView) << std::endl;
            lastLoggedView = g_app.cameraView;
        }

        glClearColor(0.08f, 0.08f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glfwGetFramebufferSize(window, &fbW, &fbH);
        LoadedScene& scene = SceneSystem::activeScene();
        CameraFrame cam = CameraController::buildFrame(g_app, scene.info.bounds, fbW, fbH);

        modelShader.use();
        modelShader.setMat4("projection", cam.projection);
        modelShader.setMat4("view", cam.view);

        for (const SceneObject& obj : scene.info.objects) {
            if (obj.modelIndex < 0 || obj.modelIndex >= static_cast<int>(scene.models.size()))
                continue;
            SceneSystem::drawObject(modelShader, *scene.models[obj.modelIndex], obj);
        }

        // Draw smoke player proxy in every mode except first-person (avoid self-obstruction).
        if (g_app.cameraView != CameraViewMode::PerspectiveFirstPerson)
            drawPlayerProxy(modelShader, g_app.player);

        UI::draw(g_app, fbW, fbH);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    UI::shutdown();
    shutdownPlayerProxyMesh();
    SceneSystem::shutdownScenes();
    FallbackTextures::shutdown();
    glfwTerminate();
    return 0;
}
