# Mountains

Big hills over the land, placed in regions. A world has many regions, made of tunks and chunks; a region has towns,
highways, mountains and dungeons. Mountains use regions, tunks and chunks to exist. It imports core, blocks, regions,
tunks, heights and vegetation around it, and has one switch: `zox_disable_mountains` (the test level sets it, no
mountains). Mountain types are constants: `zox_mountain_type_hill` 0, `_peak` 1, `_end` 2.

## Components
| Name | Holds |
|---|---|
| `Mountain` | tag |
| `MountainType` | byte: hill, peak or end |
| `GenerateMountains` | tag: a region's mountains to place (`sys/spawn.c`), a tunk's to draw (`sys/maps.c`) |

## Systems and events
| Name | File | What it does |
|---|---|---|
| `region_mountain_system` | `sys/spawn.c` | places a region's mountains: where plates close they stand close and tall as a range, elsewhere a lone hill or peak now and then, each a circle zone that avoids the region's lakes and never cuts the world's top |
| `region_mountains_generate_event` | `sys/spawn.c` | a region starts generating: its mountains are work to do |
| `mountain_map_system` | `sys/maps.c` | adds the region's mountains to a tunk's height and vegetation maps; the middle third of a mountain grows nothing |
| `tunk_mountains_generate_event` | `sys/maps.c` | a tunk starts generating: its mountains are work to do |

## Functions others use
| Name | Used by |
|---|---|
| `mountain_shape_of`, `mountain_ground_at` (`fun/_.c`) | `src/towns/dbg/maps_plan.c`, `src/towns/dbg/maps_regions.c`: the debug maps tools (`--maps`, `--maps-regions`) read a mountain's shape to draw what it adds to the land |

## Tests
| Name | What it checks |
|---|---|
| `mountain_vegetation` | a mountain's middle third is cleared of vegetation (`mountain_clears_vegetation`) |
| `mountain_shape` | a mountain's shape (`mountain_ground_at`): the ground outside it as it was, its middle as high as it says, a peak's top small and not a plateau, its sides not a perfect cone (gullies) |
