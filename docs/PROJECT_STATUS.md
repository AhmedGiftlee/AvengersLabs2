# Project status

Last updated: 2026-12-05 (Ahmed Batch 2.1 — UNPACK_ALIGNMENT restore + manual acceptance)  
Coordinator: Ahmed Hesham (`feature/ahmed-player-camera`)

## What exists

- **Batch 1 / 1.1:** movement, five cameras, TP pitch, aspect guards.
- **Batch 2 / 2.1:** on-screen buttons (responsive 1-row / 2×2), shared `applyCameraButton`, scene switch, override API, player draw hook, UI GL state restore (incl. font-atlas `GL_UNPACK_ALIGNMENT`), UI program cleanup.
- `Interaction.cpp` remains at Yousef baseline; see `docs/YOUSEF_CANCEL_HANDOFF.md`.

## Build / run (Batch 2.1 machine)

| Check | Result |
|-------|--------|
| Debug x64 | Succeeded (LNK4098 known) |
| Release x64 | Succeeded |
| Horror / player math / override / UI layout / UI shader link | PASS (console) |
| Ahmed Batch 2 manual VS acceptance (12 tests + related B01–B13, B19–B21) | **pass** (Ahmed, 2026-12-05) |
| Real imported player model (B22) | **pending** (Mostafa) |
| Yousef interaction eligibility / animations | **pending** |
| Mohamed lighting / Scene 2 visuals | **pending** |
| Full horror camera shake | **pending** (Ahmed Batch 3) |

## Commit readiness

Ahmed **can commit** Batch 2 + 2.1 when he asks. Do not auto-commit/push.
