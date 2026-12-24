# Vegetation

What grows where. A tunk's `VegetationMap` says what grows in each of its columns, from its biome's chances (TreeChance,
DirtChance, GrassChance, WeedsChance, FlowerChance); the chunk system then draws those into the terrain chunks. The chances
are the biome's data, not this module's.

## Components

- `VegetationMap`: a packed quadtree (com/_.c), a tunk's map of what grows in each column.
- `GenerateVegetation`: a tag (com/_.c), work for its system: a tunk's vegetation map to make (sys/maps.c) or a terrain
  chunk's plants (sys/chunks.c), removed when done.

## Systems and events

| Name | Registered | Does |
|---|---|---|
| `vegetation_map_system` | zoxp_update (sys/_.c) | fills a tunk's `VegetationMap` from its `BiomeMap`: per cell the biome's TreeChance makes a tree (`is_tree_at`), else its ground cover (`get_ground_cover`); skipped while `zox_disable_vegetation` |
| `tunk_vegetation_generate_event` | zox_on_add (sys/_.c) | on a tunk generating, sets `GenerateVegetation` to begin its map |
| `vegetation_chunk3_system` | zoxp_octree_write (sys/_.c) | draws a chunk's plants into its voxels, top chunks only, after landfill and caves: skips lake dips, dirt, heights outside the grass and stone band, cave mouths; weeds, trees, flowers, soil under non-tree plants; counts `GenerateCounter` down |
| `chunk_vegetation_generate_event` | zox_on_add (sys/_.c) | on a terrain chunk generating (not loaded), sets `GenerateVegetation` to begin its plants |

## Functions others use

None: fun/_.c is used only inside src/vegetation (sys/maps.c draws the map,
sys/chunks.c draws the plants, tst checks both).

## Tests

- `vegetation_trees` (tst/_.c): trees are spaced apart in a jittered grid, at least 5 blocks apart, never touching; a
  canopy stays inside its cell; trees a cell near the biome's chance; the same seed, the same trees.
- `vegetation_cover` (tst/_.c): ground cover follows a biome's shares, tall grass grows in clumps with open grass between.
- `vegetation_chunks` (tst/vegetation_chunks.c): a tunk's vegetation drawn into its chunks stacked vertically; a tree
  crossing the chunk above, weeds, flowers, nothing on cave-opened ground; both chunks' `GenerateCounter` counts down.
- `vegetation_across` (tst/vegetation_across.c): a tree crossing two chunks stacked vertically is drawn whole, each chunk
  draws its part, nothing twice.