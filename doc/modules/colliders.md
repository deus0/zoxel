# Colliders

What a body is to a collision, and what touches what. Colliders finds, [physics](physics.md) answers: it moves nothing,
and knows no chunks, blocks or terrains. It uses core, maths, collections and transforms only.

| Where | What |
|---|---|
| `src/colliders/` | what any collider has: `NoClip` (meets nothing), `CollisionDisabled` (a door swung open), `DynamicCollider` (a moving solid, a door), `ColliderOffset` (its box's middle off its place), `ColliderHole` (a turned box a body goes through solid cells in, its alone: a [portal](portals.md)'s way through a wall) |
| `src/colliders/colliders2/chunks2/` | 2D: a world of cells in quadtrees (`collider_grid2`) and a box swept through it, see Cells |
| `src/colliders/colliders3/` | 3D: `SphereCollider`, `SphereRadius` and `OverlapEvent`; `Capsule`, a body's child by `ColliderLink` (`spawn_capsule_collider`); `Collision`, `CollisionDistance`; a capsule against a triangle and a grid of heights (`collider_heights3`), see Heights |
| `src/colliders/colliders3/chunks3/` | 3D: a world of cells in octrees (`collider_grid3`), a turned box's contacts with it and a box swept through it, see Cells |

A body's box is its `Bounds3D` (transforms), grown from its model by bones (`grow_bounds3`, src/bones/sys/bounds.c). The
box tests, turned and not, are maths' (`src/maths/bounds`).

## Who finds what
| Body | On | Where |
|---|---|---|
| a sphere | spheres | `sphere_collide_system`, tells both (`OverlapEvent`), pushes nothing apart |
| a box, turned (`Loose3D`) | other loose ones, whoever stands | `src/physics/physics3/loose3`, its touching corners by maths' `obb_touching` ([physics](physics.md#loose-bodies)) |
| a box, turned | blocks, doors | `src/colliders/colliders3/chunks3`, a door by `collider_moving_box`; `src/terrains/voxel/collisions` gathers the ground and physics3 answers |
| a capsule | smooth terrain | `src/colliders/colliders3/fun`; `src/terrains/poly/collisions` gathers the ground and physics3 answers |
| a box, not turned | tiles | `src/colliders/colliders2/chunks2`; `src/terrains/tiles` gathers the ground and physics2 answers |

## Cells
A world of cells as a shape: `collider_grid2` is a list of quadtrees and where each is, a cell's size, and 256 bytes
that say which values are solid. It doesn't know whose trees they are.

1. **Its owner gathers it**, on the stack, once a run of a system for each world: `tile_ground` (`src/terrains/tiles/fun`)
   lists its chunks' trees and fills the table from its blocks. 226ns for 4 chunks and 1370ns for 64, and nothing to keep up to date.
2. **Colliders asks it**: `collider_grid2_sweep` takes a box from one place to another, x then y, as far as the first
   solid cell, and says which axes were stopped; `collider_grid2_stands` if a solid cell is right under its feet.
   Where there's no tree it's air.
3. **Physics answers**: `physics2_land` takes away the speed into what was hit and sets `Grounded`.

In 3D it's `collider_grid3`: a block of octrees along x, y and z, and 256 bytes that say what a value is to a body
(`collider_cell_solid`, `_open` a door, let through when it's on in the tree's second one, `_step` stairs). A tree may be
coarser than the grid.

1. **Its owner gathers it**, on the stack: `voxel_ground_cells` (`src/terrains/voxel/collisions/fun`) fills the bytes once
   a run of the system for each terrain, `voxel_ground_trees` finds the chunks round one body, about 74ns. There are
   thousands of chunks, so never all of them.
2. **Colliders asks it**: `collider_grid3_deepest` gives a turned box's deepest contact and its way out,
   `collider_grid3_overlaps` if it's in a kind of cell, `collider_grid3_sweep_axis` how far a box gets along one axis. The
   first of two contacts as deep wins, so the order of the cells is part of the answer. No tree is air.
   A face buried in another solid cell (a seam) is skipped, so bodies don't snag or bob on the seams of blocks and chunks.
3. **It says when it was too little**: a cell past the trees it holds is air and sets `missed`. The owner then holds more
   and starts the body over from its inputs (about 1 step in 100 of the thrown ones), up to 25 blocks each way.
   At most 4096 chunks (`collision_trees_most`), as their trees are on a worker's stack:
   128KB with their locks, where web has 1MB. A way
   over more, hundreds of blocks a frame on every axis, stops half way instead.
4. **Physics answers**, see [physics.md](physics.md) Terrain collision.

The box tests cost a body the most, so the axes a box can be apart from a cell along are worked out once a query
(`obb_axes`, maths): 15, or 3 when the box isn't turned, and each cell is then a dot product an axis. The functions are
`static inline`: they get slower as another module's calls.

A way from one point to another through the cells: `collider_grid3_ray`, a terrain's `voxel_ground_ray` (what bodies meet,
not its models' voxels: those are vrays').

The owner holds the trees' read locks while a body moves (`voxel_ground_trees`), see [thread_safety.md](../engine/thread_safety.md).

## Heights
A grid of heights as a shape: `collider_heights3` is its vertices, its cells and its size, two triangles a cell. What is
drawn and what is stood on read the same surface (`collider_height_at`, `collider_height_normal`).

1. **Its owner hands it over**: `poly_ground` (`src/terrains/poly/collisions/fun`), where the heights are, nothing copied.
2. **Colliders asks it**: `collider_capsule_push` tests a capsule against the triangles under it and gives the deepest's
   push. The first of two as deep wins, so the order of the triangles is part of the answer.
3. **Physics moves it**: `physics3_move_capsule` (`src/physics/physics3/collisions3/fun`) redoes a move longer than the
   radius in steps of it, pushes out up to 3 times a step and never leaves it under the surface, takes the speed into
   each face away as it's met, and says if it stands: a face up to 45 degrees. `physics3_hold_slope` keeps it from
   sliding down one. A push changes the next step, so finding and answering take turns here; the tiles' don't.

## Tests
`collider_grid2` sweeps a box over trees made by hand: their seam, a wall, a floor, past the last tree. `collider_grid3` does
the same in 3D, with contacts, a coarser tree, a door and a missing tree. `capsule_maths` has
the closest points of a triangle and a capsule on flat and sloped ground. `perf_sphere_pairs`
gives ns a pair of 256 and 1024 spheres. The grounds' tests are with their terrains, listed in [physics.md](physics.md).
