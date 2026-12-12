# Project requirements checklist

**Source of truth:** `_reference/Graphics Proj2 Decsription.pdf` (5 pages).  
Page numbers below refer to that PDF’s printed “N of 5” markers.

Status values: `pending` | `in_progress` | `done` | `blocked`

Owners: Ahmed | Yousef | Mostafa | Mohamed | Team

---

## A. Official PDF requirements

| # | Requirement | PDF page | Owner | Verification | Status |
|---|-------------|----------|-------|--------------|--------|
| R01 | Explorable 3D world with horror effect in modern OpenGL | 1 | Team | Demo both scenes + horror | pending |
| R02 | Player moves with keyboard | 1 | Ahmed | Manual WASD/arrows | pending |
| R03 | Object interactions with camera reframing | 1–2 | Yousef | Manual interact demo | pending |
| R04 | At least three light sources | 1, 3 | Mohamed | Visual light contribution | pending |
| R05 | On-screen buttons for top/front/side (+ perspective) | 1, 3 | Ahmed | Visible UI + keys | pending |
| R06 | Team-chosen theme; two different rooms/scenes | 1 | Team | Theme docs + two scenes | in_progress (theme provisional) |
| R07 | World built from imported 3D models (.obj/.fbx/etc.) | 1 | Mostafa/Mohamed | Assimp load | pending |
| R08 | Textures on every model (flat color alone insufficient) | 1 | Mostafa/Mohamed | Visual textured surfaces | pending |
| R09 | Per-model matrix: translate, rotate, scale | 1 | Mostafa/Mohamed | Inspect model matrices | pending |
| R10 | Textured ground surface | 1 | Mostafa/Mohamed | Ground visible/textured | pending |
| R11 | Boundaries left/right/forward/backward | 1 | Ahmed (+ scene bounds by Mostafa/Mohamed) | Cannot leave bounds | pending |
| R12 | Keyboard navigation examples W/S A/D arrows E | 1 | Ahmed | Controls match docs | pending |
| R13 | Time-based movement (frame-rate independent) | 1 | Ahmed | Compare low/high FPS | pending |
| R14 | Two scenes; different models; **no repeated models** within or between scenes | 2 | Mostafa/Mohamed | Asset registry uniqueness | pending |
| R15 | Minimum **8 imported models per scene** | 2 | Mostafa/Mohamed | Count env models | pending |
| R16 | Scenes look realistic (not random clutter) | 2 | Mostafa/Mohamed | Visual review | pending |
| R17 | Four interactive imported objects (PDF p.2; scope interpreted per scene — see §B.6) | 2 | Yousef + scene owners | Demo 4 interactives × 2 scenes | pending |
| R18 | Interaction when close + designated key | 2 | Yousef | Distance gate | pending |
| R19 | Visible response; multiple animation types mandatory | 2 | Yousef | Translate/rotate/scale/color mix | pending |
| R20 | Per-object interaction range and viewing angle | 2 | Yousef | Angle + distance tests | pending |
| R21 | Key outside range must not trigger | 2 | Yousef | Negative test | pending |
| R22 | Auto camera move to predefined focus; object fills most of view | 2 | Yousef + Ahmed override API | Focus pose demo | pending |
| R23 | After interaction: restore camera + object initial state | 2 | Yousef | Reset verification | pending |
| R24 | Player model required (theme-appropriate) | 2 | Mostafa (coord) + Ahmed render | Visible player (3rd person) | pending |
| R25 | Scene switch by keypress anytime; no fixed sequence; no restart | 2 | Ahmed | Keys 1/2 anytime | pending |
| R26 | First-person and third-person perspectives | 3 | Ahmed | Toggle F4 | pending |
| R27 | Buttons: Top, Front, Side, Perspective | 3 | Ahmed | Four controls | pending |
| R28 | Each fixed view frames whole scene | 3 | Ahmed | Ortho framing | pending |
| R29 | Player movable in every view; return to normal navigation | 3 | Ahmed | Move under Top/Front/Side | pending |
| R30 | ≥3 light sources, each different type (dir/point/spot) | 3 | Mohamed | Visual each type | code done; Scene 2 each type captured in temporary isolated-light builds |
| R31 | Lighting calculated in shaders; visible on textured models | 3 | Mohamed | Lit textures | code and Scene 2 textured-wall capture pass |
| R32 | Light color intensities change (keys or automatic) | 3 | Mohamed | Keyboard intensity control | Starts weak. L switches all three lights between weak and strong. |
| R33 | Horror toggle any scene/anytime | 4 | Ahmed input + all systems | H key both scenes | pending |
| R34 | Horror: camera movement | 4 | Ahmed | Shake visible | pending |
| R35 | Horror: light effects & animations | 4 | Mohamed | Creepy lights | code and startup state tests pass; manual visual check pending |
| R36 | Horror: autonomous object animations | 4 | Yousef | Objects move alone | pending |
| R37 | OpenGL 3.3+ core with own vertex/fragment shaders | 5 | Team | Context + GLSL | done (foundation uses 4.3) |
| R38 | Submission: zero compile errors | 5 | Team | Clean build | in_progress |
| R39 | Submit sources in ZIP; naming `[Team]-[Member].zip` | 5 | Team | Submission checklist | pending |
| R40 | Assets not required in ZIP; Drive access; prefer separate video link | 5 | Team | Submission checklist | pending |
| R41 | Video 2–5 min with required opening sequence + voiceover | 4–5 | Team | Video review | pending |
| R42 | Deadline Dec 12, 2026 11:59 PM | 5 | Team | Calendar | pending |

### Bonus (optional, not mandatory)

| # | Requirement | PDF page | Owner | Status |
|---|-------------|----------|-------|--------|
| B01 | Five distinct sound effects | 4 | Unassigned until mandatory done | pending |

---

## B. Ambiguities (PDF wording)

1. **Player model uniqueness:** PDF requires a player model and forbids repeating environment models across scenes. It does **not** clearly forbid one shared player character asset in both scenes. Team preference: distinct player/floor assets per scene if practical; shared player may be acceptable — document the choice when assets are approved.
2. **“Minimum of 8 imported 3D models”:** PDF states each scene must consist of a minimum of 8 imported 3D models. It does not explicitly say whether player and ground count toward that eight. See mandatory team target T01.
3. **On-screen buttons:** Keyboard activation is explicitly allowed; mouse optional.
4. **Submission form URL:** PDF says “this form” without a usable URL in the extracted text — do not invent one.
5. **Assimp node transforms:** Static model imports use aiProcess_PreTransformVertices, so node transforms are baked before meshes are drawn.
6. **Interactive object count (PDF p.2):** Exact quote context: after requiring two scenes, different models, no repeats, and ≥8 models per scene, the PDF says *“Four objects (imported models) must be interactive meaning that:”* and lists interaction rules. The sentence does **not** literally say “per scene,” but the surrounding paragraph is written in per-scene terms. **Team reading (mandatory for us): four interactive objects in each scene (eight total).** Do not treat “four total across the whole project” as acceptable for AvengersLabs2.

---

## C. Mandatory team acceptance targets

These are **team gates** for “done,” not alternate weaker readings of the PDF. They may be stricter than the least-demanding possible PDF reading. Do not reduce them.

| ID | Team acceptance criterion | Relation to PDF |
|----|---------------------------|-----------------|
| T01 | **8 unique environment models per scene, excluding player and ground** | Conservative count for R15 so player/ground cannot shrink the visible room set |
| T02 | **4 interactive objects per scene, 8 total** | Mandatory team reading of R17 / §B.6 — not optional |
| T03 | Textured player representation in both scenes | Prefer distinct assets if practical (see §B.1) |
| T04 | Distinct environment models even if two assets look similar | Avoid repetition disputes under R14 |
| T05 | Prefer distinct floor models per scene | Avoid ambiguity with no-repetition rule |
| T06 | At least three distinct lighting types active in both scenes | Apply R30 in each scene |

When demoing, say clearly: “PDF wording for interactives is slightly ambiguous on scope; our team requires four per scene.”
