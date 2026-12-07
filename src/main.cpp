#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <cmath>
#include <iostream>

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

static AppState g_app{};
static bool g_lightingAnimationEnabled = false;

static void framebufferSizeCallback(GLFWwindow* /*window*/, int width, int height)
{
    glViewport(0, 0, width, height);
}

// Independent horror lighting state test (no visual lighting required).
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

    // Sequence 1: Scene1 → H on → Scene2 → H off
    {
        SceneLighting f1 = Lighting::evaluateForFrame(s1.info.lights, true, 1.0f);
        if (nearlyEqual(f1.point.diffuse, s1Point)) {
            std::cerr << "Horror test fail: Scene1 horror frame should differ from normal\n";
            ok = false;
        }
        SceneLighting f2 = Lighting::evaluateForFrame(s2.info.lights, true, 1.0f);
        (void)f2;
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

    // Sequence 2: Scene2 → H on → Scene1 → H off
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

    // Sequence 3: repeated toggles / switches must not accumulate into stored normals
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

    // Scenes must keep distinct baselines (detect cross-restore bugs)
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
    // Query actual GL link status (compile errors already printed inside Shader ctor).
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

static void processFoundationInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    LoadedScene& scene = SceneSystem::activeScene();
    const glm::vec3 forward = Player::forwardXZ(g_app.player);
    const glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f)));

    glm::vec3 move(0.0f);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) move += forward;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) move -= forward;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) move -= right;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) move += right;

    if (glm::length(move) > 0.0f)
        Player::move(g_app.player, glm::normalize(move), g_app.deltaTime);

    const float turnSpeed = 90.0f;
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
        Player::applyLook(g_app.player, -turnSpeed * g_app.deltaTime, 0.0f);
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
        Player::applyLook(g_app.player, turnSpeed * g_app.deltaTime, 0.0f);
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
        Player::applyLook(g_app.player, 0.0f, turnSpeed * g_app.deltaTime);
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
        Player::applyLook(g_app.player, 0.0f, -turnSpeed * g_app.deltaTime);

    Player::clampToBounds(g_app.player, scene.info.bounds);
    Input::processEdgeTriggered(window, g_app);

    static bool key1Was = false, key2Was = false, keyHWas = false, keyLWas = false;
    const bool key1 = glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS;
    const bool key2 = glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS;
    const bool keyH = glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS;
    const bool keyL = glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS;

    if (key1 && !key1Was) {
        if (Interaction::isActive(g_app))
            Interaction::cancel(g_app, scene.info);
        SceneSystem::setActiveScene(SceneId::Scene1);
        g_app.activeScene = SceneId::Scene1;
        Player::resetToSpawn(g_app.player, SceneSystem::activeScene().info.playerSpawn);
    }
    if (key2 && !key2Was) {
        if (Interaction::isActive(g_app))
            Interaction::cancel(g_app, scene.info);
        SceneSystem::setActiveScene(SceneId::Scene2);
        g_app.activeScene = SceneId::Scene2;
        Player::resetToSpawn(g_app.player, SceneSystem::activeScene().info.playerSpawn);
    }
    if (keyH && !keyHWas) {
        // Shared flag only — scene normal lights are never overwritten here.
        g_app.horrorEnabled = !g_app.horrorEnabled;
        CameraController::setHorrorShakeEnabled(g_app.horrorEnabled);
    }
    if (keyL && !keyLWas) {
        g_lightingAnimationEnabled = !g_lightingAnimationEnabled;
        std::cout << "Lighting animation: "
                  << (g_lightingAnimationEnabled ? "ON" : "OFF") << std::endl;
    }
    key1Was = key1;
    key2Was = key2;
    keyHWas = keyH;
    keyLWas = keyL;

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

    Shader modelShader("shaders/model.vert", "shaders/model.frag");
    Shader lightingShader("shaders/lighting.vert", "shaders/lighting.frag");
    const bool modelOk = logShaderStatus("model", modelShader);
    const bool lightingOk = logShaderStatus("lighting", lightingShader);
    if (!modelOk || !lightingOk) {
        std::cerr << "Shader link failed — aborting foundation smoke test\n";
        return -1;
    }

    // Same LoadedScene instances the render loop will use (no unused throwaway).
    if (!Scene1::load(SceneSystem::scene1()) || !Scene2::load(SceneSystem::scene2())) {
        std::cerr << "Failed to load foundation smoke-test scenes\n";
        return -1;
    }

    // Ownership sanity: active scene must be the initialized storage.
    if (&SceneSystem::activeScene() != &SceneSystem::scene1()) {
        std::cerr << "Scene ownership fail: activeScene != scene1 after init\n";
        return -1;
    }
    std::cout << "Scene1 meshes=" << SceneSystem::scene1().models[0]->meshes.size()
              << " Scene2 meshes=" << SceneSystem::scene2().models[0]->meshes.size() << std::endl;

    if (!runHorrorLightingStateTests())
        return -1;

    SceneSystem::setActiveScene(SceneId::Scene1);
    g_app.activeScene = SceneId::Scene1;
    Player::resetToSpawn(g_app.player, SceneSystem::activeScene().info.playerSpawn);

    UI::init();

    float lastFrame = 0.0f;
    while (!glfwWindowShouldClose(window)) {
        const float currentFrame = static_cast<float>(glfwGetTime());
        g_app.deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processFoundationInput(window);
        Interaction::update(g_app, SceneSystem::activeScene().info, g_app.deltaTime);
        Animation::updateHorrorAutonomous(SceneSystem::activeScene().info, currentFrame, g_app.horrorEnabled);

        // Derive temporary horror lights; do not mutate SceneInfo::lights.
        // Animate a temporary copy so both scenes keep their authored light settings.
        SceneLighting frameLights = SceneSystem::activeScene().info.lights;
        if (g_lightingAnimationEnabled)
            Lighting::updateAnimatedIntensities(frameLights, currentFrame);
        frameLights = Lighting::evaluateForFrame(
            frameLights, g_app.horrorEnabled, currentFrame);

        glClearColor(0.08f, 0.08f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glfwGetFramebufferSize(window, &fbW, &fbH);
        LoadedScene& scene = SceneSystem::activeScene();
        CameraFrame cam = CameraController::buildFrame(g_app, scene.info.bounds, fbW, fbH);

        // Use the eye from this frame's view matrix for every camera mode and override.
        const glm::vec3 renderCameraPosition = glm::vec3(glm::inverse(cam.view)[3]);

        lightingShader.use();
        lightingShader.setMat4("projection", cam.projection);
        lightingShader.setMat4("view", cam.view);
        Lighting::applyUniforms(lightingShader, frameLights, renderCameraPosition);

        for (const SceneObject& obj : scene.info.objects) {
            if (obj.modelIndex < 0 || obj.modelIndex >= static_cast<int>(scene.models.size()))
                continue;
            SceneSystem::drawObject(lightingShader, *scene.models[obj.modelIndex], obj);
        }

        UI::draw(g_app, fbW, fbH);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    UI::shutdown();
    SceneSystem::shutdownScenes();
    FallbackTextures::shutdown();
    glfwTerminate();
    return 0;
}
