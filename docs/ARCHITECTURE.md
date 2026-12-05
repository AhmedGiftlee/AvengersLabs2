# Architecture

## Application flow

```
glfwInit → create 4.3 core window → gladLoadGL
  → load shaders (file-based)
  → init Scene1 + Scene2 (models)
  → loop:
       poll input (held + edge)
       update interaction / horror / lights
       build camera frame (or interaction override)
       clear → draw scene objects → draw UI
       swap buffers
  → shutdown
```

One process, one OpenGL context, one render loop (`src/main.cpp`).

## Rendering flow

1. `CameraController::buildFrame` → `view`, `projection`, `renderPosition`
2. `shader.use()`; set `view` / `projection` (and lighting uniforms when using lighting shader)
3. For each `SceneObject`: build model matrix from **base + animation offsets** → `Model::Draw`
4. `UI::draw` overlay; restore GL state (depth/blend/VAO)

## Coordinate system

| Axis | Meaning |
|------|---------|
| Y | Up |
| X | Horizontal |
| Z | Depth |
| Default forward | **-Z** (yaw ≈ -90° with Lab/LearnOpenGL convention) |

- Player locomotion is primarily on the **XZ** plane.
- Angles in `PlayerState` / `SceneObject` are **degrees** in C++ state; convert with `glm::radians` for GLM.
- Shader cutoff uniforms for spotlights are **cosines of degrees**.

## Shared state (`AppState` in `Common.h`)

- `activeScene`, `player`, `cameraView`, `previousPerspective`
- `horrorEnabled`, `deltaTime`, `interaction`

Scene payload lives in `LoadedScene` (`SceneInfo` + `vector<unique_ptr<Model>>`).  
`SceneObject::modelIndex` indexes that vector while the scene remains loaded.

## Interaction lifecycle

1. Edge-triggered **E**
2. Candidates within per-object distance
3. Viewing-angle check (normalize forward · direction-to-object)
4. Pick nearest eligible; else no-op
5. Save camera mode + player nav state
6. `CameraController::requestOverride(focusPose)`
7. Animate with `deltaTime` (offsets only)
8. Restore object base presentation
9. `releaseOverride` + restore navigation camera

Scene switch mid-interaction: cancel → restore object → release override → switch → spawn.

## Camera override

Temporary lookAt from predefined focus pose. Must **not** permanently overwrite `PlayerState`.  
Horror shake is a visual offset on the rendered eye only.

## Camera modes (Ahmed Batch 1–2)

| Mode | Key / UI | Notes |
|------|----------|-------|
| Top / Front / Side | F1 / F2 / F3 + buttons | Ortho; frame `SceneBounds` XZ + provisional height; independent of player pose |
| First-person | F4 toggle + PERS button | Eye + `lookDirection`; player body hidden |
| Third-person | F4 toggle + PERS button | Pitch-aware orbit; looks at upper body |
| Interaction override | Yousef → `requestOverride` | Temporary perspective; does not edit `PlayerState`; F-keys ignored |

Logical facing (`yaw`/`pitch`) is unchanged by fixed views so WASD still moves relative to the player.

## UI overlay (Batch 2)

`UI::init` builds a dynamic VAO/VBO, R8 font atlas, and `shaders/ui.*`.  
`UI::draw` runs after the 3D pass with an orthographic pixel projection, then restores depth/blend.

## Horror integration

| Component | Module |
|-----------|--------|
| Toggle input | Ahmed (`H`) — `AppState::horrorEnabled` only |
| Camera shake | `CameraController` Batch 3 — time-based view-relative offset; no PlayerState writes |
| Light animation | `Lighting::evaluateForFrame(normalLights, horror, t)` — does not overwrite `SceneInfo::lights` |
| Autonomous objects | `Animation::updateHorrorAutonomous` |

## Lighting integration

Mohamed applies Lab 5-style uniforms to `shaders/lighting.frag`, sampling Mesh textures via `material.texture_diffuse1` / `material.texture_specular1`.  
Spotlight may follow logical player position/facing so fixed views stay consistent.
