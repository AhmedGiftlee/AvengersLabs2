# Third-party and sample-asset notices

**Status (2026-12-11):** Redistribution rights for university-bundled binaries and the backpack sample are **not fully established** for a public GitHub repo. Those files are kept **local** (gitignored) and installed via `scripts/setup_deps.ps1` from the course Lab 4 ZIP in `_reference/`.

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

### Scene 2 drawer tools (assets/models/scene2/drawer_tools/)

- `syringe/`, `scissors/` and `stethoscope/` are Grab3D models ([syringe](https://grab3d.com/models/props/syringe/), [scissors](https://grab3d.com/models/props/scissors/), [stethoscope](https://grab3d.com/models/props/stethoscope/)), CC0 1.0 (public domain); each folder keeps the original `LICENSE.txt`.
- The blood stains are painted onto copies of their textures in code (`InteractiveProps.cpp`); the files on disk are unchanged.

### Game audio (assets/audio/)

- Most existing game audio is synthesized by `scripts/generate_audio.py`.
- `computer_typing.wav`, `door_creak.wav`, `chair_roll.wav`, `paper_rustle.wav` and `drawer_slide.wav` are mono WAV conversions made by the C++ utility `scripts/generate_interaction_audio.cpp` from the checked-in MP3 previews in `assets/audio/source/`.
- Computer recording: “computer keyboard, few keystrokes 2” by FOSSarts, [Freesound sound 740436](https://freesound.org/people/FOSSarts/sounds/740436/), CC0.
- Door recording: “Edit suite door creak cropped” by stib, [Freesound sound 825504](https://freesound.org/people/stib/sounds/825504/), CC0.
- Chair recording: “10 Office chair - slip in to office table” by 16HPanskaBenda_Jonas, [Freesound sound 503634](https://freesound.org/people/16HPanskaBenda_Jonas/sounds/503634/), CC0.
- Paper recording: “Pickup_Note_02.wav” by scholzi982, [Freesound sound 566188](https://freesound.org/people/scholzi982/sounds/566188/), CC0.
- Drawer recording: “solid wood armoire bottom drawer opening 1” by FOSSarts, [Freesound sound 740188](https://freesound.org/people/FOSSarts/sounds/740188/), CC0.
- `call_911.wav` contains speech produced by the Windows built-in text-to-speech voice (Microsoft Zira via `System.Speech`), filtered to sound like a phone line.
- Playback uses the Windows MCI API (`winmm.lib`), part of the Windows SDK.

### Shared Detective player model (`assets/models/player/detective/`)

- Detective model #2883906 is listed on [CGTrader](https://www.cgtrader.com/free-3d-models/character/man/low-poly-detective) as free under its Royalty Free License (No AI).
- CGTrader's [Royalty Free License guidance](https://help.cgtrader.com/hc/en-us/articles/360015124437-Royalty-Free-License) limits use to an incorporated product and requires that others cannot retrieve the model as a standalone asset. Those standard terms do not authorize publishing raw model files; the separate permission reported below is the basis for including them here.
- Mohamed reports that permission was granted to include the supplied Detective files in this project repository. This is a user-reported permission statement; a separate permission document is not stored here, and the CGTrader standard license alone does not grant raw-model redistribution.
- The C++ loader reads `Detective.fbx` and texture files from `assets/models/player/detective/`. No download or Python step is required to build or run the application.
- The supplied FBX contains a rig but no sitting/walking clips; the current shared player loader renders a static bind pose in both scenes.

### Scene 2 Dr Room (`assets/models/scene2/dr_room/`)

- Model by CraftedIn3D from [CGTrader](https://www.cgtrader.com/free-3d-models/interior/office-interior/dr-room); the listing identifies the license as Royalty Free (no AI).
- CGTrader's Royalty Free terms allow use as an incorporated product and prohibit redistribution of the model as a standalone file. The model file is included in this branch based on Mohamed's report that permission was granted for inclusion in this project repository. This is a user-reported permission statement; a separate permission document is not stored here, and the standard license alone does not grant raw-model redistribution.
- The repository copy of the GLB contains embedded PNG images. The C++ Assimp loader reads those images at runtime.
- `assets/models/scene2/operating_room/` was the previous room fallback and has been removed. Scene 2 now loads only the Dr Room asset.
