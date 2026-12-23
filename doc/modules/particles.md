# Particles

Short lived entities that move, fade and go: points by default, or instanced meshes, in 3D and 2D.
[src/particles](../../src/particles/_.c)

## Points

- `spawn_particle3(world, position, acceleration, color)` makes a 3D point. `Scale1` is its size in voxels.
- It lives for `DestroyInTime` and fades out over it (`Alpha`). It glows by its `Brightness`, past 1 past white, not
  its colour's alpha, which is its see through.
- `spawn_particle3_burst` makes many in a vox's colours, `prefab` what they are (0: points). An emitter's
  `ParticlePrefabLink` picks its particles the same way.

## Meshes

- `spawn_particle3_from(world, prefab_particle3_cube, position, acceleration, color)` makes a cube, or
  `prefab_particle3_quad` a quad. Its `Scale1` is its side in voxels, so a cube of size 1 is as big as a model's voxel.
- It can turn (`Rotation3D`) and spin (`Omega3D`). A cube's sides are shaded, half as much as a voxel's sides are with
  ambient occlusion off.
- `MeshLink` picks the mesh. For another, make one with `spawn_particle_mesh` (its vertices, a shade each, its
  indices) and a prefab with `spawn_prefab_particle3_mesh(world, prefab_particle3D, mesh)`.
- With a `BlockBrightness` it's lit as a vox model is, its `Brightness` the sky's light on it. Without, it's self lit.
- 2D: `prefab_particle2_quad`, or `spawn_prefab_particle2_mesh`. Its `Scale1` is its size in the world. It's drawn in
  the world, not in a canvas: the hold's sparks are ui elements. A `prefab_particle2` with no mesh isn't drawn by itself.

## Drawing

- `particles_draw` ([fun/draw.c](../../src/particles/fun/draw.c)) draws a table's particles in one instanced draw, points
  or meshes. `MeshLink` splits tables by its target, so each mesh has its own. Another set of
  components is another table and another draw, i.e. lit cubes and self lit ones.
- A particle's components are the instances' attributes, uploaded as the table keeps them
  ([sha/particle.c](../../src/particles/sha/particle.c)), as many as there are.
- Meshes write no depth: one in front of an outlined model drew a dark line around it. So two overlapping are in the
  order they're drawn.
- With instancing off (`zox_disable_particles_gpu_instancing`) points still draw, meshes don't.

Tests: `particle_mesh` (draws counted, size, fade, brightness), `smash_chips` (a block's chips are its voxels),
`particle_burst`, `particles_render`.
