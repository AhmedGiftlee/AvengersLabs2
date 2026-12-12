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
| `shouldDrawBody` | **implemented (Batch 2)** | false in FP; true in TP/fixed; true during override |

Also:

**Player model:** cyan smoke proxy until Mostafa sets `LoadedScene::playerModelIndex` to a loaded Assimp model. See “Player model handoff” below. **Not** claimed complete.

---

## CameraController — Ahmed — implemented (Batch 1–2)

Header: `src/CameraController.h`

```cpp
enum class CameraButtonId { Top, Front, Side, Perspective };

namespace CameraController {
    // … ThirdPersonSettings / FixedViewSettings as before …

    CameraFrame buildFrame(...);
    void computeThirdPersonEyeTarget(...);
    void applyCameraButton(AppState& state, CameraButtonId button); // shared F1–F4 / UI
    void requestOverride(const FocusCameraPose& pose);
    void releaseOverride();
    bool hasOverride();
    void setElapsedTime(float elapsedSec);
    glm::vec3 computeHorrorOffset(float elapsedSec, float amplitude);
    ThirdPersonSettings& thirdPersonSettings();
    FixedViewSettings& fixedViewSettings();
    HorrorShakeSettings& horrorShakeSettings();
}
```

**Batch 3.1:** Removed redundant `setHorrorShakeEnabled` / internal mirror. **`AppState::horrorEnabled` is the only toggle.** Override API unchanged for Yousef.

| Mode | Projection | Behavior |
|------|------------|----------|
| Top | Ortho | Above scene center; up = (0,0,−1) |
| Front | Ortho | From +Z; frames whole bounds |
| Side | Ortho | From +X; frames whole bounds |
| First-person | Perspective | Eye level; lookDirection; **no** player body drawn |
| Third-person | Perspective | Pitch-aware orbit; looks at upper body |

`applyCameraButton`: keyboard + UI. **Ignored while `hasOverride()`.**

Override: temporary perspective; does not edit `PlayerState` / `cameraView`. Degenerate poses sanitized.

**Horror shake:** If `AppState::horrorEnabled`, after the normal eye/target apply a fresh view-relative sin/cos offset (`setElapsedTime`). Does not write `PlayerState`. Works in FP/TP/fixed/override. H off → exact normal pose.

### Input (Batch 3.1)

```cpp
namespace Input {
    void processHeldKeys(...);
    void processEdgeTriggered(...);
    void switchScene(AppState& state, SceneId id); // production 1/2 path
    bool wasInteractPressed();
    bool wasLightingPressed();
}
```

`processHeldKeys` moves with `Collision::movePlayer` (AABB slide). `Player::move` remains for math tests.

---

## Collision — Ahmed — implemented

Header: `src/Collision.h`

```cpp
struct Aabb { glm::vec3 min, max; };
struct CollisionSolid { Aabb world; std::string objectId; bool architecture; };

namespace Collision {
    void rebuildSolids(const LoadedScene& scene);
    const std::vector<CollisionSolid>& solids();
    void setDiagnosticsEnabled(bool enabled); // Ahmed-only development logging; default false
    void movePlayer(PlayerState&, const glm::vec3& worldMoveDir, float dt,
                    const SceneBounds&, const std::vector<CollisionSolid>&);
    glm::vec3 resolveThirdPersonEye(const glm::vec3& focus, const glm::vec3& desiredEye,
                                    const std::vector<CollisionSolid>&);
    // helpers: playerAabbAt, aabbOverlap, segmentHitsAabb, computeObjectWorldAabb, isSpawnClear
}
```

| Contract | Notes |
|----------|--------|
| Room shells | Always four wall slabs. `operating_room*` also adds **per-mesh furniture** AABBs (size/height filtered). Never one room-filling AABB |
| Rebuild | Call after animations each frame; scene switch uses active scene |
| Named sections | Scene 1 reception uses seven local boxes: the intended south-back opening stays clear, and `south_front_bridge` blocks the front gap Ahmed identified as nonwalkable. Chair rows use local boxes. All use the draw matrix. Dr Room node 11 uses both mesh bounds, including its overhead camera box. `objectId` may include `#section` or `_mesh_N` for diagnostics |
| Camera | TP boom uses safeMax (never force `minDistance` into a wall). Override uses `resolveInteractionEye` only |
| Cutaway | Render-only; architecture slabs still block movement |

Teaching guide: `docs/AHMED_COLLISION_GUIDE.md`.

---

## UI — Ahmed — implemented (Batch 2 / 2.1)

```cpp
namespace UI {
    bool init();      // after GL context; false if ui shaders fail to link
    void shutdown();  // deletes UI program once + VAO/VBO/font (before context destroy)
    bool isReady();
    void draw(const AppState& state, int framebufferWidth, int framebufferHeight);
    void handleCameraHotkeys(AppState& state, int key, bool pressedEdge);
    void processMouse(GLFWwindow* window, AppState& state, int fbW, int fbH);
    void computeCameraButtonLayout(int fbW, int fbH, UiButtonRect out[4]);
    bool layoutFitsFramebuffer(int fbW, int fbH);
}
```

- Four buttons: one row when width ≥ 520; **2×2 grid** when narrower (fits 320px).
- Shared `computeCameraButtonLayout` for draw + mouse hit-tests.
- Tiny 5×7 bitmap font; label scale shrinks to fit button width.
- Shaders: `shaders/ui.vert` / `shaders/ui.frag` (startup logs link status).
- `draw` saves/restores depth, blend enable + factors, program, VAO, array buffer, active texture, texture0.
- UI deletes its GL program in `shutdown` (university `Shader` wrapper does not).

---

## Interaction / Animation — Yousef — implemented (visual acceptance pending)

`src/Interaction.cpp` is **Yousef-owned**. Ahmed Batch 2.1 keeps it at the Batch 1 baseline (no Ahmed edits in that file).

See `docs/YOUSEF_CANCEL_HANDOFF.md` for the optional `savedView` restore diff awaiting Yousef’s approval.

### Camera override contract (Ahmed ↔ Yousef) — Batch 2.1

1. **On interaction start (Yousef):** save `savedView` → `requestOverride(focus)` → `active = true`.
2. **While active:** override wins in `buildFrame`; F1–F4/UI ignored; WASD/arrows still work; 1/2 and H allowed.
3. **Repeated `requestOverride`:** pose only; does not touch AppState camera fields.
4. **On end (Yousef):** restore object → `releaseOverride()` → restore `cameraView = savedView`.
5. **Scene switch (Ahmed Input):** call `Interaction::cancel` → always `releaseOverride` → if was interacting, Ahmed currently restores `savedView` in Input → activate scene → spawn + clamp. Horror flag preserved.

### Scene 1 special interactions (Yousef, 2026-12-09)

Additive changes to shared contracts (nothing existing was renamed or removed):

| Where | Addition | Purpose |
|-------|----------|---------|
| `Common.h` `AnimationType` | `DoorCreak`, `PhonePickup`, `MonitorPower`, `FanSwitch` | Scene 1 interactions |
| `Common.h` `SceneObject` | `pivotOffset` | Local pivot for rotate animations (door hinge) |
| | `holdUntilKeyPressed` | Object stays open until E is pressed again (phone, monitor) |
| | `spinAngleDeg` | Continuous fan spin; `Scene.cpp` `drawObject` adds it to rotation Y |
| | `skipHorrorMotion` | Horror autonomous motion leaves this object still (phone base) |
| `Common.h` `InteractionState` | `activeType`, `progress`, `holding`, `releasing`, `phoneDigits`, `phoneCallBlocked` | Hold/release flow and phone dialing |
| `Common.h` `AppState` | `fanOn` | Scene 1 ceiling fans, toggled by the wall switch |
| `Interaction.h` | `isPhoneOpen`, `processPhoneKeys` | Phone input |
| new `InteractiveProps.*` | fan split + spin, phone-handset split, monitor screen | Yousef-owned |

Integration hooks in other members' files (small, marked with comments):

- `Input.cpp` (Ahmed): keys 1/2 do **not** switch scenes while `Interaction::isPhoneOpen` — the digits go to the phone.
- `main.cpp` (Ahmed): Esc does not quit while the phone is up; calls `processPhoneKeys`, `updateFans`, `initScreen` / `drawMonitorScreen` (unlit `model` shader) / `shutdownScreen`.
- `UI.cpp` (Ahmed): font atlas extended to full A–Z, 0–9, `- . !`; phone dial panel and monitor hint drawn while those interactions are open.
- `Scene1.cpp` (Mostafa): loads the monitor + switch props, splits the fan part into 4 fans (all keep id `fan_cylinder_008`, so the Top-view hide still works) and the phone part into base + `reception_phone_handset`, mirrors the `door_cube_013` handle to the free edge (hinge stays on +Z), and configures the four interactives.

---

### Scene 2 interactions (Yousef, 2026-12-11)

Additive changes:

| Where | Addition | Purpose |
|-------|----------|---------|
| `Common.h` `AnimationType` | `HauntedPhone`, `PaperPickup`, `ChairSpin`, `DrawerOpen` | Scene 2 interactions |
| `InteractiveProps.h` | `prepareScene2Props`, `updateRingingPhone`, `doctorNoteLines`, Scene 2 ids; `splitPhoneHandset(scene, baseId, handsetId)` now takes ids (used by both scenes) | Yousef-owned |
| `Interaction.cpp` | During a close-up the player body is placed 0.9 behind the focus camera and `savedPlayer` is restored when the interaction ends | Keeps the Detective body out of the close-up view without changing `Player::shouldDrawBody` |

Hooks in other members' files:

- `Scene2.cpp` (Mohamed): `configureInteractions` now calls `InteractiveProps::prepareScene2Props` and sets up the 4 interactives; phone base, desk and cart get `skipHorrorMotion` so horror shake does not separate them from their interactive pieces.
- `main.cpp` (Ahmed): calls `InteractiveProps::updateRingingPhone` each frame.
- `UI.cpp` (Ahmed): panels for the phone ("HELP ME PLEASE"), paper notes (paper-styled, left-aligned) and drawer hint; font gains `, ? '`; UI vertex buffer raised from 4096 to 16384 vertices (`kMaxUiVertices`) so the notes fit.

### Interaction prompt + highlight (Yousef, 2026-12-11)

- `SceneObject::interactName` (e.g. `"THE DOOR"`) and `InteractionState::prompt` added to `Common.h`.
- `Interaction::updatePrompt(app, scene, time)` runs every frame in `main.cpp` after `Interaction::update`. It uses the same range + facing test as E (`findNearestEligible`), fills `prompt` with `"PRESS E TO INTERACT WITH <NAME>"`, and makes that object glow softly (`animColor` pulse). While an interaction is active it does nothing.
- `UI.cpp` draws the prompt in the bottom panel when no interaction is active.

### Scene 1 "call 911" scare (Yousef, 2026-12-11)

- `Common.h`: new `ScareState` (stage 0 none / 1 calling / 2 monitor message / 3 timed horror) stored as `AppState::scare`.
- Dialing **911** + Enter on the Scene 1 phone starts it (any other number still shows "PHONE IS BLOCKED NOW").
- `Interaction::updateScare(app, scene1, dt)` runs every frame in `main.cpp`:
  1. 4 s call ("CALLING..." panel; E is ignored). Audio::play911Call() plays the phone line, and the scare waits for Audio::callLengthSec().
  2. Phone hangs up, camera override to the monitor; screen shows "YOU SHOULDN'T HAVE DONE THAT" (glitching) and the monitor shakes for 3.5 s.
  3. `horrorEnabled = true` for 5 s, then restored to its value before the scare.
- Switching scenes during steps 1–2 cancels the scare. `Interaction::isScareRunning` pauses E and the prompt during steps 1–2.
- `UI.h/.cpp` (Ahmed): new read-only `UI::glyphRows(char, rows)` so the monitor texture uses the same pixel font; phone panel shows "CALLING..." during step 1.

### Audio (Yousef, 2026-12-12) — bonus

- New `src/Audio.h/.cpp`: Windows MCI player (`winmm`, part of Windows; linked with `#pragma comment`). No third-party library. If audio cannot start, every call is a no-op.
- Existing music, footsteps, keypad, and UI sounds come from scripts/generate_audio.py; new interaction WAVs are generated by the C++ utility scripts/generate_interaction_audio.cpp and committed in assets/audio/. The utility extracts only the first five seconds of the supplied MP4 using Windows Media Foundation.
- Hooks: main.cpp (Ahmed) calls the audio lifecycle functions and scene-switch swoosh. Interaction.cpp plays the keypad, call, monitor scream, prompt chime, and action sounds; it updates the Scene 2 ring based on distance to the handset.

| Sound | When |
|-------|------|
| `background.mp3`, `background.wav`, then `music_jazz.wav` | The first playable track in `assets/audio/` loops across both rooms at 90/1000. Restart the game after adding a track. |
| `footstep_1..3.wav` | Every 0.42 s while the player walks (not during close-ups / the scare) |
| `dtmf_0..9.wav` | Each digit typed on the Scene 1 phone |
| `call_911.wav` | Enter on 911: ring + "Nine one one, what's your emergency?" |
| `scream.wav` | Monitor shows "YOU SHOULDN'T HAVE DONE THAT" |
| `interact_chime.wav` | "PRESS E TO INTERACT" appears for a new object |
| `swoosh.wav` | Switching between Scene 1 and Scene 2 |
| fan_switch.wav | Pressing E on the Scene 1 fan switch |
| computer_typing.wav | Pressing E on the Scene 1 computer |
| door_creak.wav | Pressing E on the Scene 1 door |
| scene2_phone_ring.wav | Looping while the player is within the Scene 2 phone's interaction range |
| scene2_phone_scream.wav | Pressing E to pick up the Scene 2 phone; exactly 5 seconds |
| drawer_slide.wav | Opening the Scene 2 drawer |
| paper_rustle.wav | Picking up the Scene 2 paper |
| chair_roll.wav | Chair wheel roll during the Scene 2 chair interaction |

## Player model handoff (Ahmed ↔ Mostafa)

| Item | Who | Notes |
|------|-----|-------|
| Load Assimp player into `LoadedScene::models` | Mostafa | Do not invent filenames in Ahmed’s branch |
| Set `LoadedScene::playerModelIndex` | Mostafa | `>= 0` enables real draw path in `main.cpp` |
| Feet at y≈0 / ground alignment | Mostafa | Ahmed places model at `player.position` |
| Uniform scale | Mostafa (retune) | Ahmed currently uses scale `1.0` placeholder |
| Forward-axis yaw correction | Coordinate | Ahmed uses `-yawDeg - 90` (same as cyan proxy) |

Until then: cyan proxy in TP/fixed/override; hidden in FP.

---

## Scene / Lighting — Mostafa / Mohamed

`Lighting::configureSceneSources` aims the Scene 1 central spotlight down at the aisle and positions the warm point light above reception. The monitor starts off and its power interaction is independent of the lights. The window, ceiling lights and supporting surfaces stay fixed so the horror animation cannot hide a source.

`main.cpp` starts with weak lighting and toggles the shared level once per L press. After the horror effect, `Lighting::applyIntensity` scales the diffuse and specular colors of each source on the frame copy. Ambient light stays unchanged. The fixtures use the scaled diffuse colors for their glow. `Lighting::updateRoomSources` selects the current room opening before the light uniforms are uploaded.

The lighting shader uses `waitingRoom` and `openingCenter` to project parallel light through the Scene 1 panes or the Scene 2 vent. Only the window mesh sets `windowMesh`. The draw loop clears that flag and the fixture emission before drawing the player. `drawObject` still sets `objectTint` before `Model::Draw`.

Scene 2 uses Dr Room nodes 03 (vent), 06 (bulb) and 09 (tube). The bulb follows socket 12 when the room expands. These fixtures and the tube housing (08) stay fixed during horror mode. A zero emission radius applies the emission color to the full mesh, used for the separate glass tube.

### Fixed camera cutaway handoff (Ahmed, 2026-12-09)

`CameraController.h` now has `SceneViewBounds { min, max }` and a `buildFrame` overload taking those 3D visual bounds. The older `SceneBounds` overload remains for existing callers/tests. `main.cpp` measures loaded model vertices once after both scenes load and uses the visual bounds for Top/Front/Side framing. `SceneBounds` remains the movement boundary.

The render loop selects cutaway by exact `SceneObject::id` and the effective camera: Scene 1 uses `wall_cube_008`, `ceiling_cube_009`, `windows_cube_012`, and `waiting_room_wall_board_cube_011`; Scene 2 uses `operating_room`. `lighting.frag` accepts `cutawayMode` (0 normal, 1 roof, 2 +Z front, 3 +X side) and `cutawayLimit` (world coordinate). `main.cpp` resets `cutawayMode` for every object and the player. An active interaction override always uses normal architecture; release returns to the saved fixed view cutaway.

**Coordination:** Mostafa should preserve/update Scene 1 architectural IDs if replacing split parts. Mohamed should keep the Scene 2 room shell identifiable as `operating_room`; a changed room asset needs manual review of its outer planes. This is an added camera API and shader uniform contract, so tell both scene owners before integrating their next changes.

Scene 1 Top also hides the noninteractive overhead fixture `fan_cylinder_008` so the player is visible from above; Mostafa should preserve or update this ID with any replacement fixture.

---

## Sampler + tint contract — implemented

| Uniform | Binding |
|---------|---------|
| `material.texture_diffuse1` | Unit 0 |
| `material.texture_specular1` | Unit 1 |
| `objectTint` | `SceneObject::animColor` / proxy tint |
