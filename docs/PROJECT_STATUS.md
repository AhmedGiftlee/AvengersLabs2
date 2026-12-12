# Project status

Last updated: 2026-12-12 (Scene 2 glass textures)

## Scene 2 glass textures — 2026-12-12

- Added glass textures to the wall bulb and fluorescent tube. The original Dr Room GLB is unchanged.
- Debug and Release x64 builds passed. A temporary Debug test found an image texture on each of the 54 Scene 2 object entries and captured both lamps under weak, strong and horror lighting.

## Final screenshot cleanup — 2026-12-11

- Removed the development-only `AVENGERS_SHOTS` script, its include, and its render-loop call. No gameplay, collision, camera, interaction, or lighting paths changed.
- Debug and Release x64 full rebuilds pass with v143. Debug retains the pre-existing `LNK4098` warning; Release has no warnings. Both hidden-window startups reached ready with OpenGL 4.3, linked model/lighting/UI shaders, both scenes and Detective loaded, and all nine printed startup suites passing. Manual visual acceptance remains separate.

Last updated: 2026-12-11 (Ahmed front-side reception counter boundary verified both directions, P26)
Last updated: 2026-12-11 (Ahmed screenshot south-back reception opening; exact logged route verified in Debug/Release)
Last updated: 2026-12-11 (Ahmed reception/waiting-row/Dr Room collision routes; Debug and Release startup verified)
Last updated: 2026-12-10 (lighting integration, Scene 2 local-room visual check, and Debug/Release verification)
Last updated: 2026-12-11 (repository model assets, shared Detective loader, single Scene 2 Dr Room, Debug/Release startup verified)
Last updated: 2026-12-11 (Ahmed final camera basis and regression fixtures; Debug/Release startup verified)
Last updated: 2026-12-11 (Ahmed zero-space camera fallback hotfix — validated eye candidates)
Last updated: 2026-12-11 (Ahmed collision Codex corrections: Scene2 furniture, safe camera clamp, interaction eye)
Last updated: 2026-12-11 (Ahmed AABB player + third-person camera collision)
Last updated: 2026-12-10 (Scene 2 sink wall alignment adjusted; visual run pending)
Last updated: 2026-12-09 (Scene 2 separate props removed; targets incomplete)
Last updated: 2026-12-09 (fixed camera cutaway implementation and startup validation)
Coordinator: Ahmed Hesham (`feature/ahmed-player-camera`)

## Visible light sources in both scenes — 2026-12-12

- Scene 1 projects parallel blue moonlight through the three window panes onto the seats and floor. The central ceiling lamp casts a soft white spotlight down onto the aisle.
- The recessed point light above reception spreads warm light around the counter and phone. The monitor starts off. E boots it and a second E at the shutdown prompt switches it off. The existing phone scare can also display its message.
- Lighting starts weak. Each L press switches between weak (0.75×) and strong (1.5×) in both rooms. H independently toggles the red horror pulse. Switching rooms preserves the selected level.
- Scene 2 uses the vent for parallel blue light, the bulb above the cabinet for warm point light, and the long fluorescent tube for a downward spotlight around the stool. The bulb stays in its socket when the room is resized.
- The broad room fill is reduced in both scenes, and source emission is limited to a small area on each model instead of making the whole model glow.
- Debug and Release x64 built in their standard output folders. Debug still reports the existing LNK4098 warning.
- Automated Debug captures passed all nine startup suites and showed the three sources in each scene. Tests covered monitor shutdown and restart, each Scene 2 light disabled separately, and both rooms in horror mode. The normal views matched their original screenshots after switching back. Manual keyboard checks remain separate.
- No commit or push was made.

## Interaction audio update — 2026-12-12

- Both rooms share one background track at 90/1000. Mohamed's local copy uses Serenity (`assets/audio/background.mp3`). The generated jazz remains available as a fallback. Interaction sound levels are unchanged.

- Added Scene 1 fan, computer, and door effects; the existing Scene 1 phone audio remains unchanged.
- Added Scene 2 proximity ringing, the supplied phone scream trimmed to exactly five seconds, and drawer, paper, and chair effects.
- The new WAV assets and the C++ audio utility are in the repository. Debug x64 and Release x64 builds pass; Debug reports the existing LNK4098 warning.
- Live audibility and ring start/stop behavior still need manual playback in Visual Studio.
## Latest collision verification — 2026-12-11

- `reception_cube_001` now has seven transformed counter-section AABBs instead of one room-filling object AABB. Ahmed's follow-up log identified `reception_cube_001#south_back` as a second overbroad box at player `(-8.25859,-1,-4.54974)`. The OBJ has no faces across local X `-2.640270..-1.052072` there; two separate south-back boxes leave a 1.588-unit opening. Production P24 walks from Ahmed's exact logged position through it, beside the chair, and back; P25 still blocks the adjacent solid section. Ahmed's next screenshot identified the front-side gap between `south_front` and `center` as nonwalkable. A front bridge now blocks that gap from both directions (P26). The intended south-back route and interior phone/monitor approach remain passable.
- The two imported Scene 1 waiting-chair groups now use one box per physical row. Their measured strips beside the tables pass production route tests. Scene 2 uses the tracked Dr Room GLB with 51 split nodes; `dr_room_node_11` now uses its two mesh bounds. Vertical overlap lets the player walk beneath the overhead part while the box remains for camera collision. A route beside the furniture and floor under that overhead part pass; the operating furniture still blocks forward movement.
- Player settings remain radius `0.28`, height `1.70`, skin `0.02`, maximum substep `0.12`; effective XZ collision width is `0.52`. The loaded Detective is X `1.225` (including arms/clothing), Y `1.800`, Z `0.442`, so the body collision footprint is reasonable without shrinking it. No camera collision code or scene layout was changed.
- Debug x64 and Release x64 **builds PASS** with the vcxproj's v143 toolset, both in isolated probe outputs and the normal Visual Studio outputs. Debug reports the existing `LNK4098`; Release has no warnings. Both isolated executables started with OpenGL 4.3; model, lighting and UI shaders linked; all startup suites including P01–P26 and camera C01–C10 passed. Scene 1 and the tracked Dr Room both loaded.
- Interactive visual walking, camera feel, doorway approach, and scene switching are **pending Ahmed's Visual Studio acceptance**. Hidden-window startup tests verify geometry and routes, not visual acceptance. Scene 2 has four configured E interactions (phone handset, cart paper, chair, and desk drawer); manual interaction and live-audio acceptance remain pending. Yousef owns the interaction behavior.
- No commit or push was made.

## Latest verified integration — 2026-12-11

- Scene 1 loads its tracked split room files from `assets/models/local_downloads/scene1_waiting_room/`; clean-checkout startup no longer depends on the ignored `assets/local_downloads/` staging folder.
- Scene 2 loads only `assets/models/scene2/dr_room/Opration_Theater.glb`. C++ loads 51 built-in room objects from that GLB; if node splitting fails, it uses the same GLB as one object. The former `assets/models/scene2/operating_room/` fallback is removed from the working copy.
- Both scenes use `SceneSystem::loadPlayerModel` in `src/Scene.cpp`, which loads the Detective FBX and textures from `assets/models/player/detective/`. The imported character is a static bind pose; neither supplied file contains a walking animation.
- Mohamed reports separate permission to include the supplied Detective and Dr Room files in this repository. The permission document is not stored here; see `docs/THIRD_PARTY_NOTICES.md`.
- Debug and Release x64 rebuilds **PASS**. Both executables started with OpenGL 4.3; model, lighting, and UI shaders linked; both scenes and both Detective instances loaded; all startup suites passed. Debug shows the existing `LNK4098` warning; Release is clean.
- The visible Scene 1 run showed the waiting room and Detective model. The automation key input did not switch to Scene 2, so Scene 2's appearance still needs a direct manual view in Visual Studio; its GLB loading is verified by the startup log.
- No commit or push was made.

## Historical verified snapshot — 2026-12-10

- Mohamed's Scene 2 now uses the same normal `SceneLighting` values as Scene 1. The lighting shader applies directional, point, and spot lights to textured models and receives the camera eye calculated from the current render view, including camera overrides.
- `L` changes the three sources' glow, direct light and reflections. The startup test checks that strong doubles each source's diffuse values and preserves ambient light in both rooms. The shader limits directional light to the windows or vent and fades the point light out by 6.5 units.
- Temporary Debug demo builds captured the normal combined Scene 2 lighting plus directional-only, point-only, and spot-only views on the textured wall. All three types are clearly distinguishable in those captures. The demo-only startup/isolation code was removed; the normal build keeps all three types active together.
- On this machine, the ignored `assets/local_downloads/scene2_dr_room/Opration_Theater.glb` loaded 51 mesh-bearing nodes as separate Scene 2 objects. The first node has the `operating_room` ID used by fixed-view cutaway logic, and the player spawn is at the room center. Textured room surfaces and contents were visible in the local run. The sink bounds now meet the inner +Z wall (Z=4.149 against Z=4.15), and the pipe node is anchored to the sink in the layout.
- That local GLB is not in Git. A clean clone uses the tracked combined fallback room, so it does not reproduce the 51 separate local nodes unless the model is supplied locally.
- Debug x64 and Release x64 rebuilt successfully on 2026-12-10 to isolated output folders because the normal Debug executable was already in use. Debug reports the known GLFW `LNK4098` CRT warning; Release is clean. Both executables started with OpenGL 4.3, linked the model/lighting/UI shaders, loaded Scene 1 and the local Scene 2 asset, and passed all existing startup suites.
- Scene 1's default perspective startup view appeared blank during the visual check, while its Top view displayed the room. Camera/startup framing is outside Mohamed's lighting and Scene 2 scope and needs Ahmed's review.
- Yousef configured four Scene 2 interactions: the handset, paper, chair, and drawer. No commit or push was made.

## What exists

- Batches 1–3: movement, cameras, UI, scene switch, override, horror shake.
- **Batch 3.1:** C13 restore vs pre-override baseline; C14 uses `Input::switchScene`; removed redundant horror setter; handoff manual steps; `docs/SUBMISSION_PACKAGING.md`.
- **Collision (Ahmed):** `src/Collision.h` / `src/Collision.cpp` — AABB solids (wall slabs + furniture), X/Z slide player move, third-person boom pull-in, horror re-clamp. Guide: `docs/AHMED_COLLISION_GUIDE.md`.
- Lab 4–based VS solution; C++17 / v143 / x64 Debug+Release.
- The Dr Room loader expands the room across X/Z, keeps desk contents grouped with their desk, shifts the sink and pipe toward the inner +Z wall, and places the player inside the room. It loads the GLB's embedded images and makes each mesh-bearing node a scene object.
- Scene 2 uses no alternate room fallback. If node splitting fails, it loads the same Dr Room GLB as one model.
- The shared C++ player loader reads the same Detective FBX for Scene 1 and Scene 2; the model is a static bind pose.
- Scene 2 loads 51 mesh-bearing room nodes from the Dr Room GLB, including built-in furnishings. `Scene2::configureInteractions` registers four E interaction targets (phone handset, cart paper, chair, and desk drawer) through `InteractiveProps::prepareScene2Props`; Youssef owns their interaction behavior. Manual runtime acceptance remains pending.

## Build / run

### 2026-12-11 final scoped camera correction

- Perspective `makePerspective` keeps the collision-safe eye and chooses another up vector only when direction and up are nearly parallel; coincident eye/target also gets a valid view direction.
- C04F now places its second box over the first fallback candidate and checks the selected eye differs. C04G builds production frames for above/below horizontal-solid escape and a near-vertical first-person view. C08 builds actual horror-enabled near-wall frames and checks shake, collision safety, repeatability, player state, and restoration.
- Full Debug and Release x64 rebuilds **PASS** (Debug has existing LNK4098). Both startup runs reached ready with all suites **PASS**, including P01–P10 and C01–C09 plus C04G. The tracked Scene 2 fallback loaded; no manual visual acceptance was performed.
- Optional Debug x64 `/p:PlatformToolset=v143` rebuild and startup suites also **PASS**; the vcxproj default remains v145.

### 2026-12-11 collision Codex correction batch

- Scene2 tracked `operating_room` fallback: per-mesh furniture AABBs + wall slabs (overhead lamps filtered out of walk band).
- `resolveThirdPersonEye`: collision-safe max wins over preferred `minDistance` (C04 no longer penetrates).
- Interaction override: authored eye preserved via `resolveInteractionEye` (door pose regression fixed).
- Stuck-in-animated-solid: escape only when XZ penetration decreases.
- Debug + Release x64 startup suites + strengthened P08/C04/C06/C07/C08: **PASS** (tracked Scene2 `operating_room` fallback).
- Toolset: vcxproj remains **v145** (VS 2026). Side-by-side **v143** (MSVC 14.44) is present and a non-destructive `/p:PlatformToolset=v143` rebuild succeeded; shared default left on v145 pending team decision.
- Visual acceptance still **NOT VERIFIED by agent**.

### 2026-12-11 player + camera collision

- Debug x64 and Release x64 built with MSBuild 18.11 (Debug LNK4098 as before).
- Startup suites including P01–P10 / C01–C09 collision tests: **PASS** in Debug and Release.
- Visual walk-into-furniture / TP pull-in / cutaway-wall feel: **NOT VERIFIED by agent** — Ahmed should walk Scene 1 and Scene 2 manually.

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
| Model load | Latest run: Scene 1 loaded 57 objects; Dr Room loaded 51 built-in room objects; shared Detective loaded in both scenes. |
| Horror lighting **state** | PASS |
| Visual objectTint / lighting on models | **pending / NOT VERIFIED** |
| Teammate assets / interact | **pending** |

## Commit

Ask Ahmed before commit/push. Do not relocate shared docs yet.
