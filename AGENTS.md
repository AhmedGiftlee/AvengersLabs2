# AGENTS.md — AvengersLabs2 (DMET 502 Project 2)

Canonical entry point for every AI agent working on this repository.

## Project identity

| Field | Value |
|-------|-------|
| Course | DMET 502 Computer Graphics, Winter 2026 |
| University | German University in Cairo |
| Project | Project 2 — 3D World Navigation |
| Working title | The Forgotten Hospital |
| Deadline | Saturday, December 12, 2026 @ 11:59 PM |
| Repo | https://github.com/AhmedGiftlee/AvengersLabs2.git |
| Team coordinator | Ahmed |

This is an explorable horror environment (two hospital scenes). It is **not** a combat game.

## Before any implementation

1. Identify which teammate you are assisting (Ahmed / Yousef / Mostafa / Mohamed).
2. Read this file completely.
3. Read `docs/PROJECT_REQUIREMENTS.md` (PDF is highest authority).
4. Read `docs/TEAM_MAP.md` and `docs/TEAM_TASKS.md` for ownership.
5. Read `docs/INTERFACES.md` and `docs/ARCHITECTURE.md`.
6. Read `docs/UNIVERSITY_STYLE.md` and `docs/PROJECT_STATUS.md`.
7. Do **not** implement another member’s modules unless Ahmed explicitly requests a shared fix.
8. Shared interface changes require coordination and an update to `docs/INTERFACES.md`.

## Team identities and branches

| Member | Number | Branch | Owns |
|--------|--------|--------|------|
| Ahmed | 1 | `feature/ahmed-player-camera` | Entry point, player, input, cameras, UI, scene switch, horror camera input |
| Yousef | 2 | `feature/yousef-interactions` | Interaction system, animations, horror object motion |
| Mostafa | 3 | `feature/mostafa-models-scene1` | Assimp/models, Scene shared types, Scene 1 |
| Mohamed | 4 | `feature/mohamed-lighting-scene2` | Lighting, shaders, Scene 2 |

Exact file ownership: `docs/TEAM_MAP.md`.

## University source of truth

1. `_reference/Graphics Proj2 Decsription.pdf` is the highest authority for requirements.
2. Lab 4 model-loading template is the code foundation.
3. Lab 5 lighting examples guide Phong / multi-light shaders.
4. Conservative team targets in `docs/PROJECT_REQUIREMENTS.md` are **not** official rubric items — label them clearly.
5. Do not invent submission form URLs or surnames/GitHub usernames.

## Student-level coding rules

- C++17, Visual Studio 2022-compatible (toolset **v143**), x64 Debug/Release.
- OpenGL **4.3 core** / GLSL **430** matching labs (PDF minimum is 3.3 — change both context and shaders together if required).
- Libraries: GLFW, GLAD, GLM, Assimp, stb_image (bundled Lab 4 artifacts under `third_party/`).
- Preserve university patterns: `Camera`, `Shader`, `Model`, `Mesh`, `shader.use()`, `setMat4`/`setVec3`, `deltaTime`, GLM transforms, VAO/VBO/EBO.
- Prefer simple structs, functions, vectors, loops, and straightforward classes.
- **Forbidden:** ECS, large inheritance trees, design-pattern frameworks, heavy TMP, extra engines, unnecessary libraries.
- Descriptive English names.
- Add useful Egyptian Franco comments for non-obvious student logic, for example:
  - `// Hena bn7seb el distance ben el player wel object`
  - `// Law el player b3eed, el interaction mesh hat7sal`
  - `// Hena bn3mel reset lel object ba3d el animation`
  - `// deltaTime 3ashan el movement mayet8ayarsh ma3 el FPS`
- Do not spam meaningless comments or rewrite university/third-party comments.
- Every feature change must include a short explanation the student can use to demo the code.

## Scope restrictions

Do **not** add enemies, health, weapons, quests, physics engines, inventory, or unrelated gameplay.

Do **not** download models unless the assisted student asks and `docs/ASSET_REGISTRY.md` is updated with license/source first.

Do **not** mark planned work as complete in `docs/PROJECT_STATUS.md`.

Audio is optional bonus — assign only after mandatory features work.

## Git safety

- `main`: stable integrated project.
- `setup/project-foundation`: shared setup/docs (this phase).
- Feature branches listed above originate from the reviewed foundation.
- Never force-push, delete remote branches, overwrite unrelated files, auto-merge, or change remotes.
- Never commit or push without Ahmed’s explicit instruction.
- Keep `_reference/`, ZIPs, secrets, and generated binaries out of commits (see `.gitignore`).

## Build and validation

- Open `AvengersLabs2.sln` in Visual Studio.
- Working directory must be the project root (configured in the vcxproj).
- Assimp DLL is copied to the output folder by a post-build event.
- A successful C++ link is **not** proof that shaders compiled or textures rendered — verify runtime separately.
- Update `docs/PROJECT_STATUS.md` and `docs/TEST_CHECKLIST.md` after verified work.

## Explain changes to the student

When you implement something, explain in simple language:

1. What changed.
2. Why it was needed for the PDF/lab requirements.
3. How the student can demonstrate it.

Then update project status only for work that was actually built or run.
