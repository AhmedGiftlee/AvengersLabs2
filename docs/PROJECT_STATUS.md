# Project status

Last updated: 2026-12-07 (operating-room integration builds)
Coordinator: Ahmed

## What actually exists

- Lab 4–based VS solution; C++17 / v143 / x64 Debug+Release.
- Shared interfaces/stubs; smoke backpack path; AI docs.
- Clean-clone validation passed (Phase 1.4).
- Smoke spawn pulled back so the backpack fits on screen at startup.
- Scene 2 uses the CC BY 4.0 operating-room glTF; model transforms and base-color textures are enabled, with runtime appearance pending visual verification.

## Built / run

| Check | Result |
|-------|--------|
| Debug / Release x64 | **Succeeded on 2026-12-07 via Visual Studio MSBuild 18.11** (Debug shows LNK4098) |
| OpenGL context | `4.3.0` logged |
| Shader link | `model` + `lighting` linked=yes |
| Model load | Foundation smoke run loaded 79 meshes; updated operating-room runtime load pending |
| Horror lighting **state** | PASS |
| Visual textured backpack | **pass — verified by Ahmed in Visual Studio** (model + textures visible) |
| Visual objectTint / lighting on models | **pending / NOT VERIFIED** (primary draw still `model` shader) |
| Smoke framing | Spawn at z=7, backpack scale ~0.85; walk with WASD (S backs away). No scroll zoom in foundation. |

## Dependency install

```powershell
powershell -ExecutionPolicy Bypass -File scripts/setup_deps.ps1
```

Requires Lab 4 template ZIP in `_reference/`. See `docs/THIRD_PARTY_NOTICES.md`.

## CRT / LNK4098

Evidence: `dumpbin /DIRECTIVES` on `third_party/lib/glfw3.lib` → `/DEFAULTLIB:MSVCRT`. Assimp `assimp-vc143-mt.lib` showed **no** CRT DEFAULTLIB lines in the same inspection. Previous docs wrongly blamed Assimp.

Debug keeps `/MDd`. Attempting `/MD` + `_DEBUG` failed to link (`_CrtDbgReport` unresolved). LNK4098 remains a known non-fatal Debug warning from the university GLFW lib.

## Pending for teammates

Full cameras/UI, interactions, real scenes, lighting draw path, assets.

## Blockers before initial public commit

1. Confirm whether any `third_party` / backpack files may be published (currently gitignored).
2. Ahmed authorizes initial commit contents.
3. Clean-clone test after first commit.
