# Team map

Do **not** invent surnames or GitHub usernames beyond what the team has confirmed.

| Member | Number | Role focus | Feature branch |
|--------|--------|------------|----------------|
| Ahmed | 1 | Coordinator; player, camera, input, UI, scene switch | `feature/ahmed-player-camera` |
| Yousef | 2 | Interactions and animations | `feature/yousef-interactions` |
| Mostafa | 3 | Models, shared scene system, Scene 1 | `feature/mostafa-models-scene1` |
| Mohamed | 4 | Lighting, shaders, Scene 2 | `feature/mohamed-lighting-scene2` |

Integration branch target: `main`  
Foundation branch: `setup/project-foundation`

## Owned modules (adapted to this repo)

### Ahmed — Member 1

- `src/main.cpp` (shared entry / integration — coordinate changes)
- `src/Player.h` / `src/Player.cpp`
- `src/CameraController.h` / `src/CameraController.cpp`
- `src/Input.h` / `src/Input.cpp`
- `src/Collision.h` / `src/Collision.cpp` (AABB player + third-person camera collision)
- `src/UI.h` / `src/UI.cpp`
- Scene 1 model sourcing: reception desk, waiting bench, filing cabinet, wheelchair

### Yousef — Member 2

- `src/Interaction.h` / `src/Interaction.cpp`
- `src/Animation.h` / `src/Animation.cpp`
- Scene 2 model sourcing: operating table, microscope, medical monitor, IV stand

### Mostafa — Member 3

- `src/model.h`, `src/mesh.h` (university loader adaptations)
- `src/Scene.h` / `src/Scene.cpp` (shared)
- `src/Scene1.h` / `src/Scene1.cpp`
- Player-model import coordination
- Scene 1 model sourcing: hospital door, wall clock, table lamp, telephone

### Mohamed — Member 4

- `src/Lighting.h` / `src/Lighting.cpp`
- `src/Scene2.h` / `src/Scene2.cpp`
- `shaders/lighting.vert` / `shaders/lighting.frag` (and related lighting shaders)
- Scene 2 model sourcing: specimen container, surgical trolley, ventilation fan, medical storage box

### Shared / do not casually rewrite

- `src/shader.h`, `src/camera.h`, `src/stb_image.h`, `src/stb_image_impl.cpp`, `src/glad.c`
- `src/Common.h` (shared POD contracts — change only with team agreement)
- `shaders/model.vert` / `shaders/model.frag` (foundation textured path)
- `third_party/**`
- `docs/**` (update when your verified work changes status)

## AI agent rule

Before coding, state which member you are assisting. If the request crosses ownership boundaries, stop and ask Ahmed for coordination.
