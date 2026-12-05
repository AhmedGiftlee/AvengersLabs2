# Interfaces and contracts

Standalone module contract for teammates and AI agents. Mirrors current headers under `src/`.

**Status labels:** **implemented** · **stub** · **planned**

---

## Shared data (`src/Common.h`) — implemented

Key types: `SceneId`, `CameraViewMode`, `AnimationType`, `SceneBounds`, `FocusCameraPose`, `SceneObject`, `SceneLighting`, `SceneInfo`, `PlayerState`, `InteractionState`, `AppState`.

| Field | Shader uniform | Default | Notes |
|-------|----------------|---------|-------|
| `SceneObject::animColor` | `objectTint` | `(1,1,1)` | Per-object tint |

World: **Y-up**, movement on **XZ**, default forward **-Z**. Angles in C++ are **degrees**.

`AppState::cameraView` — active mode (Top/Front/Side/FP/TP).  
`AppState::previousPerspective` — last FP/TP before entering a fixed view; restored by F4.

---

## Input — Ahmed — implemented (Batch 1)

Header: `src/Input.h`

```cpp
namespace Input {
    void processHeldKeys(GLFWwindow* window, AppState& state, const SceneBounds& bounds);
    void processEdgeTriggered(GLFWwindow* window, AppState& state);
    bool wasInteractPressed();
    bool wasLightingPressed();
}
```

| Function | Status | Responsibility |
|----------|--------|----------------|
| `processHeldKeys` | **implemented** | WASD (XZ, facing-relative, normalized diagonal) + arrows (yaw/pitch with deltaTime); clamps to `bounds` |
| `processEdgeTriggered` | **implemented** | E, 1, 2, H, F1–F4, L edges; scene switch + camera mode updates |
| `wasInteractPressed` | **implemented** | E press edge |
| `wasLightingPressed` | **implemented** | L press edge (for Mohamed) |

**Interface change (Batch 1):** `processHeldKeys` now takes `const SceneBounds& bounds` so movement clamping uses the active scene.

---

## Player — Ahmed — implemented (Batch 1)

Header: `src/Player.h`

```cpp
namespace Player {
    void resetToSpawn(PlayerState& player, const glm::vec3& spawn);
    void move(PlayerState& player, const glm::vec3& worldMoveDir, float deltaTime);
    void applyLook(PlayerState& player, float yawDeltaDeg, float pitchDeltaDeg);
    void clampToBounds(PlayerState& player, const SceneBounds& bounds);
    glm::vec3 forwardXZ(const PlayerState& player);
    glm::vec3 rightXZ(const PlayerState& player);
    glm::vec3 lookDirection(const PlayerState& player);
    glm::vec3 eyePosition(const PlayerState& player);
}
```

| Function | Status | Notes |
|----------|--------|-------|
| `move` | implemented | Expects normalized (or zero) world XZ direction; forces `y` step = 0 |
| `forwardXZ` / `rightXZ` | implemented | Pitch ignored |
| `lookDirection` | **implemented (new)** | Includes pitch for FP camera |
| `applyLook` | implemented | Pitch clamped to [−89, +89] |

**Planned:** final player model draw (Mostafa asset); Batch 1 uses a cyan cube **smoke proxy** in `main.cpp` (not a hospital asset).

---

## CameraController — Ahmed — implemented (Batch 1 views) + override

Header: `src/CameraController.h`

```cpp
struct CameraFrame {
    glm::mat4 view;
    glm::mat4 projection;
    glm::vec3 renderPosition;
};

namespace CameraController {
    struct ThirdPersonSettings {
        float distance = 3.5f;
        float height = 2.2f;           // preferred eye Y above feet at pitch ~0
        float lookAtHeight = 1.4f;     // upper-body look-at
        float minPitchDeg = -30.0f;    // TP orbit clamp (player pitch still ±89)
        float maxPitchDeg = 45.0f;
        float minEyeAboveFeet = 0.35f;
    };
    struct FixedViewSettings {
        float provisionalSceneHeight = 6.0f; // XZ bounds have no Y — retune for final assets
    };

    CameraFrame buildFrame(const AppState& state, const SceneBounds& bounds,
                           int framebufferWidth, int framebufferHeight);
    void computeThirdPersonEyeTarget(const PlayerState& player,
                                     glm::vec3& outEye, glm::vec3& outTarget);
    void requestOverride(const FocusCameraPose& pose);
    void releaseOverride();
    bool hasOverride();
    void setHorrorShakeEnabled(bool enabled);
    ThirdPersonSettings& thirdPersonSettings();
    FixedViewSettings& fixedViewSettings();
}
```

| Mode | Projection | Behavior |
|------|------------|----------|
| Top | Ortho | Above scene center; up = (0,0,−1) |
| Front | Ortho | From +Z; frames whole bounds |
| Side | Ortho | From +X; frames whole bounds |
| First-person | Perspective | Eye level; lookDirection; **no** player proxy drawn |
| Third-person | Perspective | Pitch-aware orbit behind player; looks at upper body |

**Batch 1.1:** Third-person uses clamped pitch for the boom-arm orbit so Up/Down changes the view. Framebuffer aspect guards **both** width and height ≤ 0. Fixed-view vertical extent is `FixedViewSettings::provisionalSceneHeight` (not a claim of final hospital framing).

Override (Yousef): `requestOverride` / `releaseOverride` unchanged — temporary lookAt, does not edit `PlayerState`.

Horror shake: flag + tiny visual offset only (full animation later).

---

## UI — Ahmed — stub (Batch 2)

```cpp
namespace UI {
    void init();
    void shutdown();
    void draw(const AppState& state, int framebufferWidth, int framebufferHeight);
    void handleCameraHotkeys(AppState& state, int key, bool pressedEdge);
}
```

Keyboard F1–F4 is sufficient for Batch 1. Visible buttons = Batch 2.

---

## Interaction / Animation — Yousef — stub / partial

Unchanged contracts. See headers `Interaction.h`, `Animation.h`.

### Camera override contract (Ahmed ↔ Yousef)

1. Do not permanently overwrite `PlayerState` or destroy `previousPerspective` carelessly.
2. On start: save mode if needed → `CameraController::requestOverride(focus)`.
3. While `hasOverride()`, `buildFrame` uses the focus pose.
4. On end/cancel: `releaseOverride()` then restore navigation camera.
5. Scene switch mid-interaction: `Interaction::cancel` first.

---

## Scene / Lighting — Mostafa / Mohamed

Unchanged from foundation. `drawObject` still sets `objectTint` then `Model::Draw`.

---

## Sampler + tint contract — implemented

| Uniform | Binding |
|---------|---------|
| `material.texture_diffuse1` | Unit 0 |
| `material.texture_specular1` | Unit 1 |
| `objectTint` | `SceneObject::animColor` / proxy tint |
