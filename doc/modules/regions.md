# Regions

A world has many regions, a grid of them over the tunks: `region_dividor` (32) tunks along one side of one. Regions hold
the towns, highways, mountains and dungeons: placement zones are seeded areas claimed inside a region, then each tunk's
map draws the parts that fall in it. The same seed places the same.

## Components
| Component | Holds |
|---|---|
| `Region` | a tag on a region entity |
| `RegionLink` | a link naming a region; a tunk names its region, read in `region_tunk_begin` |
| `RegionPosition` | int2, a region's position |
| `RegionSize` | int2, a region's size |
| `RegionLinks` | a hashmap, region positions (int2) to region entities |
| `PlacementZone` | a tag, an area placed in a region (`fun/zones.c`): a circle (`Radius`) or a rect (`ZoneSize`) |
| `ZoneSize` | byte2, a rect zone's size |

## Systems and events
None registered: `zox_systems_regions` (sys/_.c) is empty and the module's one system, `region_spawn_system`
(sys/stream.c), is commented out. There is no eve/ folder.

## Functions others use
| Function | What | Used by |
|---|---|---|
| `tunk_position_to_region_position` | a tunk column to its region position (`floor_div` by `region_dividor`) | src/terrains/voxel/sys/area_stream.c |
| `region_position_to_block_position` | a region position to its block position | src/terrains/voxel/sys/area_stream.c |
| `block_position_to_region_position` | a block position to its region position | src/towns/fun/highways.c, src/towns/dbg/maps_plan.c, src/towns/dbg/maps_slice.c |
| `region_simulation_lod` | a region's `SimulationLod` by its distance in regions from the closest streamer: 0 its own and those next to it, one coarser each time the distance doubles | src/terrains/voxel/sys/area_stream.c |
| `region_place_rect` | a rect zone inside a region's padding, apart from earlier rects and the circles it avoids | src/towns/sys/homes.c |
| `region_zones_find` | a region's placed zones, whoever placed them | src/caves/sys/spawn.c, src/dungeons/sys/spawn.c, src/mountains/sys/spawn.c, src/towns/sys/spawn.c, src/dungeons/tst/spawn.c |
| `region_zones_place_circle` | a new circle zone apart from the other circles | src/mountains/sys/spawn.c |
| `region_zones_place_rect` | a new rect zone apart from every rect and circle | src/caves/sys/spawn.c, src/dungeons/sys/spawn.c, src/towns/sys/spawn.c |
| `region_tunk_begin` | a tunk's view of its region: its region and sizes, 0 if the region is still generating | src/mountains/sys/maps.c, src/towns/sys/maps.c, src/towns/tst/town_maps.c, gam/zoxel/world/tst/towns/town_maps.c, gam/zoxel/world/tst/towns/town_furniture.c |
| `region_tunk_global` | a map column's position in blocks | src/mountains/sys/maps.c, src/towns/sys/maps.c, src/towns/tst/town_maps.c, gam/zoxel/world/tst/towns/town_maps.c, gam/zoxel/world/tst/towns/town_furniture.c |
| `region_tunk_range` | the map columns (from, to) whose blocks are in low to high | src/towns/fun/highways.c |
| `region_tunk_box` | the map columns a thing's box covers, so it only touches its own | src/mountains/sys/maps.c, src/towns/sys/maps.c |

## Tests
- `region_place`: circles placed inside a region, none outside, no pair overlapping, the same seed places the same;
  rects inside the region less its padding, none overlapping each other or the circles they avoid
- `region_place_prior`: rects placed after earlier ones avoid them, and a failed try leaves no gap: only placed rects count
- `region_zones`: generated circle and rect zones stay attached to their region and never overlap