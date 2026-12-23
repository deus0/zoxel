# Colliders

What a body is to a collision, and what touches what. Colliders finds, [physics](physics.md) answers: it moves nothing,
and knows no chunks, blocks or terrains. It uses core, maths, collections and transforms only.

| Where | What |
|---|---|
| `src/colliders/` | what any collider has: `NoClip` (meets nothing), `CollisionDisabled` (a door swung open), `DynamicCollider` (a moving solid, a door), `ColliderOffset` (its box's middle off its place) |
| `src/colliders/colliders3/` | 3D: `SphereCollider`, `SphereRadius` and `OverlapEvent`; `Capsule`, a body's child by `ColliderLink` (`spawn_capsule_collider`); `Collision`, `CollisionDistance` |

A body's box is its `Bounds3D` (transforms), grown from its model by bones (`grow_bounds3`, src/bones/sys/bounds.c). The
box tests, turned and not, are maths' (`src/maths/bounds`).

## Who finds what
| Body | On | Where |
|---|---|---|
| a sphere | spheres | `sphere_collide_system`, tells both (`OverlapEvent`), pushes nothing apart |
| a box, turned | blocks, doors | `src/terrains/voxel/collisions`, contacts and answer in one |
| a capsule | smooth terrain | `src/terrains/poly/collisions`, the same |
| a box, not turned | tiles | `src/terrains/tiles`, the same |

What moves here next is in [plans/colliders.md](../plans/colliders.md).

## Tests
`perf_sphere_pairs`: ns a pair of 256 and 1024 spheres, each overlap told from both sides. The grounds' tests are with
their terrains, listed in [physics.md](physics.md).
