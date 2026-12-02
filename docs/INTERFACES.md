# Interfaces and contracts

This file is the **standalone** module contract for teammates and AI agents.  
It mirrors the current headers under `src/`. Do not rely on chat history.

**Status labels**

| Label | Meaning |
|-------|---------|
| **implemented** | Exists and is used by the foundation smoke path |
| **stub** | Signature exists; body is empty or minimal placeholder |
| **planned** | Documented behavior teammates must finish |

---

## Shared data (`src/Common.h`) — implemented

Key types: `SceneId`, `CameraViewMode`, `AnimationType`, `SceneBounds`, `FocusCameraPose`, `SceneObject`, `SceneLighting` (+ light structs), `SceneInfo`, `PlayerState`, `InteractionState`, `AppState`.

| Field | Shader uniform | Default | Notes |
|-------|----------------|---------|-------|
| `SceneObject::animColor` | `objectTint` (`vec3`) | `(1,1,1)` | Per-object tint; set every draw |

World: **Y-up**, movement on **XZ**, default forward **-Z**. Angles in C++ state are **degrees**.

---

## Input — Ahmed — stub / partial

Header: `src/Input.h`

```cpp
namespace Input {
    void processHeldKeys(GLFWwindow* window, AppState& state);      // stub
    void processEdgeTriggered(GLFWwindow* window, AppState& state); // partial: E edge
    bool wasInteractPressed();                                      // implemented
}
```

| Function | Status | Responsibility |
|----------|--------|----------------|
| `processHeldKeys` | stub | WASD / arrows continuous motion (Ahmed; foundation currently handles some of this in `main`) |
| `processEdgeTriggered` | partial | Discrete edges for E, 1, 2, H, F1–F4, L |
| `wasInteractPressed` | implemented | True only on E press edge (not while held) |

---

## Player — Ahmed — implemented (foundation helpers)

Header: `src/Player.h`

```cpp
namespace Player {
    void resetToSpawn(PlayerState& player, const glm::vec3& spawn);
    void move(PlayerState& player, const glm::vec3& localMove, float deltaTime);
    void applyLook(PlayerState& player, float yawDeltaDeg, float pitchDeltaDeg);
    void clampToBounds(PlayerState& player, const SceneBounds& bounds);
    glm::vec3 forwardXZ(const PlayerState& player);
    glm::vec3 eyePosition(const PlayerState& player);
}
```

| Function | Status | Notes |
|----------|--------|-------|
| All above | implemented | Time-based move uses `deltaTime`. `forwardXZ` is for interaction eligibility |

**Planned (Ahmed):** first/third-person presentation of the player model; full integration with all camera modes.

---

## CameraController — Ahmed — partial + override contract

Header: `src/CameraController.h`

```cpp
struct CameraFrame {
    glm::mat4 view;
    glm::mat4 projection;
    glm::vec3 renderPosition; // eye used for lighting viewPos
};

namespace CameraController {
    CameraFrame buildFrame(const AppState& state,
                           const SceneBounds& bounds,
                           int framebufferWidth,
                           int framebufferHeight);

    void requestOverride(const FocusCameraPose& pose);
    void releaseOverride();
    bool hasOverride();

    void setHorrorShakeEnabled(bool enabled);
}
```

| Function | Status | Responsibility |
|----------|--------|----------------|
| `buildFrame` | partial | Foundation: perspective from player eye; **planned:** Top/Front/Side ortho framing |
| `requestOverride` | implemented | Temporary lookAt from `FocusCameraPose` |
| `releaseOverride` | implemented | Clear override; resume normal `buildFrame` |
| `hasOverride` | implemented | Query |
| `setHorrorShakeEnabled` | partial | Flag only; full shake animation planned |

### Camera override contract (Ahmed ↔ Yousef)

1. Yousef’s interaction **must not** permanently overwrite `PlayerState` or `AppState::cameraView`.
2. On interaction start, Yousef may save nav/camera mode in `InteractionState`, then call:
   ```cpp
   CameraController::requestOverride(object.focusCamera);
   ```
3. While `hasOverride()` is true, `buildFrame` uses the focus pose.
4. On interaction end or cancel, Yousef calls:
   ```cpp
   CameraController::releaseOverride();
   ```
   then restores any saved view mode / player look as needed.
5. Scene switch while interacting: call `Interaction::cancel` first (releases override).

---

## UI — Ahmed — stub

Header: `src/UI.h`

```cpp
namespace UI {
    void init();
    void shutdown();
    void draw(const AppState& state, int framebufferWidth, int framebufferHeight);
    void handleCameraHotkeys(AppState& state, int key, bool pressedEdge);
}
```

**Planned:** four visible on-screen camera controls (Top / Front / Side / Perspective), mirroring F1–F4. Must restore GL state after overlay draw.

---

## Interaction — Yousef — stub / partial

Header: `src/Interaction.h`

```cpp
namespace Interaction {
    int findNearestEligible(const SceneInfo& scene, const PlayerState& player);
    void tryStart(AppState& app, SceneInfo& scene);
    void update(AppState& app, SceneInfo& scene, float deltaTime);
    void cancel(AppState& app, SceneInfo& scene);
    bool isActive(const AppState& app);
}
```

| Function | Status | Responsibility |
|----------|--------|----------------|
| `findNearestEligible` | stub | Distance + viewing-angle; logical player forward |
| `tryStart` | stub | Save state, `requestOverride`, begin animation |
| `update` | stub | Advance animation with `deltaTime`; finish → restore object + `releaseOverride` |
| `cancel` | partial | Clears interaction flags + `releaseOverride` |
| `isActive` | implemented | Reads `app.interaction.active` |

---

## Animation — Yousef — stub / partial

Header: `src/Animation.h`

```cpp
namespace Animation {
    void updateObjectAnimation(SceneObject& object, float elapsedSec, float durationSec);
    void restoreObject(SceneObject& object);
    void updateHorrorAutonomous(SceneInfo& scene, float timeSec, bool horrorEnabled);
}
```

| Function | Status | Notes |
|----------|--------|-------|
| `updateObjectAnimation` | stub | Write **offsets** / `animColor` only |
| `restoreObject` | implemented | Zeros offsets; `animColor = (1,1,1)` |
| `updateHorrorAutonomous` | stub | Horror-only autonomous motion |

---

## Scene — Mostafa (shared + Scene1) / Mohamed (Scene2) — partial

Header: `src/Scene.h` (+ `Scene1.h`, `Scene2.h`)

```cpp
struct LoadedScene {
    SceneInfo info;
    std::vector<std::unique_ptr<Model>> models;
    int playerModelIndex;
};

namespace SceneSystem {
    LoadedScene& scene1();
    LoadedScene& scene2();
    void drawObject(Shader& shader, Model& model, const SceneObject& object);
    LoadedScene& activeScene();
    void setActiveScene(SceneId id);
    bool initScene1(LoadedScene& out);
    bool initScene2(LoadedScene& out);
    void shutdownScenes();
}

namespace Scene1 {
    bool load(LoadedScene& out);
    void configureInteractions(LoadedScene& scene);
}

namespace Scene2 {
    bool load(LoadedScene& out);
    void configureInteractions(LoadedScene& scene);
    void configureLighting(LoadedScene& scene);
}
```

### Init order (required)

```text
Scene1::load(SceneSystem::scene1())
  → initScene1(out) → configureInteractions(out)
Scene2::load(SceneSystem::scene2())
  → initScene2(out) → configureLighting(out) → configureInteractions(out)
setActiveScene(Scene1)
render loop uses activeScene() only
```

**Rule:** Always pass `scene1()` / `scene2()` into load/init — never a throwaway `LoadedScene`.

`drawObject` (**implemented**): builds model matrix from base + anim offsets, sets `objectTint` from `animColor`, then `Model::Draw`.

---

## Lighting — Mohamed — partial

Header: `src/Lighting.h`

```cpp
namespace Lighting {
    void applyUniforms(Shader& shader, const SceneLighting& lights, const glm::vec3& viewPos);
    void updateAnimatedIntensities(SceneLighting& normalLights, float timeSec);
    SceneLighting evaluateForFrame(const SceneLighting& normalLights,
                                   bool horrorEnabled, float timeSec);
}
```

| Function | Status | Notes |
|----------|--------|-------|
| `applyUniforms` | implemented | Matches `shaders/lighting.frag` |
| `updateAnimatedIntensities` | implemented helper | Mutates authored normals intentionally (L key / auto) |
| `evaluateForFrame` | implemented | Temporary horror copy; **does not** write back into `SceneInfo::lights` |

**Planned:** wire lighting shader into the main draw path; visible dir/point/spot; horror light polish.

Shared horror flag: `AppState::horrorEnabled` only.

---

## Sampler + tint contract — implemented

| Uniform | Binding |
|---------|---------|
| `material.texture_diffuse1` | Texture unit **0** — first mesh diffuse, else magenta `FallbackTextures::missingDiffuse()` |
| `material.texture_specular1` | Texture unit **1** — first mesh specular, else gray `FallbackTextures::defaultSpecular()` |
| `objectTint` | `SceneObject::animColor` via `drawObject` |

`TextureFromFile(..., typeName)`: failed **specular** → gray; failed **diffuse** → magenta.  
`Mesh::Draw` always binds **both** units explicitly so a missing diffuse entry cannot read the specular texture.  
`FallbackTextures::init()` once after GL context; not per frame. Magenta does **not** count as textured for grading.

---

## University loaders — adapted

`Shader` (file-based), `Model`, `Mesh`, `Camera`, `stb_image` — Lab 4 / LearnOpenGL style.  
`Shader::isLinked()` added for validation.
