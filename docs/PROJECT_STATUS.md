# Project status

Last updated: 2026-12-07 (Ahmed Batch 3.1 merged with Mohamed operating-room integration)  
Coordinator: Ahmed Hesham (`feature/ahmed-player-camera`)

## What exists

- Batches 1–3: movement, cameras, UI, scene switch, override, horror shake.
- **Batch 3.1:** C13 restore vs pre-override baseline; C14 uses `Input::switchScene`; removed redundant horror setter; handoff manual steps; `docs/SUBMISSION_PACKAGING.md`.
- Lab 4–based VS solution; C++17 / v143 / x64 Debug+Release.
- Scene 2 uses the CC BY 4.0 operating-room glTF; model transforms and base-color textures are enabled, with runtime appearance pending visual verification.

## Build / run

| Check | Result |
|-------|--------|
| Debug / Release x64 | Succeeded on 2026-12-07 via Visual Studio MSBuild 18.11 (Debug shows LNK4098) |
| OpenGL context | `4.3.0` logged |
| Shader link | `model` + `lighting` linked=yes |
| Startup suites incl. horror camera | **PASS** (after 3.1) |
| Batch 3 horror visual | **NOT VERIFIED by agent** — see `AHMED_HANDOFF.md` manual steps |
| Model load | Foundation smoke run loaded 79 meshes; updated operating-room runtime load pending |
| Horror lighting **state** | PASS |
| Visual objectTint / lighting on models | **pending / NOT VERIFIED** |
| Teammate assets / interact | **pending** |

## Commit

Ask Ahmed before commit/push. Do not relocate shared docs yet.
