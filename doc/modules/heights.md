# Heights

A grid of heights as a shape: a tunk's height map and the ground under it. Heights makes a tunk's height map from its
biomes and its continent's land, then fills a terrain chunk's voxels up to it: stone and ores below, the biome's surface
blocks on top, water up to the sea or a lake. It uses tunks, biomes, continents, chunks3 and core.

## Components
| Name | What it holds |
|---|---|
| `GenerateHeights` | a tag, no data: a tunk's height map to make, its work (sys/maps.c) |
| `GenerateLandfill` | a tag, no data: a terrain chunk's ground to fill, its work, its first step (sys/landfill.c) |

## Systems and events
| Name | File | What it does |
|---|---|---|
| `height_map_system` | sys/maps.c | fills a tunk's `HeightMap` from the terrain's heights, nearest tunks first, once its biomes are made |
| `tunk_heights_generate_event` | sys/maps.c | a tunk starts generating: its height map becomes work to do |
| `landfill_chunk_system` | sys/landfill.c | fills a terrain chunk's voxels up to its height map: stone and ores, the biome's top blocks, water up to the sea or a lake, obsidian at the world's bottom |
| `chunk_landfill_generate_event` | sys/landfill.c | a terrain chunk starts generating, not a loaded one: its landfill becomes work to do |

## Functions others use
| Name | Who uses it |
|---|---|
| `terrain_heights_begin` | starts a terrain's height query: caves, dungeons, mountains, towns (sys and dbg), vegetation, gam/zoxel tests |
| `terrain_height_at` | a column's height: towns (homes, astar, highways, tests), caves, dungeons, mountains, gam/zoxel tests |
| `terrain_water_level_at` | a column's water level: towns (astar, highways, dbg, tests), dungeons |
| `terrain_rect_ground_low` | the lowest ground over a rect: caves (fun/plan.c), dungeons |
| `terrain_rect_dry` | whether a rect is dry: caves, towns spawn |
| `region_zones_add_lakes` | a region's lakes as placement zones, so regions keep out of them: mountains and towns spawn |
| `terrain_land_at` | a column's continent land value: towns (fun/highways.c) |
| `terrain_lake_in_cell`, `terrain_lake_dip`, `terrain_lake_level` | a lake's maths: towns tests (tst/sea.c), vegetation sys |

## Tests
- `lake_bowls`: the lake's maths alone, no world: a bowl deepest at its centre, none outside its rim, a seed's cells some
  with a lake and each lake inside its own cell (tst/lakes.c).
- `land_heights`: the land lies as its continent says: open sea all under water, high land over the plains, the same height
  whether the continent is there to read or planned from the seed (tst/_.c).
- `landfill_refine`: a chunk generated coarse then refined keeps none of its coarse voxels above its land (tst/_.c).
- `landfill_priority`: the nearest chunk is landfilled before a farther one (tst/_.c).
- `landfill_ores`: ores in the stone come in patches at their rarity, the same seed the same blocks (tst/_.c).
- `land_lift`: `terrain_land_lift` alone: the sea's land lifts under the surface, the lift never goes down, a taller world
  lifts twice as far (tst/land_lift.c).
