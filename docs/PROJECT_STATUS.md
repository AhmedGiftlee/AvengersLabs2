# Project status

Last updated: 2026-12-02 (Phase 1.3 final foundation corrections)  
Coordinator: Ahmed

## What actually exists

- Unborn `main` (no commits yet); local files untracked / partially gitignored for deps.
- Lab 4–based VS solution; C++17 / v143 / x64 Debug+Release.
- Shared interfaces/stubs; smoke backpack path; AI docs.
- Phase 1.1 fixes for Codex F1–F9 (see correction report in chat / docs updates).

## Built / run (after Phase 1.1)

| Check | Result |
|-------|--------|
| Debug x64 rebuild | **Succeeded** (LNK4098 warning from glfw3/MSVCRT) |
| Release x64 rebuild | **Succeeded** |
| OpenGL context | `OpenGL version: 4.3.0 - Build 31.0.101.4255` |
| Shader link (GL query) | `model` linked=yes; `lighting` linked=yes |
| Model load | Scene1 meshes=79; Scene2 meshes=79 (backpack) |
| Horror lighting **state** tests | `PASS` (sequences 1–3) |
| Visual textured backpack | **NOT VERIFIED** |
| Visual objectTint / lighting on models | **NOT VERIFIED** (primary draw still `model` shader) |
| Texture fallback edge-case code | Fixed in `model.h` / `mesh.h` (failed specular→gray; no-diffuse→magenta on unit 0) — deliberate bad-path runtime test still pending |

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
