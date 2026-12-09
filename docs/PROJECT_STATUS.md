# Project status

Last updated: 2026-12-09 (Scene 2 separate props removed; targets incomplete)
Coordinator: Ahmed Hesham (`feature/ahmed-player-camera`)

## What exists

- Batches 1–3: movement, cameras, UI, scene switch, override, horror shake.
- **Batch 3.1:** C13 restore vs pre-override baseline; C14 uses `Input::switchScene`; removed redundant horror setter; handoff manual steps; `docs/SUBMISSION_PACKAGING.md`.
- Lab 4–based VS solution; C++17 / v143 / x64 Debug+Release.
- The tracked Scene 2 fallback uses the CC BY 4.0 operating-room glTF; model transforms and base-color textures are enabled, with runtime appearance pending visual verification.
- The local Dr Room preparation script now doubles the previous wall/floor/ceiling shell size across X/Z and moves built-in object positions proportionally while keeping each mesh at its authored size. Scene 2 bounds were widened for the larger shell; runtime fit and door alignment still need a visual check.
- Mohamed's branch now prefers the locally prepared CGTrader Dr Room glTF when present and falls back to the tracked CC BY room on clean clones. The conversion and external texture paths were verified; runtime appearance is still pending.
- The Dr Room layout loads only the room model, including its built-in furnishings. No separate props or interactions are active in Scene 2; all separate prop source files remain untouched. One model object and zero interactions remain below the Scene 2 targets of eight models and four interactions.

## Build / run

| Check | Result |
|-------|--------|
| Debug / Release x64 | Succeeded on 2026-12-07 via Visual Studio MSBuild 18.11 (Debug shows LNK4098) |
| Current Scene 2 Debug / Release compile | Compile-only passed in both configurations after removing the first-aid box; full link and runtime verification are still pending |
| OpenGL context | `4.3.0` logged |
| Shader link | `model` + `lighting` linked=yes |
| Startup suites incl. horror camera | **PASS** (after 3.1) |
| Batch 3 horror visual | **NOT VERIFIED by agent** — see `AHMED_HANDOFF.md` manual steps |
| Model load | Foundation smoke run loaded 79 meshes; Dr Room conversion contains 51 mesh objects and 49 PNG images; runtime Assimp load pending |
| Horror lighting **state** | PASS |
| Visual objectTint / lighting on models | **pending / NOT VERIFIED** |
| Teammate assets / interact | **pending** |

## Commit

Ask Ahmed before commit/push. Do not relocate shared docs yet.
