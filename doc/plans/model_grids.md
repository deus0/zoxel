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
- done: one path for lods, coloured chunks and their see through children: vox_gpu_grid_system fills on workers
  (zoxp_octree_read, 3ms a thread) and vox_gpu_mesh_system dispatches on the main thread, their grids kept till
  counted. Bodies share its helpers: vox_gpu_source, vox_gpu_fill_grid, vox_gpu_dispatch_grid. A chunk's see through
  child fills the frame after it (BuildMesh from its chunk's fill).
- room exact: the fill walks the tree again once its sides are filled and counts each drawn node's faces that show
  (gpu_mesh_grid_shape), so a model's room is master's cpu count again (walk_views lods 897825 faces, 91MB).
- grids held: walk_views up to 324 at once (9.2MB with its body's 6.6MB), a lod's held till the main thread's budget
  dispatches it (up to 0.9s while 900 lods load).
- measured (PC, perf_vk, a game 75s): the main thread's lod meshing 25ms over the first frames before (fill and
  dispatch), 21ms after (dispatch alone), loading 125ms (0.13ms a frame) before, 71ms (0.07) after. The fill on
  workers 1.6ms held in the first frame. Same faces out (walk_views, colored_parent: every count master's had).

## Goal 3: the count on the gpu
Once the fill is off the frame, the count costs the frame nothing. Counting in the shader (the readback and grow
greedy meshing and hidden chunks already use, vox_gpu_count_system, chunk_gpu_mesh_count_system) only if the
workers' time matters.
- done (gpu route only): the shader counts (stage 0), writes only if every face fits (stage 1), then sets the draw
  (stage 2): a mesh that didn't fit keeps its last faces and draw. Bodies, lods, coloured chunks and terrain all read
  their count back (gpu_mesh_counted); over their room GridFaces keeps the count, the room grows to it just before
  it's meshed again, from its kept grid (bodies GridFilled, terrain MeshDirty) or its tree (lods, coloured chunks:
  BuildMesh). A model's bounds come from the fill's node walk. gpu_mesh_grid_faces (the cpu's copy of the rule) gone.
- measured (PC, perf_vk, a game 75s, its loading phase; the machine loaded 5-10 both runs): a body's fill at depth 7
  13.9ms mean (5.3-22.1) of which the count 5.9 (42%), after 4.2ms (2.2-5.9); depth 6 3.6ms (1.3-7.5) after 1.1ms
  (0.6-2.1); skeleton_mesh_grid_system 0.10 to 0.03ms a frame, its slowest seen 17.6ms before, none over 25ms frames
  after. Same faces out (each mesh's final count, body_views and terrain_gpu_mesh, before and after).
- the first room: the fill's node walk bounds a model's faces (gpu_mesh_shape: each drawn leaf's outer cells beside
  air or another kind, a lod's partial node all 6), so its first dispatch fits and it's dispatched once (no overflow
  in walk_views or body_views; before, a body counted only, then dispatched again: 2.8 + 4.4ms). A 128³ body's
  dispatch 0.8-1.2ms, the process's first 2-10ms (its buffers' first memory); skeleton_mesh_gpu_system 0.04-0.09ms
  a frame over loading (0.23 before). The upload already reuses its buffer when it's big enough and no frame still
  reads it (else a pooled slab slot, a memcpy into mapped memory).

## Goal 4: a body's combine off the frame
The Quest walk after goal 1 (2026-12-21): its lowest low 8 fps, combine_vox_system 85ms in one frame (one body, one
worker thread, the frame waiting at its sync), with a spawn burst (1012 commands, merges 20ms, observers 22ms).
A body's combine doesn't hold its frame: done across frames (its parts read once, the work in steps or on a thread
the frame doesn't wait for), the body shown once it's done (its old mesh, or none for a new one, till then). The
known costs (doc/todo/current.md, the combine item): the bone resolve's flood, placing, the bone write.
Measured: the Quest walk's lowest low and combine_vox_system's slowest frame, before and after.

## Goal 5: the combine on octrees, no flattened arrays
The user (2026-12-21): flattening costs much of the combine (each part's walk into a grid 1-2ms at depth 7, the
garment masks 0.5-1ms), so the combine stays on octrees: placing octree to octree (a part's closed node placed as its
whole block, stretched as placed) and the bone growth a cellular automaton over the octree (a node's cells grown as
one where its neighbours agree, read through the mask octrees, not a grid of them). The flattened-mask automaton
(branch model-grids-combine, 7d109a9e3: 2.0 to 1.6ms) is held, not merged: its masks are the flattening to drop.
Same voxels and bones out (hashed, as goal 4's), body_views, walk_views, skeleton_reach, clothes pass; the stages
measured against goal 4's numbers.

Done (branch model-grids-octree), same voxels and bones out (hashed against master: clothes at Block Res 4, 5 and 6,
seed 666):
- placing octree to octree: each part's VoxelNode walked into the body's grid with its clothes' MaskOctree alongside,
  a closed node (or one at its read depth) placed as its block of cells; its palette's colours from one walk
  (octree_values_in), not a walk each. No grid per part, no mask walk per air cell
- the bone growth a cellular automaton: each open cell's neighbours inside its volume marked by walking its
  MaskOctree once (its closed nodes' blocks), then synchronous steps, each trying only the cells beside one grown the
  step before; no flattened masks
- kept: the body's grid and its parts grid, built into the octrees once (octree_from_grid, 0.6ms each): parts
  overlap (a later one writes over an earlier one, clothes over flesh) and the gaps between parts take voxels back out
  after, cell by cell; written into the octree as placed, each cell would be a walk (2.4 times slower, goal 4's
  numbers). The parts grid is what the touches and the growth read, a neighbour each
- not done: a node grown as one where its neighbours agree. Same bones out needs the growth a cell a step (a part's
  reach is its distance in cells, and ties go by neighbour counts); a block grown whole would reach further in a step

Measured (PC, thread cpu time, interleaved minute games, depth 7, mean ms a body; max a whole body):

| stage | master | octree placing | + automaton |
|---|---|---|---|
| read + place | 3.21 to 3.64 | 3.57 | 3.50 |
| bone growth | 2.19 to 2.33 | 3.03 | 2.33 |
| octree_from_grid | 0.74 to 0.83 | 0.93 | 0.65 |
| bone write | 0.66 to 0.70 | 0.78 | 0.66 |
| a whole body, max | 9.5 to 11.9 | 12.3 | 9.6 |

The same cost as master, not less: the flattening wasn't the cost, the walk is. A part's walk costs as its fill did
(0.7ms a body at depth 7), parts are detailed (15k blocks for 28k placed cells: most blocks one cell), the cells'
own work (gaps, parts, bounds) about 1ms, before the parts 0.4ms. Octree placing alone left the growth's mask reads
cold (3.0ms); walked once into the sides, it's back to master's.

Optimised the octree way (same hashes, depth 7, thread cpu, mean ms a body; growth split into its stages):
- Hashlife (memoised macro-cells, many steps at once): doesn't fit. Each body's grid is its own (parts, covers and
  entries differ cell by cell) so a memo rarely hits, and the growth is only about 11 steps, a cell a step
- neighbours by walking up to the common ancestor and back down (or a cached leaf): nothing left to speed up. The
  placing is one top-down walk (no walk from the root a cell), the growth reads the flat parts grid, a neighbour an
  index step, cheaper than any tree step
- skipping uniform nodes in the frontier: none get in. Air and set cells never join it, only open clothes cells
  beside a grown one (about 20k tries a body over its steps)
- done: the sides walk steps by index, not by int3 direction and bounds each (1.14 to 0.72); the growth 2.86 to 2.63
- not faster, left out: a closed node's block marked as a box (inside ways by position, only its 6 faces checked
  outside: 0.79, most blocks one cell); the touches' joined parts as a table made once (0.52 to 0.53)
