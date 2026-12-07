# Project status

Last updated: 2026-12-08 (local Dr Room Scene 2 integration prepared)
Coordinator: Ahmed Hesham (`feature/ahmed-player-camera`)

## What exists

- Batches 1–3: movement, cameras, UI, scene switch, override, horror shake.
- **Batch 3.1:** C13 restore vs pre-override baseline; C14 uses `Input::switchScene`; removed redundant horror setter; handoff manual steps; `docs/SUBMISSION_PACKAGING.md`.
- Lab 4–based VS solution; C++17 / v143 / x64 Debug+Release.
- The tracked Scene 2 fallback uses the CC BY 4.0 operating-room glTF; model transforms and base-color textures are enabled, with runtime appearance pending visual verification.
- Mohamed's branch now prefers the locally prepared CGTrader Dr Room glTF when present and falls back to the tracked CC BY room on clean clones. The conversion and external texture paths were verified; runtime appearance is still pending.

## Build / run

| Check | Result |
|-------|--------|
| Debug / Release x64 | Succeeded on 2026-12-07 via Visual Studio MSBuild 18.11 (Debug shows LNK4098) |
| Current Scene 2 Debug / Release compile | C++ compilation passed; both link steps stopped with LNK1101 (incorrect MSPDB140.DLL version) in this Visual Studio installation |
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
