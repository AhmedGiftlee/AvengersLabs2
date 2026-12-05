# Ahmed’s code guide (student-friendly)

This explains **your** Member 1 code so you can demo it to a TA.

## Big picture

Every frame (`main.cpp` loop):

1. Read input → move/look player, maybe switch scene/camera/horror.
2. Update interaction / horror objects / lights (teammates).
3. `CameraController::buildFrame` → view + projection matrices.
4. Draw 3D scene + player body (if allowed).
5. `UI::draw` → camera buttons overlay.

---

## `Player::forwardXZ` / `rightXZ` / `move` / `applyLook`

**What:** Horizontal facing and XZ movement; pitch for looking only.

**Where:** `Input::processHeldKeys` every frame while keys are held.

**Why:** PDF needs WASD relative to facing, on the ground plane, frame-rate independent.

**Math:**

- `yawDeg` → radians → `forward = (cos(yaw), 0, sin(yaw))`.
- `right = normalize(cross(forward, worldUp))`.
- Move: `position += normalize(dir) * speed * deltaTime` (Y forced to 0).
- Pitch clamped to [−89, +89] so `lookAt` never flips.

**TA Q:** Why ignore pitch when moving?  
**A:** So looking up does not make the player fly.

**Franco:** `// Hena bn7seb el movement 3ala 7asab el deltaTime`

---

## `deltaTime`

**What:** Seconds since last frame (`glfwGetTime` difference).

**Why:** Same speed on fast and slow PCs. Travel ≈ `speed * deltaTime`.

---

## `CameraController::buildFrame`

**What:** Builds the camera for the active mode (or override).

**Where:** Once per frame in `main` before drawing.

**Modes:**

| Mode | Projection | Eye |
|------|------------|-----|
| FP | perspective | eye height + `lookDirection` |
| TP | perspective | orbit behind player (pitch-aware) |
| Top/Front/Side | ortho | scene center + lift |

**lookAt:** `view = lookAt(eye, target, up)`.  
**perspective:** `perspective(fov, aspect, near, far)`.  
**ortho:** `ortho(-halfW, halfW, -halfH, halfH, …)` sized from `SceneBounds`.

**TA Q:** Why is Top’s up `(0,0,−1)`?  
**A:** View looks down −Y; world up `(0,1,0)` would be parallel to the view and break `lookAt`.

---

## Third-person pitch (`computeThirdPersonEyeTarget`)

**What:** Boom arm from look-at using clamped pitch.

**Math:** Same as look direction with pitch limited (~−30…+45), then  
`eye = target - toTarget * distance` (+ shoulder lift).

**TA Q:** Does this change player position?  
**A:** No — only the render camera.

---

## `applyCameraButton` / F4

**What:** One function for F1–F4 and UI clicks.

**F4:** Fixed → restore `previousPerspective`; else toggle FP ↔ TP. Edge-triggered so hold does not spam.

Ignored while `hasOverride()`.

---

## Override (`requestOverride` / `releaseOverride`)

**What:** Temporary perspective camera for interactions.

**Why:** Yousef focuses an object without permanently editing player nav state.

**Rules:** Does not write `PlayerState` or `cameraView`. Repeated requests only change the pose.

---

## Horror shake (Batch 3)

**What:** Time-based wobble on the **rendered** eye/target.

**Flow:**

1. Compute normal eye/target.
2. If `horrorEnabled`, add view-relative offset from `sin`/`cos(elapsedTime)`.
3. Build matrices from the temporary pose.

**Why not add to player?** Navigation, bounds, and interaction must stay stable.

**`setElapsedTime`:** Called each frame with `glfwGetTime()`.

**`computeHorrorOffset`:** Fresh offset every call — never `offset += …`.

**Single flag:** Only `AppState::horrorEnabled` (toggled by H in `Input`). There is no separate CameraController horror boolean.

**TA Q:** How do you turn it off cleanly?  
**A:** When `horrorEnabled` is false, skip the offset → exact normal pose, no drift.

**Franco:** `// Hena bnhaz el camera bas, mesh el player nafso`

---

## UI overlay

**What:** Ortho 2D quads + tiny bitmap font after 3D.

**Layout:** `computeCameraButtonLayout` shared by draw and mouse (DPI-aware).

**State:** Saves/restores depth, blend, program, VAO, VBO bind, textures, unpack alignment on atlas init.

**Horror label:** Reads `state.horrorEnabled` → `HORROR ON/OFF`.

---

## Scene switch (`Input::switchScene`)

**What:** Production path for keys 1/2 (and tests). Cancel interaction → release override → restore `savedView` if needed → set scene → spawn + clamp.

**Preserves:** `horrorEnabled`, and camera mode when not cancelling mid-interaction.

---

## Player draw (`shouldDrawBody` + `drawPlayerRepresentation`)

- Hidden in first-person (no self-block).
- Shown in TP, fixed views, and during override.
- Uses Mostafa’s `playerModelIndex` if set; else cyan proxy.
