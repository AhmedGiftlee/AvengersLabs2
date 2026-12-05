# Project status

Last updated: 2026-12-05 (Ahmed Batch 1.1 — TP pitch + camera guards)  
Coordinator: Ahmed Hesham (`feature/ahmed-player-camera`)

## What exists

- Foundation + clean-clone validation (earlier phases).
- **Ahmed Batch 1:** WASD/arrows, scene bounds clamp, FP/TP/Top/Front/Side cameras, F1–F4 edge input, scene 1/2 + horror flag preserved.
- **Ahmed Batch 1.1:** Third-person pitch orbit; aspect guards for zero W/H; configurable provisional scene height; expanded math tests.
- Smoke backpack still used for environment; cyan cube = **temporary player proxy** (not final asset).
- Fixed-view framing uses provisional height 6.0 — **not** verified against final hospital assets.

## Build / run (Batch 1.1 machine)

| Check | Result |
|-------|--------|
| Debug x64 | Succeeded (LNK4098 known) |
| Release x64 | Succeeded |
| OpenGL / shaders / backpack load / horror state | PASS (smoke log) |
| Player/camera math self-test (Batch 1.1) | PASS (console) |
| Visual textured backpack | pass (Ahmed earlier VS verification) |
| Visual TP pitch Up/Down in VS | **NOT VERIFIED by agent** — Ahmed must confirm manually |
| Visual five camera modes / WASD in VS | **NOT VERIFIED by agent** — Ahmed must confirm manually |
| Final hospital fixed-view framing | pending assets (Mostafa) |
| objectTint / lighting appearance | pending (Mohamed) |
| On-screen UI buttons | pending (Ahmed Batch 2) |
| Full horror camera shake | pending |

## Batch 2 (Ahmed) prerequisites

- Visible Top/Front/Side/Perspective buttons.
- Full horror camera shake animation.
- Integrate with Yousef override during real interactions.
- Swap smoke player proxy when Mostafa provides player models.
