# Chunk draws batched (step 1 done, steps 2-3 tried and not kept)

Drawing grows with the chunk meshes on screen: far 24 walks 9700 meshes a frame, each binding its own vertex array,
setting three uniforms and drawing on its own (`chunk_gpu_render_meshes`, lights3 sys/gpu_mesh.c). It's idle's cost
now (render 0.4ms held, 2.75ms cpu; camera_render3 0.7ms), stream's too, and what grows past far 24. Turning off every
per-chunk queue system changed nothing (doc/engine/experiments.md): the frame is the draws.

## Today

- A gpu mesh owns its storage buffers (vertices, lights, uvs, indices), sized to its faces (`gpu_mesh_grow`), a
  vertex array over them (`zox_gpu_storage_mesh_vao`) and a command (a DrawElementsIndirectCommand) its count's read
  back into (doc/features/gpu_meshing.md).
- A draw: its parents walked to its terrain and tilemap, `mvp_matrix` (its transform times the camera's),
  `transform` (its scale) and `shading` (its fade) set, then a draw by its read back count (an indirect draw cost a
  Quest ~1.5ms a frame at far 10, so direct while its count's known).
- Transparent meshes draw after, sorted back to front; fading out meshes draw in their own pass.

## The plan

1. **Per draw data in a buffer.** Done as vertex constants (zox_gpu_vertex_constant, e27f3b8d4): far 24 ~5% faster;
   skipping every chunk draw gained ~18% idle, ~8% stream at most, the ceiling for steps 2 and 3 (doc/engine/experiments.md).
   The plan was: A mesh's position, scale and fade written to a buffer each frame, read in the
   vertex shader by its draw's index (`gl_BaseInstance` / `gl_InstanceIndex` through the command's base instance),
   the camera's matrix set once. Still a draw a mesh: measures what the uniforms cost alone.
Steps 2 and 3 were built and measured (branch trial-mesh-pools): ~2-3% for ~550 lines in the core draw path, so not
kept: simpler code wins as the game changes (doc/engine/experiments.md).

2. **A pool a terrain.** Its gpu meshes' vertices, lights, uvs and indices in shared buffers, a mesh a range in them
   (an allocator by size class; growing moves it to a bigger one). The compute meshing writes at its range's offset.
   One vertex array a pool.
3. **Many meshes a draw.** The visible meshes' commands written to one buffer a frame (the counts read back as now),
   drawn by one `vkCmdDrawIndexedIndirect` with a draw count (vulkan's multiDrawIndirect) or
   `glMultiDrawElementsIndirect` (gl 4.3); gles 3.0 keeps a loop of draws over the one vertex array, still without
   the binds and uniforms.

## Not this

- Meshes on different textures (tilemaps: a terrain has one) in one draw: a draw is one texture. Transparent and
  fading meshes keep their own draws (about 100 a frame at idle); a flag in the per draw data could join them later.

- No change to meshing, the swap or its fades: a mesh is drawn from where it lives, not built differently.
- No per platform copies of the terrain shader: one shader reads its draw's data; gles' loop sets the index itself.

## Risks

- The Quest: an indirect draw was slow there; its vulkan's multiDrawIndirect and gles' lack of it need checking
  before step 3 is the default.
- Pool fragmentation and moves on growth; a restored gpu (`gpu_restore`) remakes the pools; clones
  (`MeshCloneLink`) read a mesh's buffers.

## Checks

Each step: perf_terrain idle and stream at far 8, 16 and 24 against the step before (side by side, 3 runs), gpu_mesh,
gpu_mesh_grow, gpu_restore, stream_seams, chunk_mesh_flicker, mesh_fade, the flat flyby's holes; the Quest's fps at
far 10 before step 3 is on by default there.
