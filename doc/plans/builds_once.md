# A mesh builds once its inputs are final

Tried 2026-12-20, reverted: the neighbour trigger's calls for a lod change (2152 a far 8 step) merged into builds
already waiting, stream fps didn't move (experiments.md). Kept as the record of where builds come from.

After lod regions (lod_regions.md), stream far 8 is 209fps against 11-20's 330. What's left is builds a stream
step does again: a mesh built, then built again as something beside it changes.

## Where the builds come from (counted 2026-12-20, scratch counters at each BuildMesh add)

- `chunk_sides_trigger_system` (meshing3 sys/trigger.c): a chunk's ChunkUpdate rebuilds its own meshes, every lod.
- `chunk_neighbors_sides_trigger_system`: a chunk's ChunkUpdate rebuilds its six neighbours' meshes, every lod,
  unless it was an edit (ChunkEditSides names the sides it touched).
- the swap (transition.c, chunk_mesh_prepare): a region's targets, planned.
- border_heal: a neighbour's shown mesh built against another depth (only stale ones matter: rebuilding just those
  changed nothing, experiments.md).

A chunk changing lod regenerates its voxels at the new depth (ChunkLodDirty generating), and that's a ChunkUpdate:
its neighbours rebuild every mesh, then the lod region plans and builds the shown ones again against its new depth.
The trigger's build is thrown away for every shown mesh the region takes.

## The rule

A ChunkUpdate tells its neighbours only what changed for them:

- an edit: the sides it touched (as now)
- a load (first voxels): all six, it was nothing to them before
- a lod change's voxels: none; the lod region plans its shown neighbours against its new depth, and border_heal
  the ones it leaves out (a first reveal's, an invariant border's)

The update says which (as ChunkEditSides says an edit's sides): no new state on the mesh, no skipped mesh that a
swap can show stale.

## Not this

- Skipping hidden meshes' rebuilds (experiments.md, three times): a skipped hidden mesh shown later was stale.
  Here no mesh skips a rebuild its inputs need: the lod region rebuilds every shown neighbour, a hidden one is
  planned by the swap that shows it (its neighbour's draw revision changed).

## Checks

Count first: the trigger's neighbour builds from lod regenerations, a stream step, against the region's prepares
of the same meshes. Then chunk_mesh_flicker three times, stream_seams, lod_swap, lod_swap_borders, lod_light_flash,
edit_neighbours (an edit still rebuilds its sides), perf_place, the flat flyby's holes; perf_terrain far 8/16/24.
