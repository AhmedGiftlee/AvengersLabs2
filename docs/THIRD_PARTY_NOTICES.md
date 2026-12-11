# Third-party and sample-asset notices

**Status (2026-12-02):** Redistribution rights for university-bundled binaries and the backpack sample are **not fully established** for a public GitHub repo. Those files are kept **local** (gitignored) and installed via `scripts/setup_deps.ps1` from the course Lab 4 ZIP in `_reference/`.

Do **not** invent licenses. Do **not** assume course materials may be republished.

## What we know from supplied materials

### Backpack smoke model (`assets/models/backpack/`)

From `source_attribution.txt` in the Lab 4 template:

- Model by Berk Gedik (Sketchfab link recorded in that file).
- Modified material assignment by Joey de Vries for LearnOpenGL model-loading chapter (albedo→diffuse, metallic→specular).

No SPDX license text was found beside the model in the university ZIP. Treat as **local course sample only** until the team confirms Sketchfab/license terms for public redistribution.

### Assimp / GLFW / GLM / GLAD / stb_image

Headers and prebuilt libs/DLL come from the university Lab 4 template bundle. Upstream projects normally use:

| Component | Typical upstream license (not verified against this exact binary build) |
|-----------|--------------------------------------------------------------------------|
| Assimp | BSD-3-Clause (upstream) |
| GLFW | zlib/libpng (upstream) |
| GLM | Happy Bunny / MIT (upstream) |
| GLAD | generated loader; depends on generator terms |
| stb_image | MIT / public domain style (Sean Barrett) |

This repo does **not** currently vendor full upstream LICENSE files extracted from the ZIP. Until notices are copied from authoritative upstream sources or the university clarifies redistribution, **do not commit** `third_party/include`, `third_party/lib`, or `third_party/bin` to the public remote.

## Reproducible local setup

1. Place `DMET502 - Lab 4 Template - 3D models (Other).zip` in `_reference/` (gitignored).
2. From repo root: `powershell -ExecutionPolicy Bypass -File scripts/setup_deps.ps1`
3. Build `AvengersLabs2.sln` (Debug|x64 or Release|x64).
4. Post-build copies `assimp-vc143-mt.dll` beside the exe from `third_party/bin/`.

## Preserve attribution in-tree

- Keep `assets/models/backpack/source_attribution.txt` whenever the backpack is extracted locally.
- Prefer adding real LICENSE files under `third_party/licenses/` once obtained from upstream, without claiming university endorsement.

### Scene 1 interaction props (assets/models/scene1/)

- `computer_monitor/` ([Grab3D computer monitor](https://grab3d.com/models/electronics/computer-monitor/)) and `light_switch/` ([Grab3D light switch](https://grab3d.com/models/electronics/light-switch/)) are CC0 1.0 (public domain); each folder keeps the original `LICENSE.txt`.
- The Windows-style monitor screen is generated in code (`InteractiveProps.cpp`); no image asset or logo file is used.

### Scene 1 player model (local-only)

- Detective model #2883906 is listed on [CGTrader](https://www.cgtrader.com/free-3d-models/character/man/low-poly-detective) as free under its Royalty Free License (No AI).
- CGTrader's [Royalty Free License guidance](https://help.cgtrader.com/hc/en-us/articles/360015124437-Royalty-Free-License) limits use to an incorporated product and requires that others cannot retrieve the model as a standalone asset. Do not commit or distribute the raw FBX, OBJ, or texture files.
- The project looks for `assets/local_downloads/player_detective/Detective.fbx`, which is gitignored. Teammates must obtain the asset themselves from CGTrader and put the FBX and `Texture.png` in that folder. The project does not download assets at runtime.
- The supplied FBX contains a rig but no sitting/walking clips; the current model path renders a static bind pose.

### Scene 2 operating room (assets/models/scene2/operating_room/)

- Model by Chenchanchong, licensed under CC BY 4.0; preserve LICENSE.txt and source_attribution.txt.
- The project samples base-color textures with its Phong shader; normal, metallic-roughness, and transmission maps are not sampled.

### Dr Room model (assets/local_downloads/scene2_dr_room/)

- Model by CraftedIn3D from [CGTrader](https://www.cgtrader.com/free-3d-models/interior/office-interior/dr-room); the listing identifies the license as Royalty Free (no AI).
- CGTrader's Royalty Free terms allow use as an incorporated product and prohibit redistribution of the model as a standalone file. Software projects must also take reasonable steps to prevent users from retrieving the model. Keep the original GLB gitignored, and do not include it in a public repository or distributable build without written permission.
- The GLB contains embedded PNG images. The C++ Assimp loader reads those embedded images at runtime; this does not grant redistribution rights.
