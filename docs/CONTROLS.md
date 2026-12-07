# Controls

Proposed shared mapping. Implement edge-trigger for discrete actions.

| Key | Action | Held vs single-press | Owner |
|-----|--------|----------------------|-------|
| W / S | Move forward / backward | Held | Ahmed |
| A / D | Move left / right | Held | Ahmed |
| Arrow Left / Right | Turn yaw | Held | Ahmed |
| Arrow Up / Down | Look pitch | Held | Ahmed |
| E | Interact | **Single-press (edge)** | Ahmed input → Yousef interaction |
| 1 | Switch to Scene 1 | Edge | Ahmed |
| 2 | Switch to Scene 2 | Edge | Ahmed |
| H | Toggle horror | Edge | Ahmed (+ Mohamed lights, Yousef objects) |
| F1 | Top view | Edge | Ahmed |
| F2 | Front view | Edge | Ahmed |
| F3 | Side view | Edge | Ahmed |
| F4 | Perspective (toggle 1st / 3rd person) | Edge | Ahmed |
| L | Toggle animated light intensity | Edge toggle | Mohamed |
| Escape | Exit | Edge / press | Ahmed |

## Conflict-resolution rules

1. **E is reserved for interaction.** Do not bind E to vertical camera fly (Lab 4 demo used E for DOWN — removed in foundation).
2. Interaction eligibility uses **logical player position + forward**, not the overhead/fixed camera eye.
3. Scene switch during an active interaction: **cancel interaction → restore object → release camera override → switch → spawn**.
4. Horror remains toggleable during interactions.
5. Mouse look is optional and must not replace full keyboard operation.
6. UI camera buttons mirror F1–F4; keyboard alone is sufficient for grading.

## Foundation status

Implemented in smoke-test `main.cpp`: W/S/A/D, arrows, Escape, 1/2, H, and L light animation toggle (runtime check pending), E edge detect stub.

Not yet fully implemented: F1–F4 camera modes, visible UI buttons, full interaction.
