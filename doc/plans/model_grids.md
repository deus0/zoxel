# Model grids off the frame: vox models and bodies meshed as terrain is

Why: a body's mesh at depth 7 (128³, the nearest lod) costs 7-10ms on the PC and 12.6ms on the Quest, all on the
main thread before the gpu starts: its grid filled from the octree, its bones grid (bone_parts_fill, ~2.5ms), its
faces counted over 2.2M cells (vox_gpu_faces) and uploaded. The Quest walk's lowest lows (tst/vr/perf_walk.txt).
Terrain already does this off the frame: chunk_gpu_grid_fill (src/lights/lights3/sys/gpu_mesh.c) fills GridVoxels
on worker threads, its main thread system only dispatches.

What changes: vox_gpu_mesh_grid (src/chunks/chunks3/sys/vox_gpu.c) split in two, the same components as terrain's:
- a fill, worker threads: grid, sides and bones (one GridVoxels array, their cells after each other), its faces
  counted and its extent found (the counting moved here, off the frame), the octree locked as now
- a dispatch, main thread: material, colours, room grown to the count, upload, dispatch, the grid freed
Its three users take the split: vox_lod_gpu_mesh_system, skeleton_mesh_gpu_system (src/bones/sys/skeleton_gpu.c),
chunk_colors_gpu_system. A mesh's fill and dispatch are a frame apart (BuildMesh: filled, then dispatched).

## Goal 1: the split, bodies first
skeleton_mesh_gpu_system: a fill system (multi threaded) and the dispatch. Measured before and after on the PC
(a game a minute, its skeleton mesh times) and the Quest walk (bash bsh/vr/quest.sh play tst/vr/perf_walk.txt).
- done: skeleton_mesh_grid_system (zoxp_octree_read, workers, 3ms a thread) fills GridVoxels (voxels, sides, bones),
  GridFaces and MeshVertices, then GridFilled; skeleton_mesh_gpu_system dispatches it. One fill and one count with
  terrain's: gpu_mesh_grid_fill (chunks3 sys/sides.c, smooth_grid_fill's voxels too) and gpu_mesh_grid_faces (a sides
  grid and an extent, optional). PC, a game a minute: the dispatch's slowest frames 23, 13.6, 12.9ms before, 4.4, 4.0,
  3.0ms after; the fill 5-7ms on a worker. The Quest walk not measured yet.

## Goal 2: vox models and coloured chunks
The same split for vox_lod_gpu_mesh_system and chunk_colors_gpu_system (its see through shell's grid too).

## Goal 3: the count on the gpu (later, measured first)
Once the fill is off the frame, the count costs the frame nothing. Counting in the shader (the readback and grow
greedy meshing and hidden chunks already use, vox_gpu_count_system, chunk_gpu_mesh_count_system) only if the
workers' time matters.
