# Colliders: one module for shapes, contacts and queries
Approved 2026-12-24 and built, all but the octrees' lock (Open questions). How it works is in
[modules/colliders.md](../modules/colliders.md).

Collision code was in five places. The plan gives it one owner, `src/colliders`, that knows shapes and trees of
cells and nothing of chunks, blocks or terrains. Each step lands only if it is no slower, and the voxel step only if its
results are the same bit for bit.

## Where it was, before step 1
| Files | Lines | What it is | Goes to |
|---|---|---|---|
| maths/bounds (aabb, obb) | 198 | maths: box, turned box, ray to box | stays |
| physics/com | 34 | components: `CollisionDisabled` `DynamicCollider` `ColliderOffset` `NoClip` are colliders', the rest bodies' | those 4 to colliders |
| physics3/collisions3/com, fun/_.c | 32 | components, `spawn_capsule_collider` | colliders3 |
| physics3/collisions3/sys/spheres.c | 58 | sphere pairs: query and event | colliders3 |
| physics3/collisions3/sys/bounds.c | 76 | a body's box from its vox: neither, and why physics uses chunks | bones (uses both already) |
| physics3/collisions3/fun/systems.c | 28 | block colliders and sounds of 8 voxels, why physics uses blocks | terrains/voxel/collisions, its only user |
| physics3/collisions3/dat, sys/friction.c, sys/response.c | 117 | response | stays |
| physics3/collisions3 debug lines | 132 | drawing | stays (needs geometry) |
| terrains/tiles/sys/collision.c | 130 | tile lookup, sweep, response in one | split 3 ways (step 2) |
| terrains/poly/collisions/fun | 148 | shape: capsule, segment and triangle, a height field | colliders3 (step 3) |
| terrains/poly/collisions/sys | 121 | moves a capsule in steps, response | split (step 3) |
| terrains/voxel/collisions/sys/intersect2.c | 1095 | voxel lookup, contacts, sweep, step up, slide, squeeze, parts, feet, doors, response | split (step 4) |
| terrains/voxel/collisions: inside.c, eve | 215 | which block a body is in, its sounds and splashes | stays |
| terrains/voxel/collisions: debug.c, unstuck.c | 312 | drawing, an unused way out | stays |
| terrains/voxel/collisions: detect*, intersect.c | 1342 | earlier code nothing uses | untouched |
| vrays, raycasts | 1505 | aiming (what a ray means), a camera's ray | stays, its walk down a tree is a later step |

## What it becomes
```
src/colliders            the components every collider has
  colliders2             boxes, a sweep of one
    chunks2              a quadtree of cells as a shape
  colliders3             box, sphere, capsule, triangle, height field (smooth terrain)
    chunks3              an octree of cells as a shape
```
- **Colliders** finds: shapes, contacts, sweeps. It changes no position and no speed.
- **Physics** answers: slide, bounce, spin, friction, `Grounded`.
- **Terrains** joins them: it knows which trees are under a body, so its three thin systems stay where they are, in the
  same order in `zoxp_physics`. Parts and feet stay there too, they need bones.

### The tree shape
```c
typedef struct {
    const void* root;       // an octree's (collections), NULL where there's none
    const void* actives;    // a second one of the same cells, what's on in it, NULL when nothing is
    byte depth;             // 1 << depth cells a side, each over several of the grid's when it's coarser
} collider_tree3;

typedef struct {
    const collider_tree3* trees;    // along x, then y, then z
    int3 from, size;                // the block of them it holds, counted in trees
    const byte* cells;              // 256, what a cell is by its value (collider_cell_*)
    float scale;                    // a cell's size
    byte depth;                     // 1 << depth cells a side of a tree
    byte stride, type_offset, active_stride;    // its trees' nodes (collections)
    byte missed;                    // it was asked for a cell it doesn't hold
} collider_grid3;
```
Both are built. The 2D one (`collider_grid2`) is a list of quadtrees and their places, and the 256 bytes inside it.

**The hand over** is one function in each owner, which fills an array on its caller's stack: no loop between modules, no
table to keep by hand, no call through a pointer. Two ways, by how many trees there are:
- **Tiles (built): every tree of the terrain, once a system run.** 226ns for 4 chunks, 1370ns for 64 (three searches for
  one), and a body then reads any of them for 5 to 22ns. Worlds of thousands of chunks would want the other way.
- **Voxels (built): the trees under a body's box, one cell wider, once a body.** There are thousands of chunks, and `ChunkLinks`
  finds one in 73ns. A body that asks past them (pushed far, a long limb) starts over with more.

**1. How solid reaches it (decided 2026-12-24).** A cell's value is looked up in 256 bytes of flags, made on the stack
once a system run for each terrain, never kept: about 1000ns for 64 blocks. For voxels: `solid`, `open` (solid unless
the second tree has it on), `step` (a body may be lifted a whole cell onto it). Doors, stairs and water stay blocks'
words. Reading the block's entity for each voxel, as today, is 104ns a character and 330ns over 4 blocks, against 86 and
255 by the table.

**2. Seams.** The buried face rule asks for a block's neighbour, which may be in the next tree. The trees handed over reach
a cell past the box, so the neighbour is there, or the grid says it was missed; a missing tree is air, as a missing chunk is today.

**3. Whole nodes.** A walk down the tree that leaves out nodes of air and nodes past the box, against the table read cell by cell:

| Box | Cell by cell | Walk |
|---|---|---|
| a character in the middle of a block (3 cells) | 86ns | 187ns |
| a character over 4 blocks (12 cells) | 255ns | 246ns |
| 2.5m a side (150 cells) | 2240ns | 450ns |

So a character gains nothing and a large box 5 times. Recommended: cell by cell in this work, the walk for ranges over 12
cells after it. A walk also meets blocks in another order, and the first of two equally deep contacts wins, so it has to
settle ties by the block's place to give the same result.

**4. Who uses whom.**

| Module | Before | After |
|---|---|---|
| colliders | none | core, maths, collections, transforms |
| physics | core, maths, transforms, timing, geometry, blocks, chunks | core, maths, transforms, timing, geometry, colliders |
| blocks | 9 modules | the same |
| chunks | 15 modules | the same |
| characters, controllers, debug, pickups, terrains, vodes | physics and others | the same and colliders |

**Another way to cut it:** the shape takes a small block of cells copied out of the chunks, not trees. It would know even
less, but each body copies dozens of cells first and a large box hundreds. The trees are better. A third, colliders using
chunks directly, is the shortest code but puts it above blocks, textures and saves, and physics with it.

### Two passes, and more shapes later
1. **Box pass.** The body's box, stretched over the frame's move, gives what it might touch: blocks (the grid's range),
   doors and later other bodies.
2. **Exact pass.** Only those are tested by the body's own shape.

Between them passes a list on the stack: `{ entity or 0 for the ground, box }`. After them, contacts:
`{ normal, depth, point, entity }`, which is all physics needs. Voxel bodies do this today, as one function; here it
gets its two names.

- **Adding a shape** is one component, one function (the shape against a box) and one system over bodies with that
  component. Cells, trees and doors are all boxes, so that one function gives it all of them. No switch, and no pointer.
- **Two bodies of different shapes** would need a function a pair. One general function on each shape's furthest point in
  a direction covers all rounded and boxed ones. Later.
- **A tree on a moving thing** (a barrel, a door by its real voxels, a character's part): the same shape with a turn. The other body's
  box is turned into the tree's space, and the normals back. The shape takes a turn from the start only when something
  uses it. Later.
- **Bodies in pairs:** the owner hands over the bodies as it does the trees, from the chunks under the box
  (`ChunkEntities`, which rays read already), so each body meets only those in its chunks, once a pair. Later. Today every sphere is
  tested against every sphere, and every body against every door.

| In this work | Later, each its own yes |
|---|---|
| components, box, sphere, capsule, triangle, height field | bodies blocking bodies |
| quadtree and octree shapes, still and not turned | trees that turn: models by their real voxels |
| the bytes of solids | whole nodes left out, rays down the same tree |
| physics' response as functions of its own | capsules on voxels, a quicker test for boxes that aren't turned |

## Components
- Moved, the names kept: from physics `CollisionDisabled` `DynamicCollider` `ColliderOffset` `NoClip`; from collisions3
  `Capsule` `ColliderLink` `SphereCollider` `SphereRadius` `OverlapEvent` `Collision` `CollisionDistance` `BasicCollider`. 14 query
  terms name their module (`physics.NoClip`), none is in a save.
- New: none.
- Staying in physics: `Grounded` `GroundFriction` `Bounce` `Mass`, all of the move. `Bounds3D` stays in transforms.
- Nothing in core changes.

## Steps
Each lands alone, with the `perf_` tests run in turns before and after on one machine in release, and `terrain_recording` compared.
1. [x] `src/colliders`: the components, shapes and sphere pairs move, bounds.c goes to bones. Physics no longer uses chunks or blocks.
2. [x] Tiles: the quadtree shape and sweep, the response to physics2.
3. [x] Smooth terrain: capsule, triangle and height field shapes, the response to physics3.
4. [x] Voxels: the table first (colliders can't look a block up), the octree shape, then lookup, contacts, sweep and doors one at a
   time, compared after each; last the response to physics3. The order of blocks, axes and contacts is kept. Then the quicker box test.
   Not done: the octrees' lock.
5. [x] Docs: modules/colliders.md, physics.md shortened to the response, thread_safety.md.

## Results
Step 2, three batches a side in turns, 2026-12-24, the middle one of each, same machine and build as the baseline.

| ns a body (slowest frame) | Before | After |
|---|---|---|
| tiles, walking, 4 chunks | 247 (421) | 64 (94) |
| the same, 64 chunks | 1011 (1517) | 82 (121) |
| falling fast, 4 chunks | 1194 (1731) | 49 (79) |
| a tile read; the next chunk of 4; of 64 | 22; 86; 452 | 8; 8; 22 |

- Step 1 changed nothing past the noise: the machine was shared, so by the best of six batches a side: every crowd within
  5%, voxel bodies within 1.5%. Its recording is the same bit for bit.
- Step 2 gives the same results as the old code bit for bit, over 900,000 steps of random bodies in random tiles.
- One body alone in a world of 64 chunks pays the whole gathering, 1370ns a frame, where the old code read the blocks and
  searched for a chunk, about 550ns.

Step 3, the same way.

| ns a body (slowest frame) | Before | After |
|---|---|---|
| 2048 capsules on smooth terrain, still | 2975 (3753) | 2413 (2984) |
| walking | 2212 (2889) | 1801 (2257) |
| thrown at 90 m/s | 5013 (6449) | 4051 (5944) |

- The same results as the old code bit for bit, debug and release, over 600,000 steps of random capsules on 9 terrains (flat, 45
  degrees, cliffs, the island; on the sides, the corners, over and under) and 400,000 pushes of tilted ones. It has no recording.
- Its shapes are `static inline`, in the header: as functions of another module it was 15% slower, likely as the compiler no longer knew
  the capsule stands upright. Step 4's box tests need the same care.

Step 4's moves, the same way.

| ns a body (slowest frame) | Before | After |
|---|---|---|
| 4096 voxel bodies still | 5465 (6559) | 4627 (5786) |
| walking over steps | 5704 (7014) | 4651 (5521) |
| thrown at 40 m/s, swept | 6487 (7887) | 5158 (6169) |
| tumbling | 2922 (3638) | 2456 (3594) |
| 512 with 16 parts each | 8529 (12544) | 7257 (10940) |
| 1024 beside 64 doors | 9025 (11055) | 8151 (10269) |
| a block read; the next chunk | 22; 74 | 10; 10 |
| push out of one block; of four; a sweep of 1m | 950; 3933; 132 | 760; 3019; 89 |

- The same results as the old code bit for bit, debug and release, over 3.8 million steps of random bodies in 8 worlds: noise, stairs,
  walls with 12 swinging doors, water, nearly solid; chunks removed, added, rewritten and coarser under them; holes; any
  gravity; up to 400 m/s; frames of 0 to 250ms; skeletons and turned boxes. The recording is the same too.
- Not covered: chunks changed by another thread while a body reads them, and voxels past the realm's blocks (read past the
  list's end before, air now).

The quicker box test, the same way: a box's axes against the cells worked out once a query, 3 for a box not turned.

| ns a body (slowest frame) | Before | After |
|---|---|---|
| 4096 voxel bodies still | 4624 (5703) | 2700 (3307) |
| walking over steps | 4780 (5968) | 2699 (3230) |
| thrown at 40 m/s, swept | 5196 (6280) | 3161 (3797) |
| tumbling | 2400 (3059) | 1814 (2310) |
| 512 with 16 parts each | 7375 (9806) | 5272 (6406) |
| 1024 beside 64 doors | 8150 (10070) | 6571 (9461) |
| push out of one block; of four | 729; 3007 | 339; 767 |

- The same results bit for bit, over the same 3.8 million steps and the recording. 2 of those steps differ from the code before
  step 4, by the cap of 4096 chunks: bodies going hundreds of blocks in a frame.

## Baseline
Ryzen 9 7940HS, release, one thread, 36dd82ed8. An average of 10 to 20 runs, with the slowest run and, for crowds, the slowest frame.

| Crowds (a frame) | ns a body | slowest run | slowest frame | All of them |
|---|---|---|---|---|
| 4096 voxel bodies still | 5488 | 5660 | 6718 | 22.5ms |
| walking over steps | 5649 | 5805 | 6685 | 23.1ms |
| thrown at 40 m/s, swept | 6128 | 6276 | 7077 | 25.1ms |
| tumbling | 2827 | 3147 | 3425 | 11.6ms |
| 512 with 16 parts each | 8491 | 9611 | 12587 | 4.4ms |
| 1024 beside 64 doors, 65,536 pairs | 9552 | 10336 | 12431 | 9.8ms, 63ns a pair |
| 4096 tile bodies walking, 4 chunks | 287 | 317 | 550 | 1.2ms |
| the same, 64 chunks | 1136 | 1233 | 1932 | 4.7ms |
| falling fast, 4 chunks | 1329 | 1363 | 1897 | 5.4ms |
| 2048 capsules on smooth terrain, still | 3138 | 3385 | 4611 | 6.4ms |
| walking | 2225 | 2335 | 3153 | 4.6ms |
| thrown at 90 m/s | 5048 | 5415 | 6364 | 10.3ms |
| 1024 spheres, 1,047,552 pairs | 1.5 a pair | 1.6 | | 1.6ms |

| One question | ns | slowest run |
|---|---|---|
| box to block; the box turned; both turned; apart | 176; 216; 216; 23 | 196; 224; 224; 25 |
| capsule to triangle; to the ground under it | 139; 1099 | 143; 1212 |
| sphere to sphere; ray to box | 1.6; 31 | 2.2; 31 |
| is a block solid; in turns in two chunks | 24; 72 | 28; 75 |
| is a tile solid; in turns in two chunks of 4; of 64 | 22; 83; 448 | 25; 91; 493 |
| push out of one block; of four; a sweep of 1m | 957; 3991; 135 | 1170; 4516; 155 |
| voxel ray to the floor 2.3m off; through 28m of air | 396; 2782 | 413; 3431 |
| the same first ray with 64 bodies a chunk | 3819 | 5210 |
| a camera's ray | 196 | 199 |

| Memory | Bytes |
|---|---|
| a voxel body; a tile body; a capsule; a sphere; a door | 17; 17; 21; 13; 25 |
| scratch a body, on the stack: voxels; tiles | 276; 296 |

Between batches of the same code most averages moved up to 10%, tile crowds 18%, a block read 21%, the read of a terrain's
tiles 34%. So a step is compared over three batches each side, taken in turns, and a difference under that is not a finding.

- **The box test is most of the cost**, not reading chunks: pushing a body out of 4 blocks takes 3.9us, a test 0.2us, all 12 reads 0.3us.
- **Bodies against bodies:** only spheres (they tell, they don't push) and doors. No body blocks another.
- A body's collision scratch is on the stack, nothing on the heap.

**The recording:** `terrain_recording` steps 40 bodies in 9 scenes, 4 ways up, at 60 and 10fps, and writes 33,600 records.
`zox_tst_before=<file> bash bsh/tst.sh terrain_recording` compares with an earlier one and names the first difference.
Compare in the debug build only, and on one machine: an optimised build may round otherwise when a function moves.

## Risks
- Contacts are kept deepest first and the first of equals wins, so a changed loop order changes results. The recording shows it.
- `terrain_collision_system` reads octrees without their lock ([thread_safety.md](../engine/thread_safety.md) Known risks). The
  trees are gathered in one place (`voxel_ground_trees`), so one place to lock.
- A ray that leaves the loaded chunks hits the last one's blocks again (a floor in the air at its top), found here and not fixed
  (doc/todo/bugs.md). Rays down the shared tree must not copy it.
- The recording's worlds are 2 chunks that never change. Real play has loading chunks, so each voxel step is played too.

## Open questions
| Question | Recommended |
|---|---|
| How are the octrees made safe to read? Their lock, one reader at a time, is up to 3.5 times slower on 16 workers | readers sharing the lock, no cost measured: a core change, to be decided |
| `Collision` `CollisionDistance` `LastPosition3D` `LastUnstuck3`, 37 bytes a character, off the character prefab? | kept, 2026-12-24: each is still read, by `grow_bounds3` (`LastPosition3D`), `collision_debug_system` (off, `is_debug_collisions`) and `debug_label_collisions` (unused). None of it changes a collision |
| `OverlapEvent` is a function pointer a pair: keep it? | until bodies pair up, then an event tag |
