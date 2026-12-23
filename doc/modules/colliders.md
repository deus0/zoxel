# Colliders

What a body is to a collision, and what touches what. Colliders finds, [physics](physics.md) answers: it moves nothing,
and knows no chunks, blocks or terrains. It uses core, maths, collections and transforms only.

| Where | What |
|---|---|
| `src/colliders/` | what any collider has: `NoClip` (meets nothing), `CollisionDisabled` (a door swung open), `DynamicCollider` (a moving solid, a door), `ColliderOffset` (its box's middle off its place) |
| `src/colliders/colliders2/chunks2/` | 2D: a world of cells in quadtrees (`collider_grid2`) and a box swept through it, see Cells |
| `src/colliders/colliders3/` | 3D: `SphereCollider`, `SphereRadius` and `OverlapEvent`; `Capsule`, a body's child by `ColliderLink` (`spawn_capsule_collider`); `Collision`, `CollisionDistance` |

A body's box is its `Bounds3D` (transforms), grown from its model by bones (`grow_bounds3`, src/bones/sys/bounds.c). The
box tests, turned and not, are maths' (`src/maths/bounds`).

## Who finds what
| Body | On | Where |
|---|---|---|
| a sphere | spheres | `sphere_collide_system`, tells both (`OverlapEvent`), pushes nothing apart |
| a box, turned | blocks, doors | `src/terrains/voxel/collisions`, contacts and answer in one |
| a capsule | smooth terrain | `src/terrains/poly/collisions`, the same |
| a box, not turned | tiles | `src/colliders/colliders2/chunks2`; `src/terrains/tiles` gathers the ground and physics2 answers |

The voxel and smooth grounds may follow, see [plans/colliders.md](../plans/colliders.md).

## Cells
A world of cells as a shape: `collider_grid2` is a list of quadtrees and where each is, a cell's size, and 256 bytes
that say which values are solid. It doesn't know whose trees they are.

1. **Its owner gathers it**, on the stack, once a run of a system for each world: `tile_ground` (`src/terrains/tiles/fun`)
   lists its chunks' trees and fills the table from its blocks. 226ns for 4 chunks and 1370ns for 64, and nothing to keep up to date.
2. **Colliders asks it**: `collider_grid2_sweep` takes a box from one place to another, x then y, as far as the first
   solid cell, and says which axes were stopped; `collider_grid2_stands` if a solid cell is right under its feet.
   Where there's no tree it's air.
3. **Physics answers**: `physics2_land` takes away the speed into what was hit and sets `Grounded`.

## Tests
`collider_grid2` sweeps a box over trees made by hand: their seam, a wall, a floor, past the last tree. `perf_sphere_pairs`
gives ns a pair of 256 and 1024 spheres. The grounds' tests are with their terrains, listed in [physics.md](physics.md).
