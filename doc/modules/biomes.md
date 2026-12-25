# Biomes

What a place is: which biome a column belongs to, and what comes from it — blocks, colors, monsters, the sky. Biomes
spreads climates over regions, decides each column's biome by its nearest climate center, and blends terrain heights
across biome edges. The biomes themselves are data: a realm's `BiomeData` presets, never hard coded.

## Components
| What | Kind | Says |
|---|---|---|
| `Biome` | tag | a biome: its name, `Seed`, `BiomeSkyColor`, its chances (`DirtChance`, `GrassChance`, `WeedsChance`, `TreeChance`, `FlowerChance`, `BiomeHeightFrequency`), its `BiomeClimate` and its `BlockLinks` |
| `BiomeClimate` | float2 | what a biome likes: degrees, moisture (a percent). A column is the nearest one's |
| `BiomeSkyColor` | color | the biome's sky, top and bottom |
| `BiomeLinks` | entities | the realm's biomes, in order; games add to it (`add_to_BiomeLinks`) |
| `GenerateBiomes`, `GenerateClimate` | tag | work to do: a tunk's biome map, a realm's biomes, a region's climate maps |
| `BiomeLink`, `BiomeLinker` | tag | follow the biome underfoot: the streamer's link, a camera's sky |

A tunk's biome map is `BiomeMap`, a packed quadtree owned by tunks, filled here by `biome_map_system`.

## Systems and events
| Name | When | What |
|---|---|---|
| `biome_map_system` | update | makes a tunk's `BiomeMap`: drawn as a square, then refined down to its columns; nothing when `zox_disable_biomes` |
| `tunk_biomes_generate_event` | on add | starts the `GenerateBiomes` work for a tunk's map |
| `region_climate_system` | update | fills the region's `TemperatureMap` and `HumidityMap` from its terrain's climate, then removes `GenerateClimate` |
| `region_climate_event` | observer | adds `GenerateClimate` when a region's climate is asked for |
| `biome_link_system` | cleanup | links the streamer's `TunkLink` and `BiomeLink` to the biome at its position, and blends the sky from `BiomeSkyColor` |

## Functions others use
- `get_biome_index`, `get_biome_index_at`: the nearest biome's index for a place (heights, towns, vegetation)
- `biome_from_climate`, `biome_pick_blocks`: make a biome for a climate and pick its blocks (gam)
- `biome_climate_distance`, `climate_unit`: how far two climates are; 0–1 climate as degrees and percent
- `get_biome_climates`: a realm's biomes' climates, one per biome
- `made_BiomeMap`, `from_array_BiomeMap`, `getv_BiomeMap`: the tunk's map, made and read (heights, towns)
- `zox_disable_biomes` skips all of it, `zox_biome_override` forces one biome, `zox_biome_blend` is how far a column's
  height blends across an edge, `zox_biomes_max` caps a realm's biomes

## Tests
`biome_heights` blends heights across biome edges with no raises; `biome_map` checks each column is its nearest biome's,
all biomes appear and the same seed gives the same map; `biome_nearest` picks the nearest center, ties give the first;
`climate_units` round trips degrees and percent within 0.0001; `climate_spread` spreads climates in range, no shared
ones, all quarters used. Run with `bash bsh/tst.sh <name>`.
