# Ahmed Hesham — Member 1 handoff

Branch: `feature/ahmed-player-camera`  
Course: DMET 502 Project 2 — The Forgotten Hospital  
Last updated: 2026-12-05 (Batch 3.1)

## Implemented Member 1 functionality

| Feature | Status |
|---------|--------|
| WASD time-based XZ movement (normalized diagonal) | Implemented + verified (Batch 1 + Ahmed VS) |
| Arrow yaw/pitch (−89…+89); no flying | Implemented + verified |
| Scene bounds clamp | Implemented + verified |
| First / third person (+ TP pitch orbit) | Implemented + verified |
| Top / Front / Side ortho framing | Implemented (provisional height; final hospital framing = integration) |
| Four on-screen camera buttons + F1–F4 | Implemented + verified (Batch 2 VS) |
| Scene 1 ↔ 2 switch, spawn, horror flag preserve | Implemented + verified (Batch 2 VS + C14 `Input::switchScene`) |
| Interaction camera override API | Implemented + console-tested (end-to-end = Yousef) |
| Player body visibility + Mostafa model hook | Implemented (cyan proxy until asset) |
| Horror camera shake (H) | Implemented + console C01–C15 PASS; **manual visual pending Ahmed** |

## Owned source files

- `src/main.cpp` (integration)
- `src/Player.h` / `Player.cpp`
- `src/Input.h` / `Input.cpp` (`switchScene` is the production 1/2 path)
- `src/CameraController.h` / `CameraController.cpp`
- `src/UI.h` / `UI.cpp`
- `shaders/ui.vert` / `shaders/ui.frag`
- Docs: `AHMED_HANDOFF.md`, `AHMED_CODE_GUIDE.md`, `YOUSEF_CANCEL_HANDOFF.md`

## Shared interfaces

- `AppState::horrorEnabled` — **only** horror toggle (no `setHorrorShakeEnabled`).
- `CameraController::requestOverride` / `releaseOverride` / `hasOverride`.
- `CameraController::applyCameraButton` — keyboard + UI.
- `Input::switchScene` — keys 1/2 and tests.
- `LoadedScene::playerModelIndex` — Mostafa sets when player model is ready.
- Scene switch cancel handoff: `docs/YOUSEF_CANCEL_HANDOFF.md`.

## Keyboard controls

See `docs/CONTROLS.md`. Summary: WASD, arrows, E, 1/2, H, F1–F4, L (Mohamed), Esc. Mouse can click camera buttons.

## Camera buttons

`F1 TOP` / `F2 FRONT` / `F3 SIDE` / `F4 PERS`. One row if width ≥ 520, else 2×2. Perspective highlight covers FP and TP. F4 restore/toggle unchanged from Batch 1. Ignored during override.

## Override contract (Yousef)

1. Save `savedView` → `requestOverride(focus)` → `active = true`.
2. While active: override pose (+ optional horror render shake); F-keys ignored.
3. End: restore object → `releaseOverride()` → `cameraView = savedView`.
4. Scene switch: Ahmed calls `cancel` + `releaseOverride` + restores `savedView` in `Input::switchScene`.

## Horror camera behavior

- Time-based sin/cos offsets via `setElapsedTime` + `computeHorrorOffset`.
- Applied **after** normal eye/target; does **not** write `PlayerState`.
- Amplitudes: perspective / fixed / override (`HorrorShakeSettings`).
- H off → exact normal pose (no drift).
- Works in FP, TP, Top, Front, Side, and during override.
- UI shows `HORROR ON` / `HORROR OFF`.

## Manual Batch 3 acceptance (Visual Studio)

Open `AvengersLabs2.sln` → **Debug | x64** → working directory = project root → Ctrl+F5.

1. Confirm console: horror lighting, math, override, UI layout, **Horror camera shake tests: PASS**, `Shader 'ui' linked=yes`.
2. Default third-person: press **H** — camera should visibly wobble; UI shows `HORROR ON`.
3. Move with **WASD** while horror is on — still controllable; not nauseatingly extreme.
4. **F4** to first-person — shake still visible; cyan body hidden.
5. **F1 / F2 / F3** — shake visible in fixed views; whole smoke scene still framed.
6. Press **H** again — shake stops immediately; no position/orientation drift; UI `HORROR OFF`.
7. **H** on → key **2** → key **1** — horror stays on across scenes; spawn resets.
8. Arrow look in TP with horror on — pitch orbit still works.
9. Resize narrow (~320px wide) — four buttons still usable; horror label readable if height allows.
10. Escape to quit.

Do **not** mark visual H2 pass until these steps succeed on Ahmed’s machine.

## Player model (Mostafa)

1. Load Assimp model into `LoadedScene::models`.
2. Set `playerModelIndex`.
3. Retune scale / ground / forward yaw (`main.cpp` `drawPlayerRepresentation`).

Until then: cyan proxy (not a completed PDF player-model requirement).

## Integration for Yousef / Mohamed

- Yousef: wire `tryStart`/`update` to override API; accept cancel handoff; horror autonomous objects.
- Mohamed: horror lighting from `horrorEnabled`; do not own camera shake.

## Known limitations

- Fixed-view vertical extent is provisional (`provisionalSceneHeight = 6`).
- Smoke backpack ≠ hospital environment.
- Cyan cube ≠ imported player.
- Full interaction E2E not verified without Yousef.
- LNK4098 CRT warning accepted temporarily.

## Verified tests

- Console: player math, override, UI layout, horror lighting state, horror camera C01–C15 (Batch 3.1 C13/C14 fixed), Debug/Release builds.
- Ahmed VS: Batch 1 + Batch 2 acceptance.
- Batch 3 horror **visual**: pending Ahmed (steps above).

## Remaining team acceptance

Hospital assets, eight interactions, Phong lighting visuals, full horror (camera+lights+objects) demo, submission video.

## Submission packaging

See `docs/SUBMISSION_PACKAGING.md` — keep AI/agent docs in the development repo; final ZIP uses an allowlist of project sources only.
