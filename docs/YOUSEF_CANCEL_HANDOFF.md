# Proposed Interaction::cancel change (Yousef approval required)

**Status:** Not applied on Ahmed’s branch. `src/Interaction.cpp` matches Batch 1 baseline `e7c7167`.

## Why Ahmed touched it in Batch 2 (reverted in 2.1)

Scene switch must restore the camera mode saved before an interaction override. Baseline `cancel` clears flags and calls `releaseOverride()`, but does **not** assign `app.cameraView = app.interaction.savedView`.

Ahmed temporarily put that restore inside `Interaction::cancel`. Batch 2.1 moved the restore into Ahmed-owned `Input` scene-switch instead, and restored Yousef’s file.

## Current Ahmed behavior (no Interaction.cpp edit)

On scene switch, Ahmed’s `Input` (local `switchToScene`):

1. If `Interaction::isActive` → remember `interaction.savedView`
2. Call `Interaction::cancel` (Yousef API)
3. Always `CameraController::releaseOverride()`
4. If was interacting → `state.cameraView = savedView`
5. Activate destination scene, spawn, clamp

## Proposed diff for Yousef (optional, cleaner long-term)

When Yousef owns end-of-interaction + cancel fully, restore saved view inside `cancel` so every caller gets correct behavior:

```diff
 void cancel(AppState& app, SceneInfo& /*scene*/)
 {
     // Law el player 8ayar el scene mid-interaction, cancel w restore.
     if (!app.interaction.active) return;
+    // Bn7afez 3ala el camera mode abl el interaction
+    app.cameraView = app.interaction.savedView;
     app.interaction.active = false;
     app.interaction.objectIndex = -1;
     app.interaction.elapsedSec = 0.0f;
     CameraController::releaseOverride();
 }
```

Also ensure `tryStart` sets `app.interaction.savedView = app.cameraView` before `requestOverride`.

After Yousef merges this, Ahmed can remove the duplicate `cameraView = savedView` from `Input` scene-switch (keep `releaseOverride` safety if desired).
