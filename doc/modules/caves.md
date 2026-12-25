# Caves

[src/caves](../../src/caves): a region's worms, long tunnels planned from its seed, carved into terrain chunks as they
generate. The feature and what comes after: [design/caves.md](../design/caves.md).

## Lifecycle

```text
region   core Generating: each module's observer adds its work (src/_/fun/generate.c), the last ends it
         GenerateCaves, once it's the only work left (GenerateCounter at 1)
              caves_spawn_system (sys/spawn.c)
                joints      cave_joint (fun/plan.c): where tunnels cross its four edges
                through     a worm from a joint on a low edge to one on a high edge
                links       from each through worm to the one before: every tunnel is joined
                mouths      dry ground apart from the region's placement zones, down to the nearest tunnel
                spawn       spawn_cave_worm (ins/): its children, in the same merge as its GenerateCaves goes

chunk    Generating: landfill → caves → vegetation → towns → dungeons → light (each its tag)
              cave_chunk_system (sys/chunks.c)  zoxp_octree_write, threaded
                waits       while its region (chunk → TunkLink → RegionLink) is Generating
                gathers     cave_segments_in (fun/region.c): the segments whose box reaches the chunk
                carves      cave_carve (fun/geometry.c), under its octree lock, at the chunk's depth
```

- The region's caves wait by the counter and not by a tag: vegetation waits on caves, and mountains and towns load after
  vegetation, so this module can't name theirs. Only one module of a region can wait this way.
- A loaded chunk (`saves.Loaded`) never gets the work, so saved edits stay.
- Towns and dungeons carve after, so they win where they meet a worm. A dungeon's walls only replace solid blocks, so a
  worm through one opens into its rooms.

## No seams

- A voxel looks only at the segments: open when its middle is within a segment's radius of its line. So chunks carve
  alone, in any order, and a chunk made again is the same.
- A chunk only reads its own region's worms. A joint is a straight segment `cave_joint_reach` blocks either side of the
  edge, and both regions hold it whole, worked out from the noise at the middle of their two positions and the terrain's
  seed. Every other part of a worm stays `cave_joint_reach` inside its region, more than the widest radius.
- Lods use the same rule at the voxel's middle (dungeons open a voxel if any of its blocks is): a tunnel keeps its size
  and the ground over it doesn't open far away.

## Worms (fun/plan.c, tunables in set/_.c)

- A worm walks a step at a time towards its end. 3D noise (`perlin3`) turns it, lifts it and sets its radius, and the
  turning fades near the end, so it arrives.
- No ground is under height 0, so a tunnel under that never asks for the ground over it. Higher, it keeps `cave_cover`
  blocks under the lowest ground over the segment. That height is a sea's or a lake's floor too, so no water is opened.
- The world's bottom row stays closed, at every lod (`cave_carve`'s floor).
- A mouth starts a block over the ground and goes down at `cave_slope`, which can be walked, open to the sky for
  `cave_mouth_length`. Its zone has no wet column.

## Vegetation

Its chunk step reads the tunk's height map and not the voxels, so it would lay grass over a mouth's hole. It skips a
column whose ground voxel is open by its region's segments (`cave_voxel_open`). The voxels can't be asked: a tree's
ground can be in the chunk under the one drawing it.

## Entities

A worm: `CaveWorm`, `CaveSegments` (start, end, radius), `CaveMouth` on one that reaches the surface. Its parent is its
region, and it goes with it.

## Tests and tools

| Name | Checks |
|---|---|
| `cave_carve` | the chunk step on a hand made worm: neighbours carved apart, a chunk again, a lod, all as the segments say; it waits for its region; the bottom row stays; a loaded chunk is left |
| `cave_worms` | a planned region: every half block along each worm is air, each chunk carved by its own region, over its edges too; round each joint no block differs from both regions carving there; the same seed, the same worms |
| `cave_mouths` | five regions: each has a mouth, open and dry; no other column over a tunnel opens |

`bash bsh/tools/view_cave.sh` (`zox_tst_seed=<n>` for one world) captures the nearest mouth and its tunnel to
`tst/cave/caves/cave_view/` (tool `cave_view`, [gam/zoxel/world/tst/caves](../../gam/zoxel/world/tst/caves/view.c)).

`zox_disable_caves` turns them off (the test level's).

## Next: noise caves

Both chunk local, a voxel at a time, carved in the same step (`perlin3_octaves`):

- Cheese: open where 3D noise is over a threshold. Caverns with pillars, but isolated pockets alone, so worms join them.
- Spaghetti: open where two 3D noises are both near zero. Thin local tunnels, their width hard to control.
- Caverns deeper, spaghetti between, worms anywhere.
- The noise is the cost: sample a coarse grid (every 4 voxels) and blend, skip chunks over the ground.
- Not cellular automata (needs its neighbours, over steps) nor worley edges (grid like unless warped).
