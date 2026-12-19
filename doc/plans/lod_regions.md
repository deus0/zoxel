# Lod regions: a mesh builds once a lod change

Done 2026-12-20 (src/lights/lights3/transitions/transition.c, chunk_mesh_group_collect): stream far 8/16/24
166/130/97 to 209/144/102fps (11-20: 330/174/101), far 16 load 3.0 to 3.2s; every seam, swap and flicker test passes,
chunk_mesh_flicker three times, the flat flyby's holes 53 to 39 pixels.

The atomic lod swap (src/lights/lights3/transitions/transition.c) keeps seams and dark flashes away, and stays. What
it costs: a stream step builds each mesh 2 to 3 times (far 8 stream 170fps, 11-20's 330: b53bd6fac).

## Why it builds more than once

A swap's group is one changing chunk (the root, at its new depth) and its shown face neighbours (at the depth they
show, their borders against the root's new one), committed in one frame. A stream step changes a shell of touching
chunks. For two touching chunks A and B, both changing, A first (its priority):

1. A's group: A built at its new depth, B built at its **old** depth against A's new one. A commits.
2. B's group: B built at its new depth, A built **again** against B's new one. B commits.

B's first build is thrown away and A builds twice. Along a shell each chunk has up to four changing neighbours, so it
builds once a neighbour's group, then once its own (counted: transition.c's prepare 2 or 3 times a mesh, then
border_heal, then the voxel triggers of chunks loading beside it).

## The rule

A group is a region: the changing chunks touching each other (face neighbours with a pending lod), each at its new
depth, and the shown chunks around them at theirs. Every mesh in it is planned against the depths the region commits
together, built once, and the region commits in one frame.

- Owner: the region's first chunk by priority (chunk_transition_precedes, as now); the others find it and wait. A
  region stops collecting at the first changing chunk that precedes its root: collected whole to find that, ~16 a
  frame spent the swap's 2ms budget and the leaders further down the queue never ran (perf_place stalled).
- A first reveal (showing nothing) joins no region, as a group: it waits on nothing (tst chunk_first_group).
- Bound: a region grows to a size (the group's arrays); past it, the region's edge chunks wait for the next one,
  as a group waits now. No stale plan: an edge chunk is planned at its active depth, as a neighbour is now.
- Commit: every changing chunk in it loses ChunkLodDirty together.
- Ready: as now, every target built against its plan (chunk_mesh_plan_matches), its lights settled.

What it removes: the old depth build of a changing neighbour (1.), and the second build of a committed one (2.).

## Not this

- Skipping rebuilds of hidden meshes (experiments.md, three times): the skipped borders went stale.
- Including changing neighbours at their pending depth while holding the shown ones (experiments.md): a partial
  region, its edges' plans changed under it. The region plans every chunk it touches, or leaves it to the next.

## Checks

chunk_mesh_flicker three times, stream_seams, lod_swap, lod_swap_borders, lod_light_flash, chunk_transition_queue,
perf_place (its stream steps settle), the flat flyby's holes; perf_terrain far 8, 16 and 24 against 11-20 (load,
stream), builds a mesh a stream step (seq counts) from 2.5 towards 1.

## A waiting region, told when built (not taken)

Side by side it gained far 16 stream only (+14%), nothing measurable at far 24: not worth its moving parts.

Leaving a waiting region out of the swap's queue until a mesh it waits on builds: far 8 stream 209 to 236fps, far
16 load 3.06 to ~3.3s (experiments.md). The first form, a countdown byte on chunks cleared from chunk_gpu_mesh_system,
was reverted as unmaintainable. A plain ECS form needs the region's meshes found from its root:

- MeshGroupOwner as a relationship, (MeshGroupOwner, root) on each prepared mesh (a chunks3 component: core)
- a root waiting gets a ChunkRegionWaiting tag, left out of chunk_mesh_queue_add_system's query
- a lights3 transitions system over tagged roots removes the tag once no (MeshGroupOwner, root) mesh still builds
  (BuildMesh, MeshDirty, not MeshBuilt): no counter, no other module writes the tag
