# Physics

How things move, spin, fall and hit the terrain, and the traps along the way.

| Where | What |
|---|---|
| `src/physics/` | shared tags (`Frictioned`, `Grounded`, `DisableGravity`, ...), the exact step (`fun/`), profiling, tests (`tst/`) |
| `src/physics/physics2/` | 2D: `Velocity2D`, `Acceleration2D`, `Gravity2D`, `Torque2D` (spin), `Alpha2D`, `Bounds2D` (how far it may go from the middle) |
| `src/physics/physics3/` | 3D: `Velocity3D`, `Acceleration3D`, `Gravity3D`, `Omega3D` (spin), `Alpha3D`, `Rolling3D`, `InitializePhysics3D` |
| `src/physics/physics3/collisions3/` | how a hit answers: a box in a world of cells (`physics3_box`), a capsule moved on heights, bounce and grip settings, drawing what was hit |
| `src/colliders/` | what a body is to a collision and what touches what, see [colliders.md](colliders.md) |
| `src/terrains/tiles/` | 2D bodies on solid tiles, see Tiles |
| `src/terrains/poly/collisions/` | capsules and loose boxes on smooth terrain, see [colliders.md](colliders.md) Heights |
| `src/terrains/voxel/collisions/` | turned boxes on voxel terrain: gathers the ground, runs the box's steps, its parts, feet and the ground's grip, see Terrain collision |
| `src/maths/` | vectors, quaternions (tested in `src/maths/tst`) |

## The one idea: exact steps

Every frame solves the motion **exactly** for a force held over the frame and a linear drag:

```
dv/dt = a - k v        a: forces (gravity, a controller's push), k: drag (friction), 0 for none
```

So the answer doesn't depend on the frame rate. At 10, 30, 60 or 144fps:

| | Result |
|---|---|
| A fall from rest | `v = g t`, `p = g t² / 2` |
| A jump at `v` | peaks `v² / 2g` up |
| Pushed by `F` with drag `k` | tops out at `F / k` |
| Sliding to a stop from `v0` | goes `v0 / k`, slowing as `v0 e^(-k t)` |
| Falling with air drag | heads for terminal velocity `g / k` |
| Spin with `Frictioned` | slows as `w0 e^(-2 t)` (`omega_dissipation3`) |

Plain Euler (`v += a dt; p += v dt`) gets all of these a little wrong, differently at each frame rate:
a fall off by `g t dt / 2`, a slide by `v0 dt`, and drag overshoots past `k dt > 1`.

The step is `physics_step` in `src/physics/fun/_.c`, as coefficients for a frame's `k` and `dt`:

```
v' = v keep + a g          keep = e^(-k dt)
moved = v g + a h          g = (1 - keep) / k,  h = (dt - g) / k
```

They're the same for every axis and every body with that drag, so systems work them out once, not per body.
With `k = 0` they're `keep = 1, g = dt, h = dt² / 2`: constant acceleration.

Spin uses the same step for `Omega3D` / `Alpha3D` / angular drag, turning by the step's rotation vector.
That's exact when `Alpha3D` is along `Omega3D` (or zero), and very close otherwise.

## Tiles

`src/terrains/tiles/`: 2D bodies on a world of tiles (`Chunk2Parent`). `set_tile_body` gives a body its box (`Size2`), its
place and its terrain; `tile_collision_system` then sweeps each frame's move from `LastPosition2` ([colliders](colliders.md),
Cells) and `physics2_land` answers it. A block is solid by its `BlockCollider`: seen from above the
ground walked on is `zox_block_air`. It sets `Grounded`, so the jump states (`characters/jump`) work as in 3D:
`set_character2_jumper` adds gravity and a jump, `jump2_force_system` kicks it to `zox_jump_tiles2` tiles high.
Tests: `tile_collision` (10, 30 and 60fps).

## The rule: add forces, never set velocity

Systems **add** to `Acceleration3D` (and `Alpha3D` for spin), they never set or change `Velocity3D`, `Omega3D` or a
body's `Rotation3D` themselves. Forces sum, so any number of systems push one body in a frame and physics steps the
total once: a walk, gravity, a knockback and the wind all land. A system that sets a velocity throws the others'
pushes away, and two that change it in place race (below).

- Wanted motion goes through the move: `MoveDirection`, `FaceDirection` (characters3), it pushes and turns.
- Exceptions: physics' own steps (`zoxp_physics`), collision response (the bounce and the contacts' spin, `physics3_box_settle`; the capsule's
  slide, `physics3_move_capsule`), a body taken out of physics (`InitializePhysics3D`'s spawn hold, laid on a bed), the first
  person mouse look (turns `Rotation3D` at once, as aiming wants).
- Kicks: `physics3_kick(world, e, dv)` (knockback, the pounce's leap). Still to move over: XR's body turning after
  the head (`xr_body_turn_by`).

## A frame

Everything is in `zoxp_physics`, in this order:

1. **Forces** go into `Acceleration3D`: gravity (`gravity3_system`), plus anything added before
   `zoxp_physics` (controllers and AI in `zoxp_update`).
2. **Spawn hold**: `InitializePhysics3D` clears velocity and forces for a body's first 8 frames.
3. **Linear step**: velocity and position, friction included, then `Acceleration3D` is cleared.
4. **Spin**: `Rolling3D` sets the spin, `Balanced` adds its righting torque (`balance3_system`), then a spin step
   turns `Rotation3D` and clears `Alpha3D`.
5. `Position3DBounds` clamps.
6. **Terrain collision** (`src/terrains/voxel/collisions`, a later module, so it runs after).

2D is the same without the spawn hold or collision.

**Each body moves in exactly one linear system and one spin system**, picked by its components:

| Body has | Linear step in | Spin step in |
|---|---|---|
| `Velocity3D` only | `velocity3_system` (`p += v dt`) | |
| `Acceleration3D` | `acceleration3_system` | |
| `Acceleration3D`, `Frictioned`, `Grounded` | `friction3_system` (drag: ground 6, air 1) | |
| `Frictioned` without `Grounded` | `acceleration3_loose_system` (no drag) | |
| `Omega3D` only | | `omega3_system` (`omega3_damped_system` if `Frictioned`) |
| `Omega3D` and `Alpha3D` | | `spin3_system` (`spin3_damped_system` if `Frictioned`) |

## Making things move

- **Push** (walk, swim, wind): add to `Acceleration3D` each frame you want it pushed. It's cleared every frame.
- **Kick** (jump, knockback, an explosion, a leap): one frame's push, `Acceleration3D += dv / g` (the frame's step,
  `character3_step`) changes its velocity by `dv` exactly: `v' = v keep + a g`.
- **Turn**: a torque, `Alpha3D` (`character3_turn`, `rotate_towards_system`), or say where it wants to face.
- **Characters walking**: don't push them yourself, say where they want to go: `MoveDirection` (and `FaceDirection`,
  `Running`), the move (`character3_move_system`, controllers3/sys/move.c) pushes each axis to land on its top speed
  with its drag counted, the same at any frame rate, and turns it by a torque (doc/plans/movement.md).
- **Gravity**: give it a `Gravity3D` (`zox_default_gravity`), any direction. The `DisableGravity` tag turns it off
  (its direction still says which way is up, for rolling and the ground).
- **Friction**: the `Frictioned` tag plus a `Grounded` component. Drag is `ground_friction3` when
  grounded, `air_friction3` in the air. `Frictioned` also slows spin.
- **Spin**: `Omega3D` is angular velocity, `Alpha3D` angular acceleration, both **in the body's frame**
  (`rotation = rotation * delta`). For a world space spin, i.e. a hit from the side, use
  `physics3_add_alpha_world(rotation, &alpha, world_alpha)`, or `physics3_world_to_body` / `physics3_body_to_world`.
- **Contacts**: a body collides as its box turned (an oriented box): pushed out along the separating axis of least
  overlap, its touching corners stop moving into the surface by impulses that also turn it (`Omega3D`), so bodies
  tip and settle on their faces (tst terrain_tipping).
- **Balance**: the `Balanced` tag (characters) holds a body upright on its gravity by a capped torque, so a knock
  tips it and it rights itself. Contacts hardly turn its heading, on the ground or in the air (`physics3_feet_grip`),
  its steering does.
- **Rolling**: the `Rolling3D` tag (with `Grounded`, `Bounds3D`, `Omega3D`). While grounded it spins
  `up × v / radius`, so the point touching the ground stays still. Up is against its `Gravity3D` (`physics3_up`,
  +y without one), the radius its half extent along up (`physics3_half_along`).
- **2D spin**: `Torque2D` is the angular **velocity** (it's named before `Alpha2D` existed), `Alpha2D` the
  acceleration. `Rotation2` stays within (-2π, 2π) spinning either way.
- **2D facing** (`controller2_move_system`): from above a character turns to where it walks by an `Alpha2D`. With a
  `Gravity2D` (a platformer's) it stays upright and its picture flips, `FlipX`: draw it facing right.

## Loose bodies

`src/physics/physics3/loose3`: a crate, anything pushed, stacked, held or dragged. `Loose3D` on a body with a `Mass`,
`Bounds3D` and the usual motion; whoever stands (`Balanced`) pushes it and is pushed back by it.

- Who is near whom is looked for across threads, each loose one its own list (`loose_near_system`, `LooseNear3D`).
- One system works out every contact and hold of those pairs together, once a frame, on one worker (`loose3_system`, `zoxp_contacts`),
  and hands the answer over as forces: nothing sets a speed or a place. It has a barrier before it, for it reads every push of
  the frame, and one after, for the bodies step on other workers. A hand or a hit is answered the frame it pushes.
- A contact counts before it touches (its gap goes into it), else a body at a run was inside a crate for a frame.
- It passes over them, in turns from either end, till nothing changes by a millimetre a second, 40 times at most. One
  order each time crept a stack sideways.
- One lying still, not stirred by a body or a hold, rests (`loose_lie`).
- `Grips3D` on a standing body: each a damped spring from a point on a loose one to a place, no stronger than it's told. What
  it pulls with pulls the body back. Pulling its hardest at what doesn't come, its legs are held too (`stopped`).
- The ground's friction holds a crate by its weight: heavy enough, a body can't shift it.
- `loose_body_add` makes any entity one. On smooth land its box's corners rest on the ground and dry friction holds it on a slope
  (`poly_box_collision_system`); `GroundNormal` tells the step above which way that slope faces (tst `poly_boxes`).
- Its cost: 0.5 microseconds a frame with none, 52 lying still, 545 pushed (release, 2026-12-26, `perf_loose`).

## Terrain collision

`terrain_collision_system` (`src/terrains/voxel/collisions/sys/intersect2.c`), for boxes (`Bounds3D`, half extents,
turned by `Rotation3D`) linked to a terrain (`TerrainLink`), not `NoClip`:

The system copies a body into a `physics3_box`, gathers the ground round it, and writes it back once. Colliders finds each
contact ([colliders.md](colliders.md) Cells) and physics3 answers (`src/physics/physics3/collisions3/fun`):
`physics3_box_move` is steps 1 and 2 and the doors, then its parts push it (`physics3_box_push`), and
`physics3_box_settle` is steps 3 to 5 and the contacts' spin. Its steps:

1. **Sweep** (fast movers only): a move over `physics3_step_scale` of the smallest of half a block and the box's half
   extent is redone from where the body started, one axis at a time, up first, so a fall lands before it slides.
2. **Push-out**: out of the deepest contact along its way out, up to 4 times, then out of moving solids (doors).
3. **Last line of defence**: if the centre is still in a solid block, walk it back the way it came (or up).
4. **Bounce**: velocity into a face is flipped and scaled by `bounce_lost_force` (x and z keep 32%, y 0). A body with a
   `Bounce` (a coin's 0.35) keeps that much of a landing faster than 0.6 m/s, so it hops and then settles.
5. **Grounded**: `ground_state_grounded` on a top face, then `ground_state_leaving` for a frame, then `ground_state_air`.

**Up is against the body's `Gravity3D`**, any direction, snapped to the nearest axis (`physics3_up_axis`, its
biggest part for gravity off any axis, +y without gravity): a top face, the sweep's first axis, the bounce that
stops a landing (`bounce_lost_force.y` along up, `.x` along the others) and the way out when stuck all follow it.
The tests run turned (`terrain_collisions_up`, `_x`, `_z`, `terrain_ledges_x`): the same terrain and bodies with
gravity +y, +x and -z, checked in the turned frame.

**Ledges and gaps** (`physics3_unblock`): a body moving into a block, pushed back off it sideways, is instead

- lifted onto it, when the block's top is within `physics3_step_up` (half a block) over its feet, and only with
  gravity: landing on a step while pressed against a wall over it (a house's door a block up: a body 1.969 blocks
  tall has 0.03 blocks of room, it used to be sent back off the step every time, `tst step_gap`)
- slid sideways into a gap, up to `physics3_slide` (a quarter block): a body 0.81 blocks wide used to get into a
  gap a block wide only within 0.15 blocks of its middle
- or both, whichever is the smallest move that leaves the box clear. A full block in front still stops it (a lift
  of a whole block is past the limit), and a gap narrower than the box stays shut. Colliders keep their size.

The sweep does the same when a sideways axis is blocked, with the rest of its move (up to a safe step) past it.

**Parts** (`collision_parts`): a body with a skeleton collides as its parts too. Each bone's box (round its
`BoneCentre`, `BoneSize` half sizes, as last placed, carried by the body's move) is pushed out of blocks, and what
sticks out of the body's box (a head ahead of it) pushes the body out sideways; floors and ceilings stay the body
box's. The head's box reaches `collision_part_eyes` past its face, so a view never sees into a block. Limbs a driver
holds (`IKHeld`: XR hands on their controllers) go where they're held. Worn gear's bones (`WornBone`: a hat, a guard,
from an `EquipSlot`) are drawn, not collided; clothes have no bones. A swung door's box is round its panel
(`ColliderOffset`, off its vox's middle); open, it has none (`CollisionDisabled`, doors/sys/swing.c).
A part whose middle is under the top of a step over the feet goes into stairs (`collider_cell_step`): a leg reaching the next
stair pushed the body back off it before its box got there to be lifted, at 28 and 30fps it stuck there (tst body_stairs).

**Squeezing**: a body pressed from two sides (a door frame's edges on its sides, or on its front faces with its
corner wedged between them, `physics3_squeezed`) is turned about its up, the
least way up to 45 degrees, to fit where it's going (`physics3_turn_fit`): a body turned too wide for a doorway gets
through shoulders first, and its facing (a torque, or XR's head) turns it back after (tst doorway_turned, doorway_wedged).
It turns 1.5 radians a second at most, all at once it flicked the view. A push out keeps its last contact for the floor, so two
walls facing each other don't take them all and leave it off the ground (tst tight_gap).

**Stairs by the feet**: the collider still steps a whole block up (`physics3_unblock`), but its skeleton (drawn, an
XR view on its head) is held where it was and eases up after it (`collision_step_ease`, `LocalPosition3D` on the
skeleton). Each planted foot (`PlantFeet`) gets the ground under it over the body's feet (`FootLift` on its thigh,
`collision_feet`), and `feet.c` stands it there: a foot stays on the step below as the body rises (tst body_stairs).

**Limp** (dead, playing dead): `Limp` on the skeleton turns its muscles off (bones/sys/bodies.c `bone_limp_step`):
a limb's bones sag to hang under their joints, within their limits, and an end under the ground (the body box's
bottom) is turned up out of it, its parent asked to help (`Alpha3D` as a lift request). Spins are set each frame, not
carried, so a body settles and never swings. A death (`Dead` added, bones/eve/bodies.c) makes it limp and tips it
back to fall by its physics, no animation; it lies `death_body_time` (2 minutes) before it's removed (tst body_death).
In XR the view leaves a downed body as its ghost: the room's walk carries it, up to `xr_ghost_leash` (2m, scaled)
away, never turned; up again it's back in the body (xr/fun/body.c `xr_ghost_off`, tst xr_play_dead). Meanwhile the
realm's ghost kind (doc/modules/characters.md Ghosts) is spawned there as the ghost's body (`xr_ghost_body_system`,
zoxp_spawn), its neck on the view's.

**Bodies by distance** (doc/design/physics.md Bodies): a body in a chunk nearer than `simulation_distance` (chunks,
the World tab's Sim Distance, 2) is `SimulationNear` (bones/sys/simulation.c: as it moves chunks, as its chunk's
distance changes, as the setting does); observers make its bones bodies (`Jointed`, `Omega3D`, `Alpha3D`, `Mass`) and
back. A bone body is in joint space: its `LocalRotation3D` its turn on its parent, its spin its joint's in its own
frame, so the hierarchy keeps it on its pivot and a joint never comes apart; the spin systems leave it.
`bone_bodies_system` (`zoxp_bodies`, after every pose writer, before the hierarchy) reads the pose the animation wrote
as its target. Its `Mass` is its part's voxels as water (the body's `BoneNode`), the skeleton's their sum; its inertia
is its box's (`physics3_box_inertia`), not stored. **Pose matching** (`bone_body_step`): a part's spin turns it toward
its pose (what the animation wrote, `bone_pose_rate` of the gap a second), its change capped by its muscles
(`bone_muscle`, radians a second squared); it's integrated there (`physics3_turn`), within its joint's limits. A reach
(ik, a held head) or a tracked body (XR's, a first person player's: its camera rides its head) is joined to its pose.
Turning to its pose it slows down at once, never past it (tst bone_pose). Contacts turning parts (shoulders first in a door
frame) come next.

**Joints** come from generation (parts/sys/bones.c `part_joints`, by the part's slot): a hinge (`JointHinge`: elbows,
knees, ankles, fingers) turns about `JointAxis` (x, the walk's bends) within `JointLimits`, a little off it up to
`JointCone`; a ball (`JointBall`: the neck, waist, collarbones, shoulders, wrists, hips) twists about its line
within `JointLimits` and swings off it up to `JointCone`. `joint_limit` (physics3/fun) splits a turn into its twist
and swing and clamps both; a near body's pose is kept within them, the clamp's turn back its joint's impulse.

**Where it started is worked back from the velocity, no stored position.** That keeps teleports safe:
nothing ever sweeps from an old position to a new one. With drag, an exact step moves `v_end * g / keep`,
not `v_end * dt`, so the collision corrects for that (exact under drag alone). Forces leave it off by at most
`|a| dt² / 2` (5cm at 10fps, 1.4mm at 60fps), well within the push-out's reach.

## Gravity fields (terrain/gravity)

A terrain chunk has a `GravityOctree` beside its voxels, as its `LightOctree`: where gravity pulls, a byte a voxel.
0 is the realm's own (`zox_default_gravity`, down), else a direction, `1 + axis * 2 + (1 along +axis)`
(`gravity_pull`).

- **A gravity cube** (`BlockGravity`, gam/zoxel/blocks/ins/gravity_cube.c) switched on pulls a sphere of `gravity_radius` (4)
  blocks round it, to voxel centres, its way: any of 6, the way its placer looked when it was placed (`BlockPointed`,
  `block_pointing`, its block data holds the field's value: 1 -x, 2 +x, 3 -y, 4 +y, 5 -z, 6 +z; none pulls up). On is its chunk's `ActiveOctree`, as an open door's: a right click toggles it (`block_use`, `block_toggle`), and it's saved with its chunk. Where spheres
  overlap the nearest cube's way wins.
- **Worked out from the cubes**, not stored: `gravity_rebuild` gathers the cubes switched on in a chunk and the 26
  round it (a sphere reaches one chunk at most) and flips each voxel in their spheres. Full detail chunks only.
- **When**: an observer on `VoxelNodeDirty` (a chunk generated, loaded or edited: a cube dug out while on, in its
  queue's old data, rebuilds the chunks it reached) and a toggle (`gravity_dirty_around`) add `GravityDirty`, a non
  fragmenting event; its observer rebuilds the chunk on the main thread, between systems.
- **Bodies**: one with the `TerrainGravity` tag (characters) takes its `Gravity3D` from the field at its centre every
  frame (`terrain_gravity_system`, zoxp_update), so a cube toggled under it flips it without it moving. A body
  without the tag keeps its own (particles, the physics tests').
- A jump pushes against its gravity (`jump_force_system`, `physics3_up`, before the physics so it lands the same frame), a swim stroke too.
- **Standing on it**: `gravity_upright_system` turns a `TerrainGravity` body's up toward its gravity's, the shortest
  arc at 9 radians a second (a flip in a third of a second), right over it rolls about its forward so it faces the
  way it did; not while `DisableMovement` (laid on a bed). The first person camera rides its head, so it turns too.
- **Moving on it**: the player turns about its own up (`player3_rotate_system`, its `Rotation3D` alone: characters have no `Euler`), walks
  flat against its up (`physics3_flatten`, character3_move_system), auto jumps over blocks along its up
  (`physics3_up_block`), swims up its up, and its lower body (`InsideBlock`, water) is down its up.
- **Debug**: the gizmos' Gravity button draws every node that doesn't pull down, coloured by direction, in the
  camera's chunk and a chunk round it (as the lights' button, which reaches as far now).
- tst gravity_cube: a sphere exactly, across a chunk's side, overlaps, dug out, a body flipped and rising.

## Gotchas

- **Two systems writing one body's component in place in the same op race.** Workers don't wait between systems,
  only at merges (doc/engine/thread_safety.md): `+=` from two systems on one body loses one. Push a body from the
  system that owns its forces (the move, by its `MoveDirection`), or from a phase after a barrier.
- **`zox_delta_time` is a frame stale.** `iterate_time_system` runs at `zoxp_end`, so frame N's physics uses
  the time frame N-1 took. Read after a frame, `zox_delta_time` is the *next* frame's dt.
- **Never use flecs' `it->delta_time` for physics.** It isn't clamped to `max_zox_delta_time` (0.1s) on a lag
  spike or overridden, so it isn't what moved the bodies. The terrain sweep used it once, and reconstructed
  the wrong start.
- **Physics skips frames over `zox_physics_max_delta_time` (0.2s)**, but `max_zox_delta_time` already clamps
  dt to 0.1s, so it only happens with a `zox_delta_time_override` (see `src/debug/fun/physics/big_frame.c`).
- **Forces added during `zoxp_physics` by a later module land next frame**, i.e. `swim_system`. Add forces
  before `zoxp_physics` (`zoxp_update`) to have them this frame. One worked out by its frame's length has to be: the
  jump's push was given over the next frame's, and a hitch there multiplied it (tst jump_uneven).
- **`DisableMovement` is shared read state, not one system's flag.** Use the ownership helpers in
  [howto/physics.md](../howto/physics.md); `movement_locks` covers interleaved owners.
- **Adding or removing `Acceleration3D`, `Alpha3D`, `Frictioned` or `Grounded` changes which system moves a
  body** (see the table). If you write a new movement system, exclude the others' bodies (`[none] !...`)
  or bodies move twice.
- **Friction needs a `Grounded` component**, `Frictioned` alone gives no drag (only spin damping).
- **Drag in floats**: with a tiny `k`, `a / k` is huge and `(v - a/k) e^(-k dt) + a/k` cancels away gravity
  completely. `physics_step_new` uses a series for small `k dt`. Keep the coefficient form.
- **`Position3DBounds` all zero means off.** When on, the whole box stays inside (`Bounds3D` counts).
- **`float4_inverse` is the conjugate**, only the inverse for a unit quaternion. `quaternion_inverse` is
  the true inverse at any length (it used to just normalize).
- **`InitializePhysics3D` holds a new body still for `physics_disable_frames` (8)** frames, while it settles
  into the terrain.
- **`bounce_lost_force.y` is 0**: landing kills vertical speed, nothing bounces up off the floor.

## Tests

`bash bsh/tst.sh <name>`, see [tests.md](../engine/tests.md).

| Test | Checks |
|---|---|
| `physics_steps` | the step alone: one big step = many small steps, closed forms, no overshoot, float precision |
| `physics2_motion` `physics2_rotation` | 2D: drift, push, throw, friction, top speed, bounds, spin both ways, spin up |
| `physics3_motion` | 3D: fall, push, slide, top speed, terminal velocity, spawn hold, `DisableGravity`, bounds |
| `physics3_rotation` | spin, tilted spin, spin up, damped spin, unit length, tiny spin, rolling without slipping |
| `physics3_gravity` | falling and terminal velocity with gravity along each axis both ways and off any axis |
| `physics3_rolling_gravity` | rolling on walls and ceilings: up from gravity, the radius along it, no slip |
| `loose_bodies` `loose_grips` (manual) | loose boxes dropped, stacked, pushed by a body and too heavy to be; held, dragged, let go moving |
| `terrain_collisions` | landing, 60 and 400 m/s falls, walls at 80-90 m/s, a ceiling at 40 m/s, seams, walking off an edge, buried spawns, jump height, a step a block tall stays a wall, sliding along a wall, a hole narrower than the body stays shut, one wider lets it through (`_up` `_x` `_z`: gravity turned) |
| `terrain_ledges` | a body as big as a character (pushed as the controls push, jumping as a character) gets up a step into a gap 2 blocks tall, in its middle and off it, and into a flat gap off its middle (`_x`: gravity turned) |
| `*_10fps` `*_30fps` | the same at another frame rate, 10fps is the biggest dt the engine allows |
| `physics2_perf` `physics3_perf` | cpu time in the physics systems for 50,000 bodies |
| `terrain_recording` | a fixed script of bodies, each step written down, compared bit for bit with an earlier recording (`zox_tst_before=<file>`), for a change to the collision code that must keep its results |
| `perf_shapes` `perf_poly_shapes` | ns a shape test: boxes, spheres, a ray to a box, a capsule to triangles |
| `perf_voxel_queries` `perf_tile_queries` `perf_voxel_rays` `perf_camera_rays` | ns a question asked of chunks, ns a ray |
| `perf_voxel_bodies` `perf_tile_bodies` `perf_poly_bodies` `perf_voxel_doors` `perf_sphere_pairs` `perf_locomotion` | thousands of bodies: ns a body a frame on each ground, ns a pair, bytes a body; what walking costs one (bones.md); run with `--release` |
| `maths_vectors` `maths_quaternions` | vector and quaternion identities over 1000 random samples |

How the physics tests work (`src/physics/tst/common.c`):

- They run at a **fixed dt** (`zox_delta_time_override`). `zox_tst_clock_prepare` waits a frame for it to
  take hold before spawning (it's set at `zoxp_end`), `zox_tst_clock_tick` counts each frame.
- Each body is checked twice: against a **frame by frame model** of the systems (catches a system missing,
  running twice, or out of order) and against the **analytic answer** (catches a model wrong the same way
  as the code). With exact steps the analytic checks are tight, to float precision, at every frame rate.
- `terrain_collisions` builds its own tiny terrain (a realm, a block, two chunks), no streaming.
- Each of these was checked by putting a bug back and watching it fail: the old 2D angle wrap,
  the old bounds, no sweep (bodies fell through the floor), the old `quaternion_inverse`.

**Performance**: set `zox_physics_profiling = 1` and read `zox_physics_profile_ns` / `zox_physics_profile_bodies`:
cpu time inside the physics systems, summed over threads, timed per table (never per body). Frame times are
useless for this under `--autostart`, terrain streaming swings them by ±20ms. In the `-O0` debug build on the
khadas board: about 150ns a 2D body a frame, 470ns a 3D body (2026-11-12).

## Not done yet

- Rolling is exact at constant speed. A rolling body slowing under friction slips a little within a frame.
- Spin about a changing axis (alpha not along omega) is very close, not exact.
- Bodies against each other: loose ones answer each other and whoever stands ([Loose bodies](#loose-bodies)), characters
  don't each other: only sphere overlap events (colliders, O(n²)).
- Npcs' turning toward a target (ai rotate_towards) and the third person camera's offset still take up as +y.
- Tumbling: collisions never make spin, so a cube can't tip, rock or roll over its edges (in doc/todo/next.md, Physics).
