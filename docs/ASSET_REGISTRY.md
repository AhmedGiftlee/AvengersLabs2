# Asset registry

**Theme (provisional):** The Forgotten Hospital  
**Rule:** No repeated environment models within or between scenes.  
**Status values:** `pending` | `acquired` | `imported` | `textured-verified` | `rejected`

Do **not** mark acquired until a real file exists with license/source recorded.  
The Dr Room and Detective model files are present under repository asset paths and their C++ loaders pass Debug and Release startup checks. The Scene 2 visual check remains pending. Mohamed's four prop candidates and Yousef's four Scene 2 props are acquired but not loaded in the current Dr Room layout.

Prefer simple static **OBJ + MTL + diffuse textures**. The C++ Assimp loader supports both external image paths and embedded GLB images.

---

## Scene 1 — Abandoned Reception (environment ×8)

| Slot | ID | Description | Owner | Filename | Format | Textures | License | Source URL | Transform notes | Interactive | Interaction | Status |
|------|----|-------------|-------|----------|--------|----------|---------|------------|-----------------|-------------|-------------|--------|
| S1-E1 | reception_desk | Reception desk | Ahmed | pending | pending | pending | pending | pending | pending | no | — | pending |
| S1-E2 | waiting_bench | Waiting bench | Ahmed | pending | pending | pending | pending | pending | pending | no | — | pending |
| S1-E3 | filing_cabinet | Filing cabinet | Ahmed | pending | pending | pending | pending | pending | pending | no | — | pending |
| S1-E4 | wheelchair | Wheelchair | Ahmed | pending | pending | pending | pending | pending | pending | **yes** | translate | pending |
| S1-E5 | hospital_door | Hospital door | Mostafa | `assets/models/local_downloads/scene1_waiting_room/parts/door_cube_013.obj` | OBJ | MTL paths resolve; visual check pending | CC BY 4.0 (probable source match; confirm origin) | https://sketchfab.com/3d-models/hospital-waiting-room-14d4410b9e7b4b3ebeb0d2d29746709b | Bounding-box center; hinge pivot added in code (`pivotOffset`, +Z edge); handle mesh mirrored to the free -Z edge in code | **yes** | slow creaky hinge open + slam (DoorCreak) | pending |
| S1-E6 | wall_clock | Wall clock | Mostafa | `assets/models/local_downloads/scene1_waiting_room/parts/cylinder_001_cylinder.obj` | OBJ | MTL paths resolve; visual check pending | CC BY 4.0 (probable source match; confirm origin) | https://sketchfab.com/3d-models/hospital-waiting-room-14d4410b9e7b4b3ebeb0d2d29746709b | Bounding-box center | no | — | pending |
| S1-E7 | table_lamp | Table lamp | Mostafa | pending | pending | pending | pending | pending | pending | **yes** | color/intensity | pending |
| S1-E8 | telephone | Telephone | Mostafa | `assets/models/local_downloads/scene1_waiting_room/parts/reception_phone_cube_020.obj` | OBJ | MTL paths resolve; visual check pending | CC BY 4.0 (probable source match; confirm origin) | https://sketchfab.com/3d-models/hospital-waiting-room-14d4410b9e7b4b3ebeb0d2d29746709b | Bounding-box center; black handset split out in code as `reception_phone_handset` | **yes** | handset pick-up + dial (PhonePickup) | pending |
| S1-Y1 | computer_monitor | Computer monitor on the reception counter | Yousef | `assets/models/scene1/computer_monitor/computer-monitor.obj` | OBJ + MTL | 2K external textures (base color sampled); screen image generated in code | CC0 1.0 | https://grab3d.com/models/electronics/computer-monitor/ | Y-up; placed (-4.55, 0.508, -0.6), yaw -90 (screen faces the receptionist chairs, -X), scale 1.5 | **yes** | boots to a Windows-style desktop (MonitorPower) | acquired |
| S1-Y2 | fan_switch | Wall light switch that controls the ceiling fans | Yousef | `assets/models/scene1/light_switch/light-switch.obj` | OBJ + MTL | 2K external textures (base color sampled) | CC0 1.0 | https://grab3d.com/models/electronics/light-switch/ | Y-up; west wall (-9.563, 0.55, 5.8), yaw 90, scale 1.5 | **yes** | toggles the 4 ceiling fans (FanSwitch) | acquired |

### Supplied waiting-room OBJ (candidate Scene 1 source)

- Likely source: [Hospital waiting room by hyiah_creative (Sketchfab)](https://sketchfab.com/3d-models/hospital-waiting-room-14d4410b9e7b4b3ebeb0d2d29746709b). The page lists CC Attribution / CC BY 4.0 and 380.5k vertices; the supplied OBJ has 380,107 vertices. This is a strong match, but confirm the file's download origin before redistributing it.
- The [CGTrader listing](https://www.cgtrader.com/free-3d-models/interior/house-interior/hospital-waiting-room) appears to be the same creator/model and shows a free Royalty Free License (no AI). Its license terms are not interchangeable with the Sketchfab CC BY license; record the actual download source.
- The supplied OBJ has 51 top-level `o` objects and 475,605 face records. The already split OBJ files, manifest, MTL, and textures used by the C++ runtime are tracked under `assets/models/local_downloads/scene1_waiting_room/`. A clean checkout uses these files directly and does not need an asset-generation script.

| Component group | Individual OBJ objects | What can/cannot be changed independently |
|-----------------|------------------------|-------------------------------------------|
| Room shell and fixed decor (17) | `Reception_Cube.001`, `Wall_Cube.008`, `Ceiling_Cube.009`, `Floor_Cube.010`, `Windows_Cube.012`, `Door_Cube.013`, `Door.001_Cube.006`, `Door.002_Cube.014`, `Door.003_Cube.015`, `Reception_carpet_Plane`, `Reception_foams_Plane.001`, `Waiting_room_wall_board_Cube.011`, `Notice_board_Cube.016`, `Notice_Pins_Cylinder.004`, `Notice_papers_Cube.017`, `Wall.001_Cube.018`, `Sheets_Cube.019` | Each listed `o` object gets its own transform. Wall sections are combined in one object; each door body and handle are combined, so those subparts cannot be moved separately without a finer split. |
| Furniture (8) | `Chairs1_Cube.003`, `Chairs2_Cube.005`, `Chairs3_Cube.007`, `Reception_chair1_Cube`, `Reception_chair1.001_Cube`, `Table1_Cube.002`, `Table2_Cube.004`, `Round_table_Cylinder.007` | Each object can move separately. `Chairs1`/`Chairs2`, the two reception chairs, and `Table1`/`Table2` are repeated copies, not unique model designs. These overlap Ahmed's desk/waiting-room asset ownership and need coordination before replacing his selections. |
| Fixtures and small props (5) | `Reception_Phone_Cube.020`, `Fan_Cylinder.008`, `Circular_lights_Cylinder.005`, `Cylinder_Cylinder.006`, `Cylinder.001_Cylinder` | Each object can move separately. `Cylinder.001_Cylinder` is the wall clock. Phone screen/keypad and light sub-meshes remain together with their parent object. |
| Plant pieces (21) | `twig_fluffy`, `twig.002`, `twig.001`, `twig`, `leaf`, `Indoor_potted_plant_flowers_In_vaze`, `Vase_Cylinder.002`, `Soil.001_Mesh.020`, `Soil_Mesh.021`, `Leaves_Mesh.024`, `Fiber_stick_Mesh.022`, `Vase.001_Cylinder.001`, `Soil.002_Mesh.001`, `Soil.003_Mesh.002`, `Leaves.001_Mesh.003`, `Fiber_stick.001_Mesh.004`, `Vase.002_Cylinder.003`, `Soil.004_Mesh.005`, `Soil.005_Mesh.006`, `Leaves.002_Mesh.007`, `Fiber_stick.002_Mesh.008` | These are fragments of four plants, not 21 complete props. Each fragment is separately transformable, but moving a whole plant requires moving all its fragments together. The repeated potted plants are also duplicates under the no-repeated-model rule. |

**Separation limits and blockers**

- The splitter separates all 51 top-level OBJ objects, not the OBJ's 78 material groups. Material groups such as the door handle/body and phone screen/keypad stay together. Rotation is around each part's bounding-box center, not the original Blender pivot; door-hinge rotation needs a hinge pivot added separately.
- The source includes a reception desk, chairs, phone, fan, clock, four doors, room shell, tables, wall decor, and plant pieces. It does **not** contain an obvious wheelchair or table lamp. Only one door and the phone are configured as interactives so far; this source alone does not meet Scene 1's four-interactive target.
- The unbaked MTL names 12 unique diffuse image files. The C++ runtime reads the tracked copies under `assets/models/local_downloads/scene1_waiting_room/textures/`; `map_Bump` and `map_d` inputs are not sampled by the current model shader.
- `Hospital+waiting+room_main_baked.blend` was not needed for splitting because the matching OBJ exposes the objects directly. The separate `Hospital.blend` was not split: Blender is unavailable in this environment, and its object names alone are not enough to verify which pieces fit the agreed room layout. Provide an OBJ/FBX export or a Blender-generated part list/preview before using it.
- The split parts and image files are tracked. Their runtime load and texture appearance are verified by the current branch checks below.

## Scene 2 — Dr Room (C++ model split into separate objects at runtime)

The Dr Room GLB in the repository working copy is loaded by C++ Assimp code as one room-shell model and 50 separate top-level furniture/object nodes. After loading, C++ configures four E-interaction targets by splitting the phone handset, cart paper, and desk drawer from their parent models and using the office-chair node. The separate operating table, microscope, patient monitor, IV stand, specimen container, medical trolley, ventilation fan, and first-aid kit listed below are not placed in this room.

| Slot | ID | Description | Owner | Filename | Format | Textures | License | Source URL | Transform notes | Interactive | Interaction | Status |
|------|----|-------------|-------|----------|--------|----------|---------|------------|-----------------|-------------|-------------|--------|
| S2-E0 | operating_room_shell | Dr Room shell | Mohamed | `assets/models/scene2/dr_room/Opration_Theater.glb` | GLB with embedded images | Loaded directly by C++ Assimp code | CGTrader Royalty Free (No AI); separate permission to include this file in the repository reported by Mohamed | https://www.cgtrader.com/free-3d-models/interior/office-interior/dr-room | Expanded to 2.6× original width/depth; C++ splits built-in nodes; visual check pending | no | — | imported |
| S2-E9–S2-E58 | dr_room_node_01–50 | 50 separate built-in room objects | Mohamed | Mesh-bearing nodes in `assets/models/scene2/dr_room/Opration_Theater.glb` | C++ Assimp loader creates one model per node; embedded images are shared | Current Phong shader samples diffuse/base color | Same Dr Room source; permission note in `docs/THIRD_PARTY_NOTICES.md` | https://www.cgtrader.com/free-3d-models/interior/office-interior/dr-room | Room expands 2.6×; desk groups stay anchored; sink/drain nodes 14 and 33 move +0.27 on Z toward the inner wall; visual check pending | **4 configured (Yousef):** node 17 phone handset, node 14 top paper, node 36 chair, node 19 top drawer | see Scene 2 interactions below | imported |
| S2-E1 | operating_table | Operating table | Yousef | `assets/models/scene2/operating_table/operating-table.obj` | OBJ + MTL | 2K external textures in download (base color sampled) | CC0 1.0 | https://grab3d.com/models/furniture/operating-table/ | Not loaded in the current Dr Room layout; source file retained | no | — | imported (loaded by Scene2.cpp addSeparateProps, scale 1.25) |
| S2-E2 | microscope | Microscope | Yousef | `assets/models/scene2/microscope/microscope.obj` | OBJ + MTL | 2K external textures in download (base color sampled) | CC0 1.0 | https://grab3d.com/models/props/microscope/ | Not loaded in the current Dr Room layout; source file retained | no | — | imported (loaded by Scene2.cpp addSeparateProps, scale 1.25) |
| S2-E3 | medical_monitor | Patient vital-signs monitor | Yousef | `assets/models/scene2/medical_monitor/patient-monitor.obj` | OBJ + MTL | 2K external textures in download (base color sampled); screen glow materials use Kd colors | CC0 1.0 | https://grab3d.com/models/electronics/patient-monitor/ | Not loaded in the current Dr Room layout; source file retained | no | — | imported (loaded by Scene2.cpp addSeparateProps, scale 1.25) |
| S2-E4 | iv_stand | IV stand with saline bag and pump | Yousef | `assets/models/scene2/iv_stand/iv-stand.obj` | OBJ + MTL | 2K external textures in download (base color sampled) | CC0 1.0 | https://grab3d.com/models/props/iv-stand/ | Not loaded in the current Dr Room layout; source file retained | no | — | imported (loaded by Scene2.cpp addSeparateProps, scale 1.25) |
| S2-E5 | specimen_container | Test tube rack with sample tubes | Mohamed | `assets/models/scene2/specimen_container/test-tube-rack.obj` | OBJ + MTL | 2K external textures in download | CC0 1.0 | https://grab3d.com/models/props/test-tube-rack/ | Not loaded in the current Dr Room layout; source file retained | no | — | imported (loaded by Scene2.cpp addSeparateProps, scale 1.25) |
| S2-E6 | surgical_trolley | Medical cart with drawers (source retained, not currently drawn) | Mohamed | assets/models/scene2/surgical_trolley/medical-cart.obj | OBJ + MTL | 2K external textures in download | CC0 1.0 | https://grab3d.com/models/furniture/medical-cart/ | Not loaded in the operating-room layout | no | — | imported (loaded by Scene2.cpp addSeparateProps, scale 1.25) |
| S2-E7 | ventilation_fan | Industrial ventilation fan | Mohamed | `assets/models/scene2/ventilation_fan/industrial-fan.obj` | OBJ + MTL | 2K external textures in download | CC0 1.0 | https://grab3d.com/models/electronics/industrial-fan/ | Not loaded in the current Dr Room layout; source file retained | no | — | acquired |
| S2-E8 | medical_storage_box | First aid storage case | Mohamed | `assets/models/scene2/medical_storage_box/first-aid-kit.obj` | OBJ + MTL | 2K external textures in download | CC0 1.0 | https://grab3d.com/models/props/first-aid-kit/ | Not loaded in the current Dr Room layout; source file retained | no | — | acquired |

| S2-Y1 | drawer_tools | Syringe, scissors, stethoscope inside the desk's top drawer | Yousef | `assets/models/scene2/drawer_tools/{syringe,scissors,stethoscope}/*.obj` | OBJ + MTL | Base color sampled; blood stains painted onto a copy of each texture in code | CC0 1.0 | https://grab3d.com/models/props/syringe/ , https://grab3d.com/models/props/scissors/ , https://grab3d.com/models/props/stethoscope/ | Merged into the drawer model at load (scales 0.9 / 1.0 / 0.7) | part of drawer | slides out with the drawer | acquired |

### Scene 2 Dr Room loading (C++)

The wall bulb (node 06) uses `bulb_glass.png` and the fluorescent tube (node 09) uses `tube_glass.png`. Both are original textures generated procedurally in C++ and stored beside the GLB in `assets/models/scene2/dr_room/`. Scene2.cpp supplies their missing texture coordinates at load time.

### Scene 2 interactions (Yousef, 2026-12-11)

| Object | Source | Interaction |
|--------|--------|-------------|
| Green rotary phone | Dr Room node 17; handset split out in code as `scene2_phone_handset` | Phone rings (vibrates) until picked up; E moves the handset up toward the camera, then rotates it to face the player; red "HELP ME PLEASE" on screen; E hangs up |
| Top paper on the rolling cart | Dr Room node 14; top-shelf sheet split out as `cart_top_paper` | E lifts the paper toward the camera and shows the doctor's notes; E puts it back |
| Office chair | Dr Room node 36 | E spins it one full turn |
| Desk top drawer | Dr Room node 19; top drawer front + handle split out as `desk_top_drawer` | E slides it open: bloody cloth, syringe, scissors, stethoscope (S2-Y1); E closes it |

- The only Scene 2 room is the Dr Room GLB at `assets/models/scene2/dr_room/Opration_Theater.glb`. C++ loads it, splits its built-in nodes when possible, and applies the room expansion and per-node placement at runtime. If node splitting fails, C++ loads this same GLB as one model; it never switches to a different room.
- Scene 2 uses C++ Assimp code to load each mesh-bearing GLB node as a separate object. During room expansion, nodes 16–30 stay together around desk node 19, node 32 stays with table node 34, and sink/drain nodes 14 and 33 move +0.27 on Z toward the inner wall. `Scene2::configureInteractions` registers four E targets (phone handset, cart paper, office chair, desk drawer) through `InteractiveProps::prepareScene2Props`. Source configuration is present; manual runtime acceptance is pending. No Python helper is used.
- `src/Scene2.cpp` uses only the Dr Room GLB at the repository asset path. The former CC BY operating-room fallback has been removed from the source and working copy.

## Audio (bonus, Yousef)

The original music, footsteps, keypad, and UI sounds use scripts/generate_audio.py. The C++ utility scripts/generate_interaction_audio.cpp creates simple effects, converts the included CC0 Foley recordings, and extracts the first five seconds of the supplied Scream.mp4 with Windows Media Foundation. The 911 operator line is Windows built-in text-to-speech (Microsoft Zira, System.Speech) passed through a telephone filter.

| File | Description | Source | Status |
|------|-------------|--------|--------|
| `background.mp3` | Serenity from Resident Evil 4, 94 s loop with trailing silence trimmed | MP3 supplied by Mohamed | Installed locally, redistribution rights unverified |
| `music_jazz.wav` | Fallback 40 s light jazz loop (electric piano, walking bass, ride/brushes, vibraphone) | Generated | acquired |
| `footstep_1..3.wav` | Footsteps | Generated | acquired |
| `dtmf_0..9.wav` | Keypad beeps (DTMF tone pairs) | Generated | acquired |
| `call_911.wav` | Ringback + operator "Nine one one, what's your emergency?" | Generated + Windows TTS | acquired |
| `scream.wav` | Horror scream + low stinger | Generated | acquired |
| `interact_chime.wav` | Prompt chime | Generated | acquired |
| `swoosh.wav` | Scene switch swoosh | Generated | acquired |
| fan_switch.wav | Fan switch click and motor start/stop | Generated by the C++ utility | acquired |
| computer_typing.wav | Short recorded keyboard typing | CC0 recording converted by the C++ utility | acquired |
| door_creak.wav | Recorded door opening, creak, and closing | CC0 recording converted by the C++ utility | acquired |
| scene2_phone_ring.wav | Repeating phone ring cadence near the Scene 2 handset | Generated by the C++ utility | acquired |
| scene2_phone_scream.wav | First 5.00 seconds of the supplied scream clip | Scream.mp4, user-provided | acquired |
| drawer_slide.wav | Recorded wooden drawer opening | CC0 recording converted by the C++ utility | acquired |
| paper_rustle.wav | Recorded paper pickup rustle | CC0 recording converted by the C++ utility | acquired |
| chair_roll.wav | Recorded chair wheels rolling | CC0 recording converted by the C++ utility | acquired |

## Ground surfaces

| Slot | ID | Scene | Owner | Filename | Textures | License | Source | Status |
|------|----|-------|-------|----------|----------|---------|--------|--------|
| S1-G | ground_reception | Scene 1 | Mostafa | pending | pending | pending | pending | pending |
| S2-G | ground_operating_room | Scene 2 | Mohamed | Floor included in the Dr Room repository asset | Embedded room images | CGTrader Royalty Free; separate permission for this repository reported by Mohamed | https://www.cgtrader.com/free-3d-models/interior/office-interior/dr-room | Loaded with the room model | imported |

Team preference: **distinct** ground assets per scene when practical (conservative vs no-repetition ambiguity).

## Player models

| Slot | ID | Scene | Owner | Filename | Textures | License | Source | Status | Notes |
|------|----|-------|-------|----------|----------|---------|--------|--------|-------|
| P1 | player_scene1 | Scene 1 | Mohamed (integration; model supplied by Mostafa) | `assets/models/player/detective/Detective.fbx` | Repository copies of external `Texture.png` files (8×8); runtime check pending | CGTrader Royalty Free (No AI); separate permission to include this file in the repository reported by Mohamed | [CGTrader model #2883906](https://www.cgtrader.com/free-3d-models/character/man/low-poly-detective) | imported | Shared C++ loader scales the static bind pose to 1.8 units. No sitting/walking clips were supplied. |
| P2 | player_scene2 | Scene 2 | Mohamed (shared loader approved by Ahmed) | `assets/models/player/detective/Detective.fbx` | Same repository texture files as P1 | Same Detective source and permission note as P1 | [CGTrader model #2883906](https://www.cgtrader.com/free-3d-models/character/man/low-poly-detective) | imported | Scene 1 and Scene 2 use the same shared C++ player loader and model path. No sitting/walking clips were supplied. |

## Smoke-test only (not a submission environment asset)

| ID | Path | Purpose | Status |
|----|------|---------|--------|
| smoke_backpack | `assets/models/backpack/` | Optional Lab 4 sample; not loaded by the current application scenes | local-only university sample |

Attribution: see `assets/models/backpack/source_attribution.txt`.
