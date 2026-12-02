# Team tasks

## Ahmed — Member 1 (`feature/ahmed-player-camera`)

**Scope:** Player movement/state, keyboard input, time-based nav, bounds clamping, scene switching, FP/TP cameras, Top/Front/Side ortho framing, four visible camera controls, camera override API, horror toggle + shake.

**Deliverables:** `Player.*`, `Input.*`, `CameraController.*`, `UI.*`, integrate hooks in `main.cpp`.

**Depends on:** `Common.h` scene bounds/spawn; Mostafa/Mohamed scene data; Yousef override requests.

**Acceptance:** Move in all five views; switch scenes anytime; F1–F4 + visible buttons; E edge-trigger only; horror shake without permanently moving player.

**Difficulty:** High · **DoD:** Checklist items for cameras/nav/UI pass; demoable explanation ready.

**Asset sourcing:** Scene 1 desk, bench, cabinet, wheelchair.

---

## Yousef — Member 2 (`feature/yousef-interactions`)

**Scope:** Shared interaction system; distance + angle; nearest eligible; start/update/complete/cancel; camera override request/release; translate/rotate/scale/color animations; restore; horror autonomous motion.

**Deliverables:** `Interaction.*`, `Animation.*`.

**Depends on:** Ahmed override API; scene object configs from Mostafa/Mohamed.

**Acceptance:** Eight interactions; multiple animation types; invalid distance/angle no-ops; focus + restore; safe cancel on scene switch.

**Difficulty:** High · **DoD:** Interaction tests in `TEST_CHECKLIST.md` pass.

**Asset sourcing:** Scene 2 table, microscope, monitor, IV stand.

---

## Mostafa — Member 3 (`feature/mostafa-models-scene1`)

**Scope:** Assimp/mesh/texture correctness; shared `Scene` types/helpers; Scene 1 layout (8+ env models), ground, bounds, spawn, interaction config; player model import coordination.

**Deliverables:** Loader fixes as needed; `Scene.*`, `Scene1.*`; registry updates for Scene 1 assets.

**Depends on:** Foundation loader; Ahmed player render hook; Yousef interaction fields.

**Acceptance:** Eight unique textured env models; ground textured; no repeats; interactions configured; smoke models replaced.

**Difficulty:** High · **DoD:** Scene 1 visual + registry verification complete.

**Asset sourcing:** Scene 1 door, clock, lamp, telephone (+ loader ownership).

---

## Mohamed — Member 4 (`feature/mohamed-lighting-scene2`)

**Scope:** Dir/point/spot Phong lighting; texture+light integration; vertex/fragment lighting shaders; intensity animation; horror lighting; Scene 2 layout/ground/bounds/spawn/interactions.

**Deliverables:** `Lighting.*`, `Scene2.*`, `shaders/lighting.*` (finalize).

**Depends on:** Mesh sampler contract; Scene system; Ahmed spotlight follow data.

**Acceptance:** Three light types visibly affect textured models in both scenes; intensity changes; horror lights restore cleanly; Scene 2 eight unique models.

**Difficulty:** High · **DoD:** Lighting + Scene 2 checklist items pass.

**Asset sourcing:** Scene 2 container, trolley, fan, storage box.

---

## Shared (all)

Integration testing, code explanation for demos, submission video participation.  
Audio bonus only after mandatory features work.
