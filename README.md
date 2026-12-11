# AvengersLabs2 — DMET 502 Project 2

Explorable horror 3D world (**The Forgotten Hospital**) for the German University in Cairo, DMET 502 Computer Graphics, Winter 2026.

**Deadline:** Saturday, December 12, 2026 @ 11:59 PM.

**Primary tools:** Visual Studio Community (v143) to build, run, and debug. Cursor / Codex for AI coding help. The project does **not** depend on Cursor to compile.

## Team

| Member | Focus |
|--------|--------|
| Ahmed | Coordinator; player, cameras, input, UI |
| Yousef | Interactions and animations |
| Mostafa | Models, shared scene system, Scene 1 |
| Mohamed | Lighting, shaders, Scene 2 |

See [`docs/TEAM_MAP.md`](docs/TEAM_MAP.md).

---

## Beginner setup (Windows)

### 1. Clone the repository

```powershell
git clone https://github.com/AhmedGiftlee/AvengersLabs2.git
cd AvengersLabs2
```

### 2. Create the local `_reference` folder

```powershell
mkdir _reference
```

This folder is gitignored. Keep university ZIPs and PDFs here only on your PC.

### 3. Obtain the Lab 4 model-loading ZIP

Copy the course file into `_reference/`:

`DMET502 - Lab 4 Template - 3D models (Other).zip`

(Do not commit this ZIP.)

### 4. Run the dependency setup script

From the **repo root**:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\setup_deps.ps1
```

This extracts Assimp/GLFW/GLAD/GLM headers and libs into `third_party/` and the Assimp DLL into `third_party/bin/`. It may also extract the optional Lab 4 backpack sample; the current scenes do not load that sample. Scene 1, the Dr Room, and Detective model files are present under `assets/models/` in this branch's working copy.

Licensing notes: [`docs/THIRD_PARTY_NOTICES.md`](docs/THIRD_PARTY_NOTICES.md).

### 5. Open the solution in Visual Studio

1. Install **Visual Studio Community** with workload **Desktop development with C++**.
2. Confirm toolset **MSVC v143** is available.
3. Double-click `AvengersLabs2.sln` (or File → Open → Project/Solution).

There is only this one solution — no separate Cursor project.

### 6. Select Debug or Release and x64

In the Visual Studio toolbar:

- Configuration: **Debug** or **Release**
- Platform: **x64** (not Win32)

### 7. Build with Ctrl+Shift+B

Or **Build → Build Solution**.

Expect a successful link. Debug may show warning **LNK4098** (university `glfw3.lib` vs Debug CRT). That is documented and non-fatal.

Post-build copies `assimp-vc143-mt.dll` next to the `.exe`.

### 8. Run with Ctrl+F5

Or **Debug → Start Without Debugging**.

Working directory is the **project root** (`$(ProjectDir)`), so these relative paths work:

- `shaders/model.vert`, `shaders/model.frag`, …
- `assets/models/local_downloads/scene1_waiting_room/scene1_parts.tsv`
- `assets/models/scene2/dr_room/Opration_Theater.glb`
- `assets/models/player/detective/Detective.fbx`

The current scene models and textures are included under repository asset paths; no Python asset-generation step is needed for this checkout.

Console should print OpenGL version, shader link status, mesh counts, and horror state PASS.

### 9. Open the same folder in Cursor (optional)

File → Open Folder → select the cloned repo. Use Cursor for editing and AI agents. Always build/run in Visual Studio unless you knowingly use MSBuild.

### 10. AI docs for Cursor / Codex

Before implementing features, agents and teammates should read:

1. [`AGENTS.md`](AGENTS.md) — entry point  
2. [`docs/INTERFACES.md`](docs/INTERFACES.md) — module contracts  
3. [`docs/TEAM_MAP.md`](docs/TEAM_MAP.md) / [`docs/TEAM_TASKS.md`](docs/TEAM_TASKS.md)  
4. [`docs/PROJECT_STATUS.md`](docs/PROJECT_STATUS.md)

Claude shortcut: [`CLAUDE.md`](CLAUDE.md).

---

## Prerequisites (summary)

- Windows 10/11 x64  
- Visual Studio Community 2022+ with **v143**  
- OpenGL **4.3** core capable GPU/driver (PDF minimum 3.3)

## Controls (proposed; partial in foundation)

[`docs/CONTROLS.md`](docs/CONTROLS.md) — WASD, arrows, E, 1/2, H, F1–F4, L, Esc.

## Branches (after initial commit)

- `main` — stable  
- `feature/ahmed-player-camera`  
- `feature/yousef-interactions`  
- `feature/mostafa-models-scene1`  
- `feature/mohamed-lighting-scene2`

## Status

Foundation smoke path builds and links shaders. Full gameplay is **not** done. Visual textured rendering / tint / lighting appearance: **NOT VERIFIED** until someone confirms in the VS window.

Details: [`docs/PROJECT_STATUS.md`](docs/PROJECT_STATUS.md) · publication rules: [`docs/PUBLICATION_SAFETY.md`](docs/PUBLICATION_SAFETY.md)

## Documentation index

| Doc | Purpose |
|------|---------|
| `docs/PROJECT_REQUIREMENTS.md` | PDF requirements |
| `docs/UNIVERSITY_STYLE.md` | Lab 4/5 style |
| `docs/ARCHITECTURE.md` | App flow |
| `docs/INTERFACES.md` | Signatures |
| `docs/TEAM_TASKS.md` | Per-member work |
| `docs/ASSET_REGISTRY.md` | Model slots |
| `docs/TEST_CHECKLIST.md` | Tests |
| `docs/SUBMISSION_CHECKLIST.md` | Submit / video |
| `docs/THIRD_PARTY_NOTICES.md` | Dep licenses |
| `docs/PUBLICATION_SAFETY.md` | What may be committed |
