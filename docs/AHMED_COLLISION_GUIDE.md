# Ahmed — Player & Camera Collision Guide

Internal teaching notes for Member 1 (Ahmed). Not part of the source-only submission ZIP.

## 1. What collision detection means

We stop the player from walking through walls/furniture, and we pull the third-person camera in when a wall sits between the player and the camera.

This project uses **simple boxes**, not a physics engine. No gravity, jumping, Bullet, or PhysX.

## 2. What an AABB is

**AABB** = Axis-Aligned Bounding Box.

A box whose faces are parallel to the world X, Y, and Z axes. It is defined only by two corners:

- `min` = smallest x, y, z  
- `max` = largest x, y, z  

Example:

```
min = (-1, 0, -1)
max = ( 1, 2,  1)
```

That is a 2×2×2 box centered at the origin, standing 2 units tall.

## 3. Min / max coordinates

A point `p` is **inside** the box when:

```
min.x <= p.x <= max.x
AND min.y <= p.y <= max.y
AND min.z <= p.z <= max.z
```

Two AABBs **overlap** when they overlap on **all three** axes at once (see `Collision::aabbOverlap`).

## 4. How player collision works

1. Represent the player as a small AABB (`radius` on XZ, `height` on Y) with feet at `player.position`.
2. Compute the proposed move: `dir * moveSpeed * deltaTime` (Y forced to 0).
3. Subdivide long moves into short steps (`maxStepDistance`) so large `deltaTime` cannot tunnel through thin walls.
4. For each sub-step, try **X alone**, then **Z alone**.
5. If the candidate player box overlaps any solid, reject that axis.
6. **Escape exception:** if the player is *already* overlapping (animated door / horror prop), allow a step only when it **reduces** XZ penetration. No teleport.
7. Clamp to `SceneBounds` afterward (existing safety net).

Entry point used by gameplay: `Collision::movePlayer` (called from `Input::processHeldKeys`).

`Player::move` is unchanged for older Batch 1 math tests (no solids).

## 5. Why X and Z are checked separately

If we move diagonally in one shot and hit a wall, both components would be cancelled and the player would **stick**.

Checking X then Z lets the free axis continue → the player **slides** along walls and desks.

Franco reminder in code:

```text
// Bncheck X w Z lwa7dhom 3ashan el player yez7ala2 gamb el 7eeta.
```

## 6. How camera obstruction is detected

For third-person we take the segment:

```
focus (look-at on the player)  →  desiredEye (behind / above)
```

We test that segment against every solid AABB with the **slab method** (`Collision::segmentHitsAabb`).

If the segment enters a box at parameter `t` in `[0,1]`, that wall is between the player and the camera.

## 7. How camera distance is shortened (safe max wins)

```
safeMax = tHit * fullLength - safetyMargin   # may be < minDistance
safeMax = max(0, safeMax)
dist = min(fullLength, safeMax)
# Preferred minDistance is used ONLY when safeMax already allows it.
# NEVER force dist = minDistance if that would put the eye inside the wall.
eye = focus + normalize(desired - focus) * dist
```

**Bug that was fixed:** forcing `max(safeMax, minDistance)` placed the eye *inside* a wall at z=0.20–0.50 when `minDistance=0.35`.

Franco: `El camera lazm te2af abl el 7eeta, 7atta law el distance as8ar men el minimum.`

**Zero-space fallback (second fix):** when `safeMax` is ~0 (focus almost on the wall) the old code did `focus + dir * 0.001`, which could land **inside** the wall with no check. The replacement:

1. Tries the shortened boom only if that point is outside **all** solids and not coincident with the look-at.
2. Otherwise tries deterministic alternatives (opposite boom / lateral / up, then push-out of the focus).
3. Every candidate is validated with `pointInside` against the full solid list.
4. Identical focus/desired no longer returns a coincident eye (invalid `lookAt`).

Franco: `El fallback el 2adeem (focus + 0.001*dir) kan byed5ol gowa el 7eeta men 8er check.`

When the wall disappears, there is no hit → full distance returns.

### Camera up vector and a valid view matrix

`glm::lookAt(eye, target, up)` uses `up` to decide which way is the top of the picture. Our usual up is `(0, 1, 0)`. The direction from eye to target must have some angle from up: GLM uses a cross product to make the camera's right vector, and the cross product is zero if both vectors point along the same line.

For example, an eye at `(0, 1.2, 0)` looking at `(0, 1.4, 0)` points straight up. Its direction and `(0, 1, 0)` are parallel, so the view matrix can contain invalid numbers. A dot product close to `+1` or `-1` identifies this case. `makePerspective` uses `(0, 0, -1)` as up in that case (or `(1, 0, 0)` if the view points along Z). The eye stays at its collision-safe position; only the picture's up direction changes for that frame.

Franco: `Law el camera basel fo2 aw ta7t 3alatool, el direction momken yeb2a parallel lel up.` The camera fix only builds the rendering matrix; it does not change `PlayerState` position, yaw, or pitch.

Fixed Top / Front / Side cameras **do not** use this.

**Interaction override cameras** use `resolveInteractionEye` only (push out if the eye itself is inside a solid). They do **not** run the third-person boom test, because the door target sits on a wall slab and would collapse the authored framing.

## 8. World-space object bounds

For each solid scene object:

1. Build the same model matrix as `SceneSystem::drawObject` (translate → rotate Y/X/Z → scale), including animation offsets.
2. For each mesh, find local min/max of vertex positions.
3. Transform the **8 corners** of that local box into world space.
4. Take the AABB of those world corners.

**Room shells:**

- Always add **four thin wall slabs** from `SceneBounds`.
- `wall_cube_008` (Scene 1): slab-only; furniture is separate OBJ parts.
- `operating_room` / `operating_room_shell` (Scene 2 combined models): **per-mesh** furniture AABBs that pass a size/height filter (tables, cabinets, beds, equipment). Never one box around the whole room.
- Local Dr Room split nodes (`dr_room_node_*`): each node is a normal scene object → one AABB each.

Floors, ceilings, fans, lights, tiny decor, phones/monitors are skipped.

`Collision::rebuildSolids` runs every frame after animations so moving doors update their boxes.

## 9. Horror and fixed views

- Horror shake is still computed fresh each frame (never accumulated).
- After shake on TP / FP, we **re-run** boom clamp (safeMax still wins — no minDistance penetration).
- Override: shake, then `resolveInteractionEye` only.
- Horror off restores the normal collision-safe pose.
- Fixed views keep cutaway rendering; **collision slabs remain** even when walls are hidden (cutaway ≠ collision).

## 10. Functions (Collision module)

| Function | Purpose |
|----------|---------|
| `playerSettings` / `cameraSettings` | Tunable constants |
| `rebuildSolids` | Wall slabs + furniture (incl. Scene2 per-mesh) |
| `solids` / `replaceSolidsForTest` | Read list / test inject |
| `playerAabbAt` | Player box at a feet position |
| `aabbOverlap` / `pointInsideAabb` | Box tests |
| `playerOverlapsSolids` | Player vs solid list |
| `segmentHitsAabb` | Camera boom vs box |
| `computeObjectWorldAabb` | One object → world AABB |
| `movePlayer` | XZ slide + subdivision + escape-if-stuck |
| `resolveThirdPersonEye` | Shorten eye; safeMax ≥ preferred min |
| `resolveInteractionEye` | Small push-out if eye inside a solid |
| `isSpawnClear` / `countFurnitureSolids` | Spawn + coverage helpers |

## Numerical example

Desk AABB: `min=(-0.5,0,-0.5)`, `max=(0.5,1,0.5)`.  
Player radius `0.28`, standing at `(0, 0, 1.2)`, moving toward `-Z`.

Player front reaches the desk when `z - 0.28 ≈ 0.5` → `z ≈ 0.78`.  
Further `-Z` motion is rejected; `+X` can still slide.

## Pseudocode

```
movePlayer(player, dir, dt, bounds, solids):
  step = dir * speed * dt   # y = 0
  for each substep of step:
    try x: if overlap → undo x
    try z: if overlap → undo z
    clamp to bounds

resolveEye(focus, desired, solids):
  t = nearest segment hit in [0,1] or none
  if none: return desired
  return focus + dir * max(minDist, t*len - margin)
```

## Likely TA questions

**Q: Why not one big box for the whole room mesh?**  
A: That box would fill the interior and the player could not move. We use four wall slabs plus per-furniture boxes.

**Q: Is this mesh-perfect collision?**  
A: No. AABBs are approximations (especially for rotated props). Good enough for a university OpenGL lab.

**Q: Does cutaway remove collision?**  
A: No. Cutaway only changes what is drawn.

**Q: Does horror change the player position?**  
A: No. Only the rendered camera eye/target are offset, then re-clamped.

## Tunable constants

Player (`Collision::playerSettings`):

- `radius = 0.28`
- `height = 1.70`
- `maxStepDistance = 0.12`
- `skin = 0.02`

Camera (`Collision::cameraSettings`):

- `safetyMargin = 0.18`
- `minDistance = 0.35`

## Final passage correction (December 11)

One AABB covers every vertex of an object, including the *empty* region between
its solid parts. `reception_cube_001` is a concave counter. Its old world box
covered X `-9.621..-3.612`, Z `-4.255..4.098`, so the visible entrances
looked open but collided. A **compound collider** is a short list of AABBs for
one model. `Collision::appendReceptionSections` now uses seven local boxes:
the middle counter, north front/back, south front, an authored front bridge,
and the two *separate* south-back pieces. It transforms
all eight corners of each box with the same translated/rotated/scaled model
matrix used for rendering. The original one-box collider is omitted.

The north entrance between the middle and front wing measures `1.157` world
units in the OBJ (Z `1.000..2.157`). The player radius is still `0.28`, with
`0.02` skin on each side, so its effective collision width is
`2 * (0.28 - 0.02) = 0.52`. A centered player therefore has about `0.637`
units of available center travel across that entrance. The nearby chair
narrows the approach further, so the tested route crosses at Z `1.70` and
X `-3.0` to `-6.0`; it then travels inside to the phone and back out.
The south-back entrance is the intended route to the receptionist chairs.
Ahmed's second screenshot showed that the apparent front-side gap between
`south_front` and `center` (world Z `-2.654..-1.000`) should remain a solid
counter boundary. `south_front_bridge` spans that gap only on the front
counter side (world X `-5.612..-3.612`), so the player cannot cross it from
either direction. The interior walking strip at X around `-6.0` remains open.

Ahmed's follow-up screenshot and movement log exposed another opening in the
south-back piece. The rejected position was `(-8.25859, -1, -4.54974)`;
the old `reception_cube_001#south_back` box covered world X
`-9.621..-6.003`, Z `-4.255..-3.046`. The OBJ has **no faces across**
local X `-2.640270..-1.052072` at that south edge. In world space, this
is a `1.588`-unit opening at X `-9.257..-7.668`. Two smaller south-back
boxes leave the opening clear. The effective player width `0.52` leaves
`1.068` units of center travel. P24 walks from Ahmed's exact logged
position through the opening to beside the receptionist chair and back;
P25 still blocks movement through the adjacent solid section.

The loaded Detective mesh measures X `1.225`, Y `1.800`, Z `0.442` in its
unrotated pose. X includes outstretched arms and clothing. The `0.52`
effective collision width is a body-footprint approximation: it is slightly
wider than the mesh's depth and intentionally narrower than the full arm
span. No radius, height, skin, or step constant was changed.

`chairs1_cube_003` and `chairs2_cube_005` each contain two rows in a single
OBJ. Their old box filled the walking strip beside the matching table.
`appendWaitingChairRows` uses one local AABB per actual row. In the Dr Room,
`dr_room_node_11` mixes an overhead span with a narrow support. Its two
per-mesh boxes replace the one object box. Vertical overlap lets the player
walk below the overhead box, while that box still stops the camera. Other Dr Room furnishings retain their
existing collision boxes.

### How to inspect a rejected movement

Set `AVENGERS_COLLISION_DEBUG=1` in the Visual Studio project's Debugging
Environment, then run the game. The console names the scene, object and
section/mesh, world min/max, player feet position, and attempted X/Z step.
It prints only when the rejected collider or axis changes. Remove the variable
for normal play. `Collision::setDiagnosticsEnabled` controls this diagnostic;
`Collision::movePlayer` remains independent of camera mode.

### Tests and TA explanation

P11-P14 use production `Collision::movePlayer` for a U-shaped counter,
valid/invalid passage widths, and diagonal entry. P15 checks the coarse
reception box is gone and recomputes the former object AABB to reproduce the
blocked entrance. P16 walks into the actual loaded Scene 1 reception through
the north front opening, visits its interior, and returns. P17 checks solid
counter sections. P18-P19 walk beside and into actual loaded Dr Room
furniture. P20 uses production interaction range/angle selection for the
phone and monitor from the reachable interior, plus the door and fan switch
after walking to the west wall. P21 crosses the two waiting
chair/table strips. P22 checks floor space beneath the Dr Room overhead
mesh. P23 starts at the real Scene 1 spawn and reaches the receptionist
chair through the front entrance. P24 walks through the south-back opening
from Ahmed's logged position; P25 checks the neighboring solid section.
P26 checks that the front-side gap in Ahmed's second screenshot rejects
movement from both outside and inside the counter.
C10 checks that the same overhead box misses the player's body but
remains in the camera's segment test. These routes use `movePlayer`, so they also cover subdivision and
X/Z wall sliding. Visual Studio manual movement is still needed to judge
the final appearance and feel.

For the TA: understand `playerSettings` (radius, skin, height, step),
`rebuildSolids` (classifies loaded scene objects),
`appendReceptionSections`/`appendWaitingChairRows` (local boxes),
`objectWorldMatrix` and `aabbFromLocalCorners` (match rendered transforms),
and `movePlayer` (separate X/Z and escape when already overlapping).
The camera uses the resulting world boxes to pull its eye in, while the
player's movement only uses its body box.
