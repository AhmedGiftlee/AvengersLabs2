# Test checklist

Mark results: `pass` / `fail` / `pending`. Record date and who tested.

## Build / environment

| ID | Test | Expected | Result |
|----|------|----------|--------|
| B1 | Debug x64 build | 0 errors | pass — rebuilt 2026-12-07 (LNK4098 warning) |
| B2 | Release x64 build | 0 errors | pass — rebuilt 2026-12-07 |
| B3 | Clean clone + documented deps | Builds without secret paths | pending (needs second machine) |
| B4 | Assimp DLL beside exe | App starts without DLL error | pass (post-build copy) |
| B5 | LNK4098 CRT warning | Documented; app still runs | observed (glfw3 MSVCRT vs Debug /MDd) |

## Runtime graphics

| ID | Test | Expected | Result |
|----|------|----------|--------|
| G1 | OpenGL context | ≥3.3 core (foundation 4.3) | pass — logged `4.3.0` |
| G2 | Shader program link (`model`, `lighting`) via `glGetProgramiv` / `Shader::isLinked` | linked=yes | **pass** (foundation smoke log) |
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
| M2 | 8 env models Scene 2 | Count unique files | pending |
| M3 | No repeats within/between scenes | Registry audit | pending |
| M4 | Ground textured both scenes | Not flat untextured | pending |
| M5 | Player textured | Visible in 3rd person | pending |
| M6 | Waiting-room OBJ split | 51 independent OBJ files; all 475,605 source face records retained and local indices valid | pass — splitter output checked 2026-12-06; Assimp/runtime load pending |
| M7 | Waiting-room diffuse maps | All 12 MTL diffuse images resolve and render (not magenta) | path check pass — 30 MTL references resolve to 12 local files (2026-12-06); visual/runtime check pending |
| M8 | Operating-room glTF | Transformed room and base-color textures render correctly | pending — needs a Visual Studio runtime check |

## Navigation / scenes

| ID | Test | Expected | Result |
|----|------|----------|--------|
| N1 | WASD move | Time-based motion | pending |
| N2 | Arrows look | Yaw/pitch | pending |
| N3 | Bounds −X/+X/−Z/+Z | Cannot leave | pending |
| N4 | Low vs high FPS speed | Similar travel distance/time | pending |
| N5 | Key 1 / 2 anytime | Switch without restart | pending (stub present) |
| N6 | Switch mid-interaction | Cancel + restore + spawn | pending |

## Cameras / UI

| ID | Test | Expected | Result |
|----|------|----------|--------|
| C1 | Top view frames scene | Whole scene; valid up vector | pending |
| C2 | Front view frames scene | Whole scene | pending |
| C3 | Side view frames scene | Whole scene | pending |
| C4 | Perspective FP | No self-obstruction | pending |
| C5 | Perspective TP | Upper player visible | pending |
| C6 | Move in all 5 modes | Player navigates | pending |
| C7 | Four visible UI buttons | On-screen Top/Front/Side/Persp | pending |

## Interactions (×8)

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
| L1 | Directional visible | Contribution clear | pending |
| L2 | Point visible | Contribution clear | pending |
| L3 | Spot visible | Contribution clear | pending |
| L4 | Intensity change | L key or auto | pending |
| H1 | Horror both scenes | Toggle anytime | pending |
| H2 | Horror camera | Shake/offset | pending |
| H3 | Horror lights | Creepy change + restore | pending |
| H4 | Horror objects | Autonomous motion | pending |

## Negative / reproducibility

| ID | Test | Expected | Result |
|----|------|----------|--------|
| X1 | Missing model file | Clear error; no silent success claim | pending |
| X2 | Working dir wrong | Documented failure mode | pending |
| X3 | Clean clone | README steps sufficient | pending |
