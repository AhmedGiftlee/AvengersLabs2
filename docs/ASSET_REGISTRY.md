# Asset registry

**Theme (provisional):** The Forgotten Hospital  
**Rule:** No repeated environment models within or between scenes.  
**Status values:** `pending` | `acquired` | `imported` | `textured-verified` | `rejected`

Do **not** mark acquired until a real file exists with license/source recorded.  
The four Mohamed candidates below were downloaded; runtime import and texture rendering remain unverified.

Prefer simple static **OBJ + MTL + external diffuse textures**. Avoid skeletal animation and unsupported embedded textures.

---

## Scene 1 — Abandoned Reception (environment ×8)

| Slot | ID | Description | Owner | Filename | Format | Textures | License | Source URL | Transform notes | Interactive | Interaction | Status |
|------|----|-------------|-------|----------|--------|----------|---------|------------|-----------------|-------------|-------------|--------|
| S1-E1 | reception_desk | Reception desk | Ahmed | pending | pending | pending | pending | pending | pending | no | — | pending |
| S1-E2 | waiting_bench | Waiting bench | Ahmed | pending | pending | pending | pending | pending | pending | no | — | pending |
| S1-E3 | filing_cabinet | Filing cabinet | Ahmed | pending | pending | pending | pending | pending | pending | no | — | pending |
| S1-E4 | wheelchair | Wheelchair | Ahmed | pending | pending | pending | pending | pending | pending | **yes** | translate | pending |
| S1-E5 | hospital_door | Hospital door | Mostafa | pending | pending | pending | pending | pending | pending | **yes** | rotate | pending |
| S1-E6 | wall_clock | Wall clock | Mostafa | pending | pending | pending | pending | pending | pending | no | — | pending |
| S1-E7 | table_lamp | Table lamp | Mostafa | pending | pending | pending | pending | pending | pending | **yes** | color/intensity | pending |
| S1-E8 | telephone | Telephone | Mostafa | pending | pending | pending | pending | pending | pending | **yes** | rotate/shake | pending |

## Scene 2 — Restricted Laboratory (environment ×8)

| Slot | ID | Description | Owner | Filename | Format | Textures | License | Source URL | Transform notes | Interactive | Interaction | Status |
|------|----|-------------|-------|----------|--------|----------|---------|------------|-----------------|-------------|-------------|--------|
| S2-E1 | operating_table | Operating table | Yousef | pending | pending | pending | pending | pending | pending | no | — | pending |
| S2-E2 | microscope | Microscope | Yousef | pending | pending | pending | pending | pending | pending | no | — | pending |
| S2-E3 | medical_monitor | Medical monitor | Yousef | pending | pending | pending | pending | pending | pending | **yes** | color change | pending |
| S2-E4 | iv_stand | IV stand | Yousef | pending | pending | pending | pending | pending | pending | no | — | pending |
| S2-E5 | specimen_container | Test tube rack with sample tubes | Mohamed | `assets/models/scene2/specimen_container/test-tube-rack.obj` | OBJ + MTL | 2K external textures in download | CC0 1.0 | https://grab3d.com/models/props/test-tube-rack/ | Small tabletop prop; scale/placement to verify after import | **yes** | float/translate | acquired |
| S2-E6 | surgical_trolley | Medical cart with drawers | Mohamed | `assets/models/scene2/surgical_trolley/medical-cart.obj` | OBJ + MTL | 2K external textures in download | CC0 1.0 | https://grab3d.com/models/furniture/medical-cart/ | Real scale; placement to verify after import | no | — | acquired |
| S2-E7 | ventilation_fan | Industrial ventilation fan | Mohamed | `assets/models/scene2/ventilation_fan/industrial-fan.obj` | OBJ + MTL | 2K external textures in download | CC0 1.0 | https://grab3d.com/models/electronics/industrial-fan/ | Large fan; scale and rotation axis to verify after import | **yes** | rotate | acquired |
| S2-E8 | medical_storage_box | First aid storage case | Mohamed | `assets/models/scene2/medical_storage_box/first-aid-kit.obj` | OBJ + MTL | 2K external textures in download | CC0 1.0 | https://grab3d.com/models/props/first-aid-kit/ | Small tabletop case; scale/placement to verify after import | **yes** | scale | acquired |

## Ground surfaces

| Slot | ID | Scene | Owner | Filename | Textures | License | Source | Status |
|------|----|-------|-------|----------|----------|---------|--------|--------|
| S1-G | ground_reception | Scene 1 | Mostafa | pending | pending | pending | pending | pending |
| S2-G | ground_lab | Scene 2 | Mohamed | `assets/models/scene2/lab_floor/lab-floor.obj` | `lab-floor.ppm` | Team-created | — | acquired |

Team preference: **distinct** ground assets per scene when practical (conservative vs no-repetition ambiguity).

## Player models

| Slot | ID | Scene | Owner | Filename | Textures | License | Source | Status | Notes |
|------|----|-------|-------|----------|----------|---------|--------|--------|-------|
| P1 | player_scene1 | Scene 1 | Mostafa (coord) | pending | pending | pending | pending | pending | Prefer distinct if practical |
| P2 | player_scene2 | Scene 2 | Mostafa (coord) | pending | pending | pending | pending | pending | PDF may allow one shared player — document final choice |

## Smoke-test only (not a submission environment asset)

| ID | Path | Purpose | Status |
|----|------|---------|--------|
| smoke_backpack | `assets/models/backpack/` | Lab 4 loader/runtime verification | imported (university sample) |

Attribution: see `assets/models/backpack/source_attribution.txt`.
