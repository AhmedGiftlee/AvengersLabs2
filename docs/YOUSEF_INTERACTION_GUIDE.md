# Yousef — Interaction & Animation guide (Member 2)

Branch: `youssef_mashaly` · Files: `src/Interaction.cpp`, `src/Animation.cpp`  
Status: **implemented; logic verified in a console test; NOT yet verified in the game window** (no interactive objects configured in scenes yet).

Logic verification (2026-12-06, MSVC `/W4`, 0 warnings, 49/49 checks pass): the interaction/animation files were linked with `Player.cpp` + `CameraController.cpp` from both `main` and `origin/feature/ahmed-player-camera`. Covered: I1, I2, I3, I12, I13, N6 (cancel), deltaTime at 30 vs 144 fps, all 4 animation types animate and restore, base transform never modified, empty focus pose fallback, H4 horror motion on/off. The test harness is not in the repo (it has its own `main`).

## Reply to Ahmed (cancel handoff)

`docs/YOUSEF_CANCEL_HANDOFF.md` proposal is **accepted and included**:

- `tryStart` saves `app.interaction.savedView = app.cameraView` before `requestOverride`.
- Normal finish and `cancel` share one ending: restore object → `releaseOverride()` → `app.cameraView = savedView` → clear state.
- `cancel` is safe to call when nothing is active (no-op), and must be called **before** switching the active scene so the correct object is reset.

Ahmed can now drop the duplicate `cameraView = savedView` in `Input` scene-switch (keeping an extra `releaseOverride()` is harmless).

## Interaction flow

1. E edge → `Interaction::tryStart`.
2. `findNearestEligible`: interactive objects only; XZ distance ≤ `interactionRange`; angle between `Player::forwardXZ` and direction-to-object ≤ `viewAngleThresholdDeg` (dot product vs cosine); nearest wins; else `-1` (no-op).
3. Save `savedView`, set active, `requestOverride(focusCamera)`.
4. `update` advances `elapsedSec += deltaTime`, calls `Animation::updateObjectAnimation`.
5. When `elapsedSec >= animationDurationSec` → restore object + release override + restore view.
6. E while active is ignored.

## How scene owners configure an interactive object (Mostafa / Mohamed)

Set these fields in `configureInteractions`:

```cpp
SceneObject& door = scene.info.objects[doorIndex];
door.interactive = true;
door.interactionRange = 2.5f;          // world units on XZ
door.viewAngleThresholdDeg = 45.0f;    // player must roughly face it
door.animationType = AnimationType::Rotate; // Translate / Rotate / Scale / Color
door.animationDurationSec = 2.0f;
door.focusCamera.position = door.basePosition + glm::vec3(0.0f, 1.2f, 1.8f);
door.focusCamera.target   = door.basePosition + glm::vec3(0.0f, 1.0f, 0.0f);
```

If `focusCamera` is left empty (position == target), a default pose in front of the object is used. Tune it so the object fills most of the screen (R22).

| Type | Default effect (goes out and comes back via `sin(PI * t)`) |
|------|-----|
| Translate | lift up 0.5 |
| Rotate | turn 90° around Y |
| Scale | grow +30% of base scale |
| Color | pulse to red via `objectTint` |

## Horror autonomous motion (R36)

`updateHorrorAutonomous` moves **non-interactive** objects only (small rattle, slow float, sway, dark-red tint pulse, different phase per object). Interactive objects are skipped because `main.cpp` calls this after `Interaction::update` and would overwrite the E animation. Horror off → objects restored every frame.

Note: `objectTint` is only visible once the draw shader applies it (see G6 in `TEST_CHECKLIST.md`).

## Tests still to run in Visual Studio

I1 too far, I2 bad angle, I3 nearest wins, I12 reset after interaction, I13 hold E, N6 switch mid-interaction, H4 horror objects.
