# Controls

Shared keyboard mapping. Continuous = held; single-press = edge-triggered.

| Key | Action | Held vs single-press | Owner |
|-----|--------|----------------------|-------|
| W / S | Move forward / backward (XZ, facing-relative) | Held | Ahmed |
| A / D | Move left / right (XZ, facing-relative) | Held | Ahmed |
| Arrow Left / Right | Turn yaw | Held | Ahmed |
| Arrow Up / Down | Look pitch (−89…+89°); also tilts third-person orbit | Held | Ahmed |
| E | Interact (press again to hang up the phone / turn off the monitor / close the drawer / put the paper back). When E would work, the screen shows "PRESS E TO INTERACT WITH ..." and the object glows | **Single-press (edge)** | Ahmed input → Yousef interaction |
| 0–9 (and numpad) | **Phone only:** dial digits while the handset is picked up | Edge | Yousef |
| Enter / Backspace | **Phone only:** call ("PHONE IS BLOCKED NOW"; **911** starts the scare: 4 s call, monitor message, 5 s horror) / delete last digit | Edge | Yousef |
| 1 | Switch to Scene 1 (no-op if already Scene 1) | Edge | Ahmed |
| 2 | Switch to Scene 2 (no-op if already Scene 2) | Edge | Ahmed |
| H | Toggle horror flag | Edge | Ahmed (+ Mohamed lights, Yousef objects) |
| F1 | Top view (ortho) — also on-screen button | Edge | Ahmed |
| F2 | Front view (ortho) — also on-screen button | Edge | Ahmed |
| F3 | Side view (ortho) — also on-screen button | Edge | Ahmed |
| F4 | Perspective restore/toggle — also on-screen button | Edge | Ahmed |
| L | Toggle animated light intensity | Edge toggle | Mohamed |
| Escape | Exit | Press | Ahmed |
| Mouse LMB | Optional: click a camera button (same `applyCameraButton`) | Edge | Ahmed |

## F4 perspective behavior

1. If current mode is Top/Front/Side → restore `AppState::previousPerspective`.
2. If already first-person → switch to third-person (and update `previousPerspective`).
3. If already third-person → switch to first-person (and update `previousPerspective`).
4. Entering a fixed view (F1–F3) from a perspective mode saves that perspective into `previousPerspective`.

Holding F4 does **not** toggle every frame (edge detection).  
While an interaction camera override is active, F1–F4 and UI buttons are **ignored**.

## Scene switch

- Cancels active interaction (`Interaction::cancel`) and releases any camera override.
- Spawns at destination `playerSpawn` and clamps to destination bounds.
- Preserves camera mode (unless cancel restored `savedView`) and `horrorEnabled`.
- Does not reload models.

## Conflict-resolution rules

1. **E is reserved for interaction.**
1b. **While the phone is picked up, 1/2 dial digits instead of switching scenes, and Esc does not quit.** After hanging up (E), 1/2 and Esc work normally again.
2. Interaction eligibility uses **logical player position + forwardXZ**, not the overhead camera eye.
3. Scene switch during an active interaction: **cancel → restore object (Yousef) → release camera override → switch → spawn**.
4. Horror remains toggleable during interactions.
5. Player logical facing is independent of Top/Front/Side camera placement.
6. Keyboard and on-screen buttons share `CameraController::applyCameraButton`.

## Status (Ahmed Batch 3)

Implemented: WASD, arrows, F1–F4 + visible buttons, mouse hits, 1/2, H (horror **camera shake**), E edge, Escape, override API.  
UI status line shows `HORROR ON` / `HORROR OFF`.  
Still pending teammates: real player asset (Mostafa), interaction animations (Yousef).
