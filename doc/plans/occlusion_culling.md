# Occlusion culling (ray culling of chunks)

Frustum culling hides the chunks off screen (`chunk_frustum_system`, src/streaming/sys/frustum.c). Everything in the
view still draws, even when land covers it: in a house at far 16 the camera draws ~540 chunk meshes and sees a room.
Occlusion culling is a second check after the frustum: of the chunks in view, hide the ones the land hides.

## What it can win

- On the desktop, up to what drawing the terrain costs: skipping every chunk draw at far 24 gained ~18% idle and ~8%
  stream (doc/engine/experiments.md, the batched draws ceiling), a big win. Occlusion takes the share of it the land
  hides: indoors most of it.
- On the Quest, likely more: it's gpu bound, draws each eye, and its slow frames are ~20fps in release. Measure
  first (step 0) and stop if the hidden share is small.
- Where it hides most: indoors, underground and in caves, behind hills and the town's walls. In the open, looking
  over the land, little.

## The rule

It never hides a chunk the camera could see. A wrong hide is a hole, the flicker that just took a day to find
(doc/howto/mistakes.md). So the check is conservative: unsure means shown.

## Step 0's numbers (tst occlusion_count, 2026-12-21, far 16 vertical 3, seed 666)

| Where | In view | Flood hides | 9 rays a chunk hide |
|---|---|---|---|
| Spawn, in a house | ~2900 chunks | 60% of chunks, 3% of drawn indices | ~50% of chunks, 45-57% of indices; 16 of the hidden drawing chunks seen by a 6x6x6 grid of rays (holes) |
| 32 blocks above it | ~2850 | 59%, 3% | 9%, 0% |

- The flood hides the buried chunks, which draw next to nothing: a house's door or a window joins its air to the
  open land, and the open land's air joins every chunk over the ground. So the flood alone is ~3%.
- Rays hide half the drawing indoors and nothing over the land, but 9 rays a chunk miss gaps: holes.
- Cost: the joins ~0.05ms a chunk (once, as it meshes), the flood ~0.1ms a frame.
- So the win is indoors, underground and behind hills, and it needs a test that doesn't miss gaps: rays dense enough
  to be safe, or the gpu's own depth (a chunk's box against a depth pyramid, every pixel counted).

## The gpu depth trial (chosen 2026-12-21, branch trial-gpu-occlusion)

Chunk draws are indirect already (`zox_gpu_draw_indirect`, a 20 byte command a mesh), so the gpu can cull without a
read back: a hidden mesh's instance count 0.

1. **The cull's commands.** One storage buffer of commands, one a candidate mesh (built, no fence: its count known),
   filled by the cpu each frame with its count and its box; the draw loop draws from it at the mesh's slot. Meshes
   meshing keep their own command, never culled.
2. **A depth pyramid.** The main camera's depth copied after the opaque pass, reduced by compute to max depth mips.
3. **The cull.** A compute pass: each box projected by this frame's camera, against the pyramid's mip its size
   covers; behind it, instance count 0. Last frame's depth first (phase 1), measured for fps and holes.
4. **Phase 2, if phase 1 has holes:** the meshes visible last frame drawn first, the pyramid made from them, the rest
   tested against it and the newly seen drawn after. Never a hole, two draw loops (the loop's cpu ~0.03ms).
5. **XR:** both eyes: one pyramid a view, a mesh hidden only if hidden in both.

Kept only if it wins on the whole game (perf_stream_game, and the Quest), holes 0 (tst play_still, a flyby's
blinks.sh), and Vulkan and OpenGL both (the same zox_gpu api).

## The first plan (the cpu flood, step 0 showed it ~3%)

0. **Measure (done, above).** Count the chunks in view that occlusion could hide, before building it.
   - A dev tool: from the camera, a flood through the chunks' air (step 1's rule, slow and simple) counts the reached
     chunks against the drawn ones.
   - Positions: in a house, on open land, in a cave, at far 8 and 16.
   - The Quest's draw time with and without those chunks (a throwaway skip flag).
   - Go on only if the hidden share and its time are worth it, and record the numbers in experiments.md.
1. **Each chunk's sides joined through its air.** When a chunk meshes, a flood through its open voxels marks which of
   its six sides connect to which.
   - That's 15 pairs, a ushort component, made on the worker that builds the mesh, from the voxels at its drawn lod.
   - A side with no open voxel joins nothing. An all solid chunk joins nothing; an all air one joins every side.
   - Remade when the chunk's voxels or lod change (edits, lod swaps), never every frame.
2. **The cull: a flood from the camera's chunk.**
   - From the camera's chunk, through its neighbours (`ChunkNeighbors`), entering a chunk by one side and leaving by
     another only if the two are joined.
   - It only goes on away from the camera (each step's direction against the view), and only into chunks inside
     the frustum.
   - A chunk in view that the flood never reached is hidden.
   - It runs on the main thread before the draws, after the frustum check and the merge its tags land at, reading this frame's
     frustum result. No new phase, and no reads across workers (the race in mistakes.md).
3. **Cheap frames.** The reachable set changes only when the camera enters another chunk or a chunk's joins change.
   Keep it between frames and redo the flood then; each frame only intersects it with the frustum.
4. **Rays, if needed.** For hills seen from above ground, where the flood is weak (a chunk's air joins its sides over
   the land), cast a few rays from the camera to a chunk's corners over a coarse solid grid (2x2x2 a chunk).
   - All rays blocked means hidden.
   - Only on chunks the flood kept, so it only adds hides.
   - Measure it alone; keep it only if step 0's positions show it's worth it.

## Where it meets the rest

- Visibility: occlusion sets the same flag as the frustum. With the planned visibility tag on meshes (current.md: a
  chunk's cull passed to its meshes, spawn setters, never a stale copy), both write through that one path.
- Fades: a chunk an occlusion hide catches mid fade stays faded as it was, and its old lod's mesh fades out as it does
  now. A hidden chunk still meshes, so it shows complete when it's seen again.
- Lods: coarse chunks join by their coarse voxels. A lod swap remakes the joins (step 1) and redoes the flood
  (step 3).
- NPCs and block vox in a hidden chunk hide with it, as the frustum does (`set_entity_render_disabled`).

## Tests

- **Engine, a small fixture** (src/streaming/tst): a sealed room of chunks round a camera.
  - The chunks outside are hidden, and the chunks inside are shown.
  - Open a door: the chunks through it show.
  - Edit a wall away: they show the next flood.
- **Pixel check:** frames drawn with and without occlusion are the same, every pixel, over a flyby and standing still
  (bsh/tools/blinks.sh and tst play_still: holes stay 0).
- **Perf:** perf_stream_game and an XR run on the Quest, with and without it, alternated (not perf_terrain alone,
  which isn't the game).
