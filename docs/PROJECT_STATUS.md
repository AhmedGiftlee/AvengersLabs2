# Project status

Last updated: 2026-12-10 (Scene 2 sink wall alignment adjusted; visual run pending)
Last updated: 2026-12-09 (Scene 2 separate props removed; targets incomplete)
Last updated: 2026-12-09 (fixed camera cutaway implementation and startup validation)
Coordinator: Ahmed Hesham (`feature/ahmed-player-camera`)

## What exists

- Batches 1–3: movement, cameras, UI, scene switch, override, horror shake.
- **Batch 3.1:** C13 restore vs pre-override baseline; C14 uses `Input::switchScene`; removed redundant horror setter; handoff manual steps; `docs/SUBMISSION_PACKAGING.md`.
- Lab 4–based VS solution; C++17 / v143 / x64 Debug+Release.
- The tracked Scene 2 fallback uses the CC BY 4.0 operating-room glTF; model transforms and base-color textures are enabled, with runtime appearance pending visual verification.
- The C++ Assimp loader expands the local Dr Room shell across X/Z, keeps desk contents grouped with their desk, moves the sink and drain 0.5 units along +X toward the right wall, and places the player inside the room. It loads the GLB's embedded textures directly and makes each mesh-bearing node a separate model. No Scene 2 objects are configured for E interactions. Runtime fit and sink placement still need a visual check.
- Mohamed's branch prefers the local CGTrader Dr Room GLB when present and falls back to the tracked CC BY room on clean clones. The original GLB is git-ignored, so a clean clone uses the tracked fallback unless the local model is supplied.
- The local Dr Room preparation script now doubles the previous wall/floor/ceiling shell size across X/Z and moves built-in object positions proportionally while keeping each mesh at its authored size. Scene 2 bounds were widened for the larger shell; runtime fit and door alignment still need a visual check.
- The tracked Scene 2 fallback uses the CC BY 4.0 operating-room glTF; its runtime appearance was inspected in captured frames on 2026-12-09.
- Mohamed's branch now prefers the locally prepared CGTrader Dr Room glTF when present and falls back to the tracked CC BY room on clean clones. The conversion and external texture paths were verified; runtime appearance is still pending.
- The Dr Room layout loads only the room model, including its built-in furnishings. No separate props or interactions are active in Scene 2; all separate prop source files remain untouched. One model object and zero interactions remain below the sScene 2 targets of eight models and four interactions.

## Build / run

### 2026-12-09 integrated fixed camera work

- Top/Front/Side cutaway selection and visual-bounds orthographic framing are implemented. Scene 1 uses exact split-part IDs; Scene 2's tracked fallback room uses an outer-surface shader cut on `operating_room`. The local Dr Room variant is absent on this machine, so its appearance is unverified.
- Debug x64 and Release x64 both built with MSBuild 18.11. Debug reported the existing LNK4098 warning; Release built cleanly.
- Both executables started with OpenGL 4.3; model, lighting, and UI shaders linked. Existing startup suites and new fixed-framing/cutaway-mode tests passed in both configurations.
- Agent inspected captured OpenGL frames for Top/Front/Side and FP/TP in both loaded scenes. The first Side capture remained obstructed; an adjusted +X cut then exposed interiors in both scenes. Captures showed the floor and furnishings retained, and perspective rendering restored the shell. The local Dr Room asset was absent, so only the tracked Scene 2 fallback was visually inspected.
- Scene 1's overhead fan initially covered the player in Top; hiding that separate noninteractive ceiling fixture in Top made the cyan player proxy visible in a repeat capture.
- **Interactive Visual Studio acceptance remains pending:** click UI buttons, move against hidden walls, switch scenes, run interactions, toggle horror, and resize. Scene 1's third-person spawn frame showed a wall filling the view; this was existing perspective camera behavior and needs manual review.

| Check | Result |
|-------|--------|
| Debug / Release x64 | Succeeded on 2026-12-07 via Visual Studio MSBuild 18.11 (Debug shows LNK4098) |
| Current Scene 2 Debug / Release | C++ compile targets pass in both configurations; full Debug link failed with LNK1104 opening the existing EXE, while full Debug/Release links also report LNK1101 (`MSPDB140.DLL` version mismatch); runtime visual check is pending |
| Current Scene 2 Debug / Release compile | Compile-only passed in both configurations after removing the first-aid box; full link and runtime verification are still pending |
| Debug / Release x64 | Both succeeded on 2026-12-09 via Visual Studio MSBuild 18.11 (Debug shows existing LNK4098) |
| Current Scene 2 Debug / Release compile | Both linked successfully on 2026-12-09; prior MSPDB140.DLL issue did not recur |
| OpenGL context | `4.3.0` logged |
| Shader link | `model`, `lighting`, and `ui` linked=yes in Debug and Release |
| Startup suites incl. horror camera, fixed framing, cutaway dispatch | **PASS** in Debug and Release on 2026-12-09 |
| Batch 3 horror visual | **NOT VERIFIED by agent** — see `AHMED_HANDOFF.md` manual steps |
| Model load | Scene 1 loaded 51 objects; tracked Scene 2 room loaded 90 Assimp meshes. Local Dr Room runtime remains unverified. |
| Horror lighting **state** | PASS |
| Visual objectTint / lighting on models | **pending / NOT VERIFIED** |
| Teammate assets / interact | **pending** |

## Commit

Ask Ahmed before commit/push. Do not relocate shared docs yet.
