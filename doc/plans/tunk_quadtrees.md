# Tunk maps by LOD: quadtrees or a mip chain

The question: store a tunk's 2D maps (`BiomeMap`, `HeightMap`, `VegetationMap`, `TownMap`) as quadtrees, so a far
tunk makes only coarse levels, a tunk coming nearer refines instead of regenerating, and generation gets faster
(`// TODO: Add quadtree data and chunk2 tag` in tunks/ins/tunk.c, streaming.md plan 8).

**Built (2026-12-22).** The four maps are packed quadtrees (src/collections/quadtrees/fun/packed.c), in place of the arrays.

- No pointers: a bit a node for whether it splits, then the leaves' values over the map's lowest, in as few bits as its range
  needs. The pointer nodes (16 bytes each) took 3182 bytes for a full detail height map against 256 flat.
- One value takes no memory past the component (16 bytes, the array's was 24), 8 bytes or less are held in it.
- Any coarser level is read from the same leaves (`getv_T(map, depth, column)`), and a coarse map is made with no finer one.
- Heights and vegetation hardly collapse (about 120 and 174 leaves of 256): their gain is all from the bits.
- Biomes are drawn by area (src/biomes/fun/map.c), a tunk no town or highway comes near has its town map in one value.
- A raised lod keeps the columns it has (`has_T`), unless a mountain, town or highway is drawn over them (`TunkMapsDrawn`):
  then heights and vegetation are made again (tst tunk_refine).

Bytes a map past its component, its allocation's chunk included (seed 666, far 32):

| lod | flat | biome | town | height | vegetation |
|---|---|---|---|---|---|
| 0, 1 | 32 | 0 | 0 | 0 | 0 |
| 2 | 32 | 0 | 0.8 | 1.7 | 0 |
| 3 | 80 | 1.1 | 6.7 | 32 | 32 |
| 4 | 272 | 5.0 | 1.8 | 56 | 99 |

A whole load, components included: 264 KB to 74 KB at far 16 (889 tunks), 861 KB to 250 KB at far 32 (3405).

Was open until 2026-12-23: a realm's climates were worked out again for each tunk and chunk (`get_biome_climates`, about 18us of a tunk's biomes
and of its heights), step 2 of the recommendation below.

What follows is the plan as it was weighed before.

**Decided (2026-12-14): quadtrees, in this order.** First audit and refine the octrees in collections/octrees (less
code, fewer macros, easier to debug and maintain), then a quadtrees sub module in collections by the same patterns,
then tunk maps on it. The cost findings below still stand (towns and climates are the real per tunk costs).

**Next (2026-12-15):** the quadtrees module (collections/quadtrees, the octrees' patterns in 2D) with its tests;
then, in a worktree, a trial of tunk maps on quadtrees instead of the arrays, measured against them. The map
algorithms change to work by node, not by sample: a uniform area (one biome, sea, a flat field) settles as one
coarse node and is never sampled finer; a node refines only where its values differ (edges, slopes, towns); readers
walk to a column's leaf.

**The first answer was: no quadtree. The maps already are one level of a mip chain, and they cost under 1% of streaming.** Keep
flat arrays; the cheaper wins are elsewhere (below).

## How the maps work now

- A tunk's maps are flat `byte` arrays, `2^TunkLod` a side, one sample every `2^(terrain_depth - TunkLod)` blocks from
  the tunk's corner (index `x + y·length`). `terrain_depth` is 4, so a side is 1, 2, 4, 8 or 16 (256 bytes at most).
- So coarse LODs already make fewer samples: a LOD 0 tunk samples 1 column, LOD 4 256.
- `TunkLod` only goes up (`terrains/voxel/sys/stream.c`): a new higher LOD adds core `Generating` and the whole
  chain runs again at the new size. A LOD going down keeps the finer maps.
- The chain, one work tag each (added by each module's observer on `Generating`, src/_/fun/generate.c), all `zoxp_update`:
  1. `biome_map_system` (biomes/sys/maps.c, `GenerateBiomes`): `get_biome_index` per sample, writes `BiomeMap`, links
     the tunk's `BiomeLink` (biomes/sys/average.c)
  2. `height_map_system` (heights/sys/maps.c, `GenerateHeights`, after 1): `terrain_height_at` per sample, writes `HeightMap`
  3. `vegetation_map_system` (vegetation/sys/maps.c, `GenerateVegetation`, after 1): from `BiomeMap`, writes `VegetationMap`
  4. `mountain_map_system` (mountains/sys/maps.c, `GenerateMountains`, after 2 and 3): raises `HeightMap`, clears
     `VegetationMap` under mountains
  5. `town_map_system` (towns/sys/maps.c, `GenerateTowns`, after 4): writes `TownMap`, roads set `HeightMap`, clear
     `VegetationMap`
  6. `tunk_generated_event` (tunks/sys/stack_trigger.c, `Generating` removed): its chunks `UpdateBlockScale`

### Every reader

All index the map by a chunk's local column at the tunk's LOD, and all assume chunk depth == `TunkLod`:

| Reader | Reads |
|---|---|
| heights/sys/landfill.c `landfill_chunk_system` | Height, Biome (`z·length + x`) |
| vegetation/sys/chunks.c (vegetation chunk system) | Height, Biome, Vegetation |
| towns/sys/walls.c (town chunk system) | Height, Biome, Town |
| mountains/sys/maps.c, towns/sys/maps.c `town_map_roads` | Height, Vegetation (read and write) |
| vegetation/sys/maps.c | Biome |
| biomes/sys/average.c `biome_map_link` | Biome |
| maps/sys/tunk_texture.c `tunk_texture_system` | only `zox_has(HeightMap)`; colours come from chunks (tunks/fun/map_colors.c) |
| debug/fun/tunks/heights.c, debug/fun/tunks/regions.c, debug/fun/character.c | Height, `TunkLod` (debug) |
| towns/dbg/maps.c, towns/dbg/maps_dump.c | all four (debug) |
| tests: heights/tst (landfill_refine, landfill_priority), vegetation/tst/vegetation_chunks.c, towns/tst/town_maps.c, towns/tst/sea.c, biomes/tst, tunks/tst | build or read maps by hand |

Not readers: towns/sys/homes.c, towns/fun/astar.c, towns/fun/highways.c, dungeons/sys/spawn.c call
`terrain_height_at` / `get_terrain_height` directly. chunks2/com/height_map.c declares an unused `HeightMap` struct
(a quadtree stub, never included in a component).

## Measured cost

perf_stream, release build, far 10, vertical 3, llvmpipe, each map system timed per tunk by LOD (a local hack, not
committed). The whole run: spawn load plus 2 steps, 519 tunk map generations, 104 of them LOD upgrades.

| ms per tunk | LOD 0 | 1 | 2 | 3 | 4 |
|---|---|---|---|---|---|
| biomes | 0.011 | 0.012 | 0.019 | 0.034 | 0.116 |
| heights | 0.012 | 0.017 | 0.035 | 0.087 | 0.312 |
| vegetation | 0.001 | 0.001 | 0.002 | 0.004 | 0.011 |
| mountains | 0.002 | 0.001 | 0.002 | 0.002 | 0.002 |
| towns | 0.136 | 0.129 | 0.156 | 0.152 | 0.186 |
| landfill (per chunk) | 0.031 | 0.033 | 0.033 | 0.042 | 0.240 |
| tunks generated | 110 | 150 | 114 | 86 | 59 |

- All tunk maps in the run: **~127ms** (towns 76, heights 34, biomes 15). Landfill: 209ms. Each step took 24-26s to
  settle (meshes and lights on llvmpipe): maps are under 1% of it.
- Per sample: heights ~1.2µs, biomes ~0.4µs. A fixed ~10µs a tunk in each of biomes and heights is
  `get_biome_climates` (8 candidates × biomes × 2 perlin octave noises), worked out again every call.
- **Towns cost ~0.13ms a tunk whatever its LOD** (`highways_begin`, region scans), 60% of all map time, at LOD 0
  12× the biomes and heights together.
- Landfill's LOD 0-3 cost is flat (~0.03ms a chunk): fixed setup (ores scan, `terrain_heights_begin` with its
  climates), not samples.
- Refinement would save only the samples a LOD upgrade throws away: 38·1 + 30·4 + 22·16 + 14·64 = 1406 samples ×
  ~1.6µs ≈ **2ms of the run's 127ms**.

## Layouts compared

**Quadtree of samples per tunk** (reusing the octree's `{ ptr, value }` node):
- The octree code (collections/octrees, ~2.5k lines) is 8 children and `byte3` throughout (`octree_length`,
  `octree_positions`, `byte3_octree_array_index`): only the node struct would be shared, every walk would be new code.
- Heights are noise: almost no node collapses. 341 nodes × 16 bytes ≈ 5.4KB a tunk against 256 bytes flat.
- Every reader changes from an index to a tree walk per column.
- Wins only the ~2ms above.

**Mip chain of flat arrays** (each level `2^l` a side, level `l+1`'s even samples are level `l`'s):
- The current array is exactly one level of it. To refine L → L+1: copy the old samples to the even indices,
  compute the other 3/4. Biomes, base heights and vegetation are pure functions of the column, so this is exact;
  mountains is per column too (run it on the new samples only, its multiply isn't idempotent); towns run again on
  the whole level (roads and homes depend on the column size).
- Keeping every level (4/3 the bytes) isn't needed: readers want only the tunk's own LOD.
- ~40 lines, same ~2ms win.

**Keep the flat array as it is** (recommended): it already is the coarse-only, by-LOD layout the TODO asks for.

## Recommendation, in small steps (each with a test)

1. **One sampling helper.** `tunk_map_index(lod, column)` (and the column's global position), used by every reader
   above instead of each working out `length`, `hmultiplier` and the index. Test: landfill_refine, vegetation_chunks,
   town_fixture_maps pass unchanged.
2. **Climates once a terrain.** Keep `BiomeClimates` (and the frequencies) on the terrain, set when its realm's
   biomes are set; `terrain_heights_begin` and `biome_map_system` read it. Saves ~20µs a tunk and ~10µs a landfill
   chunk (~50ms of this run, more than refinement's 2ms). Test: biome_heights, biome_map pass; a new one that two
   tunks' heights at a shared edge agree.
3. **Towns skip early.** `town_map_system` checks the region has towns and no highway is near before
   `highways_begin` (cache the region's highway box), else ends its `GenerateTowns`. For tunks far from towns:
   up to ~70ms of this run. Test: town_fixture_maps, a tunk with no town gets an all-zero `TownMap`.
4. **Optional, later: refine on upgrade.** When `TunkLod` goes from L to L+1 only, biomes/heights/vegetation keep
   the old samples at even indices and fill the rest; mountains on the new ones; towns redo the level. Test: a tunk
   refined L → L+1 has the same maps as one made at L+1. Only worth it if step 2-3 numbers show maps matter.
5. Remove the dead quadtree stubs (chunks2/com/height_map.c, the empty mcr/quadtree.c, the TODOs) once this is agreed. chunks2
   itself (`Chunk2`, unused prefab) is not touched here.

## Risks

- Refinement (4) must give the same values as a fresh build, or a tunk shows seams against a neighbour built at the
  other LOD; its test compares the two.
- Mountains and towns write into `HeightMap` after the heights pass: any refinement that skips them leaves wrong
  heights.
- Landfill and vegetation log and fix a chunk depth that differs from `TunkLod`: the helper (1) must keep that
  behaviour, the maps are only valid at `TunkLod`.
- Numbers are one seeded run on llvmpipe; map systems are cpu only, so they should hold on the gpu, but re-measure
  after 2 and 3.
- bsh/tst.sh appends `--tiny` after a user's `--far` unless `--stress` is given, so `perf_stream --far 10` ran at far 3;
  these numbers used `--stress --far 10`.
