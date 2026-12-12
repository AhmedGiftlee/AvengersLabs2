# Test checklist

## 2026-12-11 final screenshot cleanup

| Check | Result |
|-------|--------|
| Debug x64 v143 full rebuild | **PASS**; pre-existing `LNK4098` only |
| Release x64 v143 full rebuild | **PASS**; no warnings |
| Debug and Release hidden-window startup | **PASS**; OpenGL 4.3, three shader links, both scenes and Detective loaded, nine printed startup suites passed in each configuration |
| `AVENGERS_SHOTS` production references | **PASS**; screenshot include, call, and development file removed; `AVENGERS_COLLISION_DEBUG` preserved |
| Interactive visual gameplay after cleanup | **Pending Ahmed manual acceptance** |

Mark results: `pass` / `fail` / `pending`. Record date and who tested.

## Build / environment

| ID | Test | Expected | Result |
|----|------|----------|--------|
| B1 | Debug x64 build | 0 errors | pass — rebuilt 2026-12-10 to isolated output (existing LNK4098 warning) |
| B2 | Release x64 build | 0 errors | pass — rebuilt 2026-12-10 to isolated output |
| B3 | Clean clone + documented deps | Builds without secret paths | pending (needs second machine) |
| B4 | Assimp DLL beside exe | App starts without DLL error | pass (post-build copy) |
| B5 | LNK4098 CRT warning | Documented; app still runs | observed (glfw3 MSVCRT vs Debug /MDd) |

## Runtime graphics

| ID | Test | Expected | Result |
|----|------|----------|--------|
| G1 | OpenGL context | ≥3.3 core (foundation 4.3) | pass — Debug and Release logged OpenGL 4.3 on 2026-12-10 |
| G2 | Shader program link (`model`, `lighting`) via `glGetProgramiv` / `Shader::isLinked` | linked=yes | **pass** — model, lighting, and UI shaders linked in Debug and Release on 2026-12-10 |
| G3 | Backpack texture visible | Diffuse shows; not magenta | **pass** (Ahmed VS run, 2026-12-02) |
| G4 | Missing/failed diffuse path | Magenta fallback + console error | pending code-path test |
| G4b | Missing/failed specular path | Gray default specular (not magenta) | pending code-path test |
| G4c | MTL material with no diffuse map | Uses its Kd diffuse color; specular independent on unit 1 | pending runtime verification |
| G5 | Resize window | Viewport/aspect OK | pending |
| G6 | objectTint / lighting visuals | Visible tint and lit models | **pending / NOT VERIFIED** |
| G7 | Smoke startup framing | Whole backpack comfortably on screen | pending Ahmed re-check after spawn z=7 tweak |
| N0 | WASD movement | W/S forward/back, A/D strafe (no mouse-wheel zoom) | code present in `main.cpp`; Ahmed confirm in VS |

## Models / uniqueness

| ID | Test | Expected | Result |
|----|------|----------|--------|
| M1 | 8 env models Scene 1 | Count unique files | pending |
| M2 | 8 env models Scene 2 | Count unique imported objects | **Needs team interpretation** — the Dr Room supplies 51 built-in mesh-bearing nodes from one model; confirm with Ahmed whether those nodes satisfy the brief's unique imported-model count |
| M3 | No repeats within/between scenes | Registry audit | pending |
| M4 | Ground textured both scenes | Not flat untextured | **pass locally** — textured floor/room surfaces visible in Scene 1 Top and Scene 2 perspective captures (2026-12-10) |
| M5 | Player textured | Visible in 3rd person | pending |
| M6 | Waiting-room OBJ split | 51 independent OBJ files; all 475,605 source face records retained and local indices valid | pass — splitter output checked 2026-12-06; Assimp/runtime load pending |
| M7 | Waiting-room diffuse maps | All 12 MTL diffuse images resolve and render (not magenta) | path check pass — 30 MTL references resolve to 12 local files (2026-12-06); visual/runtime check pending |
| M8 | Scene 2 Dr Room GLB | C++ Assimp loader creates separate objects from mesh-bearing nodes, loads embedded textures, expands the shell, keeps desk contents grouped, and places the player inside; fixed views recognize the shell ID | **PASS Debug + Release startup** — 51 built-in room objects load from the repository model path; room appearance in Scene 2 still needs a direct visual check. |

## Navigation / scenes

| ID | Test | Expected | Result |
|----|------|----------|--------|
| N1 | WASD move | Time-based motion | code done; **NOT VERIFIED** visually |
| N2 | Arrows look | Yaw/pitch | code done; **NOT VERIFIED** visually |
| N3 | Bounds −X/+X/−Z/+Z | Cannot leave | code done; **NOT VERIFIED** visually |
| N4 | Low vs high FPS speed | Similar travel distance/time | math uses deltaTime; **NOT VERIFIED** |
| N5 | Key 1 / 2 anytime | Switch without restart | code done; **NOT VERIFIED** visually |
| N6 | Switch mid-interaction | Cancel + restore + spawn | cancel path present; full interact pending Yousef |
| A5 | Pitch clamp ±89 (upper + lower) | Math self-test | **PASS** (console, Batch 1.1) |
| A6 | Pitch-up/down no fly (Y unchanged) | Math self-test | **PASS** (console, Batch 1.1) |
| A7 | Diagonal normalize == axis speed | Math self-test | **PASS** (console, Batch 1.1) |
| A8 | deltaTime scale (0.016 vs 0.050) | Math self-test | **PASS** (console, Batch 1.1) |
| A9 | Four bounds minX/maxX/minZ/maxZ | Math self-test | **PASS** (console, Batch 1.1) |
| A9b | Zero W/H framebuffer finite proj | Math self-test | **PASS** (console, Batch 1.1) |
| A9c | TP eye changes with pitch | Math self-test | **PASS** (console, Batch 1.1) |

## Cameras / UI

| ID | Test | Expected | Result |
|----|------|----------|--------|
| C1 | Top view frames scene | Whole scene; valid up vector | code done; **NOT VERIFIED** visually |
| C2 | Front view frames scene | Whole scene | code done; **NOT VERIFIED** visually |
| C3 | Side view frames scene | Whole scene | code done; **NOT VERIFIED** visually |
| C4 | Perspective FP | No self-obstruction (proxy hidden) | code done; **NOT VERIFIED** visually |
| C5 | Perspective TP | Upper player visible (cyan proxy); Up/Down changes angle | code done (Batch 1.1 orbit); **NOT VERIFIED** visually |
| C5b | TP pitch clamps | No underground / singularity at extreme pitch | math **PASS**; visual **NOT VERIFIED** |
| C6 | Move in all 5 modes | Player navigates | code done; **NOT VERIFIED** visually |
| C7 | Four visible UI buttons | On-screen Top/Front/Side/Persp | **pass** (Ahmed VS, 2026-12-05) |
| C8 | F4 edge toggle / restore | No hold-spam; restores from fixed | **pass** (Ahmed VS, 2026-12-05) |

## Ahmed Batch 2 checklist

Smoke-model / stub environment unless noted. Ahmed completed manual VS acceptance on 2026-12-05 (Batch 2.1). Teammate integration rows stay pending.

| ID | Test | Expected | Result |
|----|------|----------|--------|
| B01 | Four separate visible camera buttons | Top strip / 2×2 when narrow | **pass** (Ahmed VS, 2026-12-05) |
| B02 | Readable labels | F1 TOP / F2 FRONT / F3 SIDE / F4 PERS | **pass** (Ahmed VS, 2026-12-05) |
| B03 | Active-mode highlighting | PERS lit for FP and TP | **pass** (Ahmed VS, 2026-12-05) |
| B04 | F1–F4 activation | Same as buttons via `applyCameraButton` | **pass** (Ahmed VS, 2026-12-05) |
| B05 | Holding F4 | No rapid toggle (edge) | **pass** (Ahmed VS, 2026-12-05) |
| B06 | UI after resize | Fits 320–1280; 2×2 below 520px | **pass** (Ahmed VS, 2026-12-05) |
| B07 | UI does not break 3D depth | Full GL state restore after overlay | **pass** (Ahmed VS, 2026-12-05) |
| B06b | Layout widths 320/640/800/1280 | All rects inside fb | **PASS** (console, Batch 2.1) |
| B07b | UI shader link | logged linked=yes | **PASS** (smoke log, Batch 2.1) |
| B08 | Scene 1 → 2 | Switch without restart | **pass** (Ahmed VS, 2026-12-05) |
| B09 | Scene 2 → 1 | Switch without restart | **pass** (Ahmed VS, 2026-12-05) |
| B10 | Destination spawn + bounds | `resetToSpawn` + clamp | **pass** (Ahmed VS, 2026-12-05) |
| B11 | Camera mode across scenes | Preserved (same-scene no-op) | **pass** (Ahmed VS, 2026-12-05) |
| B12 | Fixed views use active bounds | `buildFrame(active bounds)` | **pass** (Ahmed VS, 2026-12-05) |
| B13 | Horror flag across scenes | Preserved | **pass** (Ahmed VS, 2026-12-05) |
| B14 | Request override | `hasOverride` true | **PASS** (console) |
| B15 | Override eye = requested position | `renderPosition` match | **PASS** (console) |
| B16 | Logical player unchanged | position/yaw/pitch | **PASS** (console) |
| B17 | Release restores normal frame | leaves override eye | **PASS** (console) |
| B18 | Repeated override | pose updates; modes untouched | **PASS** (console) |
| B19 | Scene switch clears override | `cancel` + `releaseOverride` | **pass** (Ahmed VS stub path, 2026-12-05); full Yousef interact still **pending** |
| B20 | Player visible TP + fixed | cyan proxy / future model | **pass** (Ahmed VS cyan proxy, 2026-12-05) |
| B21 | Player hidden in FP | `shouldDrawBody` false | **pass** (console + Ahmed VS, 2026-12-05) |
| B22 | Real imported player model | `playerModelIndex >= 0` | **PASS Debug + Release startup** — shared Detective FBX loaded from the repository model path for Scene 1 and Scene 2 |
| B23 | Startup math + horror tests | still PASS | **PASS** (smoke log) |
| B24 | Debug + Release x64 | Succeed | **PASS** (Batch 2.1 machine) |

## Interactions (×8)

Scene 1 and Scene 2 each have four E-interaction targets configured in source. Scene 2 targets are the phone handset, cart paper, office chair, and desk drawer, registered by `Scene2::configureInteractions` after `InteractiveProps::prepareScene2Props`. The Scene 2 E interactions still need manual acceptance in the integrated Visual Studio build; Yousef owns their behavior.

| ID | Test | Expected | Result |
|----|------|----------|--------|
| I1 | Too far + E | No action | pending |
| I2 | In range, bad angle + E | No action | pending |
| I3 | Two candidates | Nearest eligible wins | pending |
| I4–I11 | Each of 8 interactions | Correct anim type + focus cam | pending |
| I12 | After interaction | Object reset + nav camera restored | pending |
| I13 | Hold E | No repeat triggers | pending |

## Lighting / horror

| ID | Test | Expected | Result |
|----|------|----------|--------|
| L1 | Directional visible | Contribution clear | **PASS capture** — Scene 2 textured wall rendered with only directional light enabled in a temporary Debug build |
| L2 | Point visible | Contribution clear | **PASS capture** — Scene 2 textured wall rendered with only point light enabled in a temporary Debug build |
| L3 | Spot visible | Contribution clear | **PASS capture** — Scene 2 textured wall rendered with only spotlight enabled in a temporary Debug build |
| L4 | Intensity change | Start weak, tap L for strong, then tap again for weak. Ambient light stays steady. | **PASS capture** — simulated presses and holds in both rooms changed the sources once per press. Switching rooms preserved the level. H worked at both levels. Returning to weak restored identical frames at the same camera position. |
| L5 | Scene 1 visible lights | Moonlight through windows, central spotlight on the aisle and warm point light above reception | **PASS capture** — disabled each ceiling light separately in a temporary build. The monitor started off and the E interaction switched it on and off independently. |
| L6 | Scene 2 visible lights | Vent stripes on the floor, warm glow around the cabinet and downward pool around the stool | **PASS capture** — each effect disappeared when its light was disabled separately in a temporary Debug build. The original normal view returned after horror mode and a scene switch. |
| L7 | Scene 2 glass textures | Inspect the wall bulb and fluorescent tube under weak, strong and horror lighting | **PASS** in a temporary Debug test. Both PNGs loaded and close-ups showed the textured lamps responding to L and H. |
| H1 | Horror both scenes | Toggle anytime | flag + camera **PASS** console; visual **NOT VERIFIED** by agent; lights/objects pending teammates |
| H2 | Horror camera | Shake/offset all modes | console C01–C15 **PASS** (Batch 3); visual **NOT VERIFIED** — Ahmed VS |
| H3 | Horror lights | Creepy change + restore | **PASS capture** — both rooms rendered in horror mode. The normal Scene 1 seating view matched its original screenshot after returning. Manual keyboard check pending. |
| H4 | Horror objects | Autonomous motion | pending (Yousef) |

## Ahmed Batch 3 horror camera checklist

| ID | Test | Result |
|----|------|--------|
| C01 | Horror off = normal pose | **PASS** (console) |
| C02 | Horror on = nonzero offset | **PASS** (console) |
| C03 | Offset changes over time | **PASS** (console) |
| C04 | Offset bounded by maxOffset | **PASS** (console) |
| C05–C06 | Player position/yaw/pitch unchanged | **PASS** (console) |
| C07 | No accumulation at fixed time | **PASS** (console) |
| C08 | Horror off restores normal | **PASS** (console) |
| C09–C11 | FP/TP/Top/Front/Side finite | **PASS** (console) |
| C12–C13 | Override differs; release matches **pre-override** baseline | **PASS** (console, Batch 3.1) |
| C14 | `Input::switchScene` preserves horrorEnabled | **PASS** (console, Batch 3.1) |
| C15 | Toggle drift none | **PASS** (console) |
| C16–C19 | Prior math/override/UI/lighting tests | **PASS** (smoke log) |
| C20 | Debug + Release x64 | **PASS** |

## Negative / reproducibility

| ID | Test | Expected | Result |
|----|------|----------|--------|
| X1 | Missing model file | Clear error; no silent success claim | pending |
| X2 | Working dir wrong | Documented failure mode | pending |
| X3 | Clean clone | README steps sufficient | pending |

## Fixed camera cutaway — Ahmed, 2026-12-09

| ID | Test | Result |
|----|------|--------|
| FC1 | Debug x64 rebuild | **PASS**; existing LNK4098 warning |
| FC2 | Release x64 rebuild | **PASS** |
| FC3 | Debug and Release startup: GL 4.3, model/lighting/UI shader links, prior lighting/player/override/UI/horror suites | **PASS** in both; hidden-window startup, stopped after ready log |
| FC4 | Framing: both loaded scenes, F1/F2/F3, 1280×720, 720×1280, 320×240; all visual-bounds corners inside clip volume | **PASS** in both |
| FC5 | Cutaway mode dispatch: named shell objects, both perspective modes, interaction override and release | **PASS** in both |
| FC6 | Scene 1 F1/F2/F3 visual: roof/overhead fan/+Z wall/+X windows cut, floor, player and furniture visible | **PASS captured-frame inspection**; Top player became visible after hiding overhead fan |
| FC7 | Scene 2 F1/F2/F3 visual: roof/+Z/+X surfaces cut, embedded floor, medical contents, player visible | **PASS captured-frame inspection** for tracked fallback; local Dr Room unavailable here |
| FC8 | FP/TP restore full architecture | **PASS captured-frame inspection** in both scenes; Scene 1 TP spawn faces a wall |
| FC8b | F4/UI button activation and resize in integrated rooms | **pending manual Visual Studio** |
| FC9 | WASD/arrows, scene switching, interaction animation/override restoration, H on/off in all views | **pending manual Visual Studio** |
| FC10 | Hidden wall remains movement boundary at all four bounds | automated P10 **PASS** (architecture slabs); **pending manual** feel in VS |

## Player / camera collision — Ahmed, 2026-12-11

### Final passage regression (current integrated Dr Room)

| Check | Result |
|-------|--------|
| Fresh Debug x64 / Release x64 v143 rebuild | **PASS** both; Debug existing LNK4098, Release clean |
| Current startup OpenGL and shaders | **PASS** both: OpenGL 4.3; model, lighting, UI linked |
| P01–P10 and C01–C09 | **PASS** both; camera safety and original movement checks preserved |
| P11–P15 synthetic compound, widths, diagonal, no coarse reception | **PASS** both |
| P16–P17 loaded Scene 1 north-front entry/exit and solid counter | **PASS** both |
| P18–P19 loaded Scene 2 Dr Room route and solid operating furniture | **PASS** both; tracked 51-node GLB |
| P20 all four Scene 1 production interactions from reachable positions | **PASS** both; Scene 2 has four interactions configured in source, but manual E acceptance is pending |
| P21 both waiting chair/table strips | **PASS** both |
| P22 floor under Dr Room node 11 overhead mesh | **PASS** both |
| P23 real Scene 1 spawn to receptionist chair via front entrance | **PASS** isolated Debug and Release |
| P24 Ahmed's logged position through south-back opening to chair and return | **PASS** isolated Debug and Release |
| P25 solid counter section beside that opening | **PASS** isolated Debug and Release |
| P26 front-side gap between south-front and center blocks both directions | **PASS** isolated Debug and Release |
| C10 Dr Room overhead mesh misses player but remains in TP camera collision | **PASS** both |
| FP/TP walking, wall sliding feel, horror, fixed views, UI buttons, doorways, scene switching | **Pending manual Visual Studio**; startup tests do not prove rendered interaction feel |


| ID | Test | Result |
|----|------|--------|
| COL-B | Debug + Release x64 rebuild | **PASS** (MSBuild 18.11; Debug LNK4098) |
| P01–P10 | Player AABB move / slide / anti-tunnel / spawns / scene solids / cutaway walls | **PASS** startup (Debug + Release) |
| C01–C09 | TP boom pull-in / restore / FP / fixed / override / horror / finite matrices | **PASS** startup (Debug + Release) |
| COL-FIX | Codex corrections 2026-12-11: Scene2 furniture meshes, safeMax camera, door override, strengthened P08/C04/C06/C07/C08 | **PASS** Debug + Release startup (tracked operating_room fallback) |
| COL-BASIS | C04G production TP frames: focus inside thin horizontal solid, eye above/below; near-parallel FP pitch 88°; finite view and valid up | **PASS** Debug + Release startup; manual visual check pending |
| COL-FIX2 | C04F second box actually covers first fallback candidate; C08 production horror-enabled near-wall frame checks collision, player state, repeatability, restoration | **PASS** Debug + Release startup; manual visual check pending |
| COL-v143 | Optional final Debug x64 v143 toolset override, project default stays v145 | **PASS** build and startup suites |
| COL-V | Walk into desks/walls both scenes; TP camera pulls in near walls; H on near wall; door E framing | **pending manual Visual Studio** |

## 2026-12-11 tracked asset startup repair

| Check | Result |
|-------|--------|
| Scene 1 tracked asset path | **PASS** — manifest, split OBJs, MTL, and textures load from `assets/models/local_downloads/scene1_waiting_room/` |
| Scene 2 room source | **PASS** — Dr Room GLB at the repository model path loads 51 built-in room objects; no alternate room fallback remains |
| Shared Detective model | **PASS** — Debug and Release logs confirm the same tracked FBX loads for both scenes |
| Debug x64 rebuild + startup suites | **PASS**; existing LNK4098 warning only |
| Release x64 rebuild + startup suites | **PASS**; no warnings |
| Scene 1 visual | **PASS** — Detective visible in the waiting room |
| Scene 2 visual | **Pending** — automation key input did not switch the visible app; direct manual view remains to confirm framing and textures |

## Interaction audio — 2026-12-12

| Check | Result |
|-------|--------|
| C++ interaction audio utility compiles with Visual Studio 2026 | **PASS** |
| Background music selection and volume | **PASS** — silent MP3, WAV and fallback tests with Windows MCI reported 90/1000, continued past the clip length and restarted after a forced stop. |
| Serenity playback with the Debug audio module | **PASS** — Windows MCI selected `background.mp3` at 90/1000. After seeking near the end, playback wrapped from 93.307 s to 0.450 s and continued. |
| Eight new WAV assets are mono, 22050 Hz, 16-bit PCM | **PASS** |
| Scene 2 phone scream duration | **PASS** — exactly 5.00 seconds from the supplied MP4 |
| Debug x64 project build | **PASS** — existing LNK4098 warning |
| Release x64 project build | **PASS** |
| Audible effects and proximity ring in the running app | **Pending manual Visual Studio playback** |
