# Project status

Last updated: 2026-12-10 (Scene 2 sink wall alignment adjusted; visual run pending)
Coordinator: Ahmed Hesham (`feature/ahmed-player-camera`)

## What exists

- Batches 1–3: movement, cameras, UI, scene switch, override, horror shake.
- **Batch 3.1:** C13 restore vs pre-override baseline; C14 uses `Input::switchScene`; removed redundant horror setter; handoff manual steps; `docs/SUBMISSION_PACKAGING.md`.
- Lab 4–based VS solution; C++17 / v143 / x64 Debug+Release.
- The tracked Scene 2 fallback uses the CC BY 4.0 operating-room glTF; model transforms and base-color textures are enabled, with runtime appearance pending visual verification.
- The C++ Assimp loader expands the local Dr Room shell across X/Z, keeps desk contents grouped with their desk, moves the sink and drain 0.5 units along +X toward the right wall, and places the player inside the room. It loads the GLB's embedded textures directly and makes each mesh-bearing node a separate model. No Scene 2 objects are configured for E interactions. Runtime fit and sink placement still need a visual check.
- Mohamed's branch prefers the local CGTrader Dr Room GLB when present and falls back to the tracked CC BY room on clean clones. The original GLB is git-ignored, so a clean clone uses the tracked fallback unless the local model is supplied.

## Build / run

| Check | Result |
|-------|--------|
| Debug / Release x64 | Succeeded on 2026-12-07 via Visual Studio MSBuild 18.11 (Debug shows LNK4098) |
| Current Scene 2 Debug / Release | C++ compile targets pass in both configurations; full Debug link failed with LNK1104 opening the existing EXE, while full Debug/Release links also report LNK1101 (`MSPDB140.DLL` version mismatch); runtime visual check is pending |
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
