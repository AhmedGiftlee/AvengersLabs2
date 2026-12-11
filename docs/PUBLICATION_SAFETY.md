# Publication safety and candidate commit inventory

Repository is **public**. Do not publish materials without clear redistribution rights.  
No licenses were invented. Mohamed reports separate permission to include the supplied Detective and Dr Room files in this repository; the source CGTrader Royalty-Free terms alone do not grant raw-file redistribution. A permission document is not stored here.

## Must NOT be publicly committed (gitignored)

| Path | Reason |
|------|--------|
| `_reference/**` | University PDFs/ZIPs and local extracts |
| `*.zip` | Course archives |
| `third_party/include/**` | Bundled Assimp/GLFW/GLM/GLAD headers from Lab 4 ZIP |
| `third_party/lib/**` | Prebuilt `.lib` / `.exp` |
| `third_party/bin/**` | `assimp-vc143-mt.dll` |
| `assets/models/backpack/**` | LearnOpenGL/Sketchfab sample; no clear public grant in-tree |
| `x64/**`, build logs, `.vs/**` | Generated outputs |
| `assets/local_downloads/**` | Local staging copies of third-party downloads; final project assets belong in the non-ignored `assets/models/` paths below |

**Local install:** `scripts/setup_deps.ps1` after placing the Lab 4 ZIP in `_reference/`.

## Candidate SAFE to commit (team project work)

| Path | Notes |
|------|-------|
| `.gitignore` | |
| `AGENTS.md`, `CLAUDE.md`, `README.md` | |
| `.cursor/rules/project.mdc` | Cursor guidance only; not required to build |
| `AvengersLabs2.sln`, `.vcxproj`, `.vcxproj.filters` | VS Community / v143 |
| `scripts/setup_deps.ps1` | |
| `docs/**` | Including this file |
| `shaders/**` | Team/adapted GLSL |
| `assets/models/local_downloads/scene1_waiting_room/**` | Split OBJ scene, manifest, materials, and textures used by the C++ Scene 1 loader |
| `assets/models/player/detective/**` | Detective FBX and textures; included based on Mohamed's report of separate permission for this repository |
| `assets/models/scene2/dr_room/**` | Dr Room GLB with embedded textures; included based on Mohamed's report of separate permission for this repository |
| `third_party/README.md` | Setup only (no binaries) |
| `src/main.cpp`, `Common.h`, `Player.*`, `Input.*`, `CameraController.*`, `UI.*`, `Interaction.*`, `Animation.*`, `Scene*.`, `Lighting.*`, `FallbackTextures.*`, `stb_image_impl.cpp` | Team-authored foundation |

## Adapted university / LearnOpenGL / third-party **source** — commit with caution

These files are **adapted** from the Lab 4 template / LearnOpenGL-style teaching code. Full public redistribution permission from the university was **not** established in writing in this repo.

| File | Origin (as shipped in Lab 4 template) | Recommendation |
|------|----------------------------------------|----------------|
| `src/camera.h` | LearnOpenGL-style camera | Prefer commit for teammate reproducibility **or** extract via setup script if course forbids republishing template headers |
| `src/shader.h` | LearnOpenGL-style file-based Shader (+ `isLinked`) | Same |
| `src/mesh.h` | Lab 4 Mesh (team-modified fallbacks) | Same |
| `src/model.h` | Lab 4 Model (team-modified STB/path/fallbacks) | Same |
| `src/stb_image.h` | stb (Sean Barrett) | Usually OK with stb license notice; keep attribution |
| `src/glad.c` | GLAD generated loader | Prefer local via `setup_deps.ps1` (script already can refresh `src/glad.c`) **or** commit if team accepts GLAD terms |

**Safe local alternative if the team decides template sources must stay private:** extend `setup_deps.ps1` to also copy `camera.h` / `shader.h` / `mesh.h` / `model.h` / `stb_image.h` / `glad.c` from the Lab 4 ZIP into `src/`, and gitignore those paths. Current script already can refresh `glad.c`.

Preserve notices: backpack `source_attribution.txt` (local), `docs/THIRD_PARTY_NOTICES.md`, comments inside university headers.

## Cursor-specific files

`.cursor/rules/project.mdc` does not affect MSBuild. Safe to commit for AI consistency; optional for pure VS users.

## Recommended first commit contents

**Include:** solution/project, team `src/*` modules, shaders, docs, scripts, `.gitignore`, AGENTS/CLAUDE/README, `.cursor/rules`, `third_party/README.md`, and (team decision) adapted loader headers listed above.

**Exclude:** `_reference`, ZIPs, `third_party/{include,lib,bin}`, backpack assets, `x64` builds.

## After first commit

1. Clean clone on another folder/machine.  
2. Run `setup_deps.ps1`.  
3. Open `AvengersLabs2.sln` in VS → Debug|x64 → Ctrl+Shift+B → Ctrl+F5.
