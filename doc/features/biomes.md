# Biomes

How a realm's biomes are made and where they lie. Each realm has its own, 12 to 18 of them, from its seed.

## Its blocks

- The natural blocks are the realm's, made in families (gam/zoxel/blocks/sys/families.c): 14 grounds, 12 stones, 8 sands, 10
  trees, snows, ices and roads. Each has a seed, a colour from the realm's theme and the climate it suits (`BlockClimate`)
- A ground is its soil and what grows on it, a tree its wood and leaves: `BlockFamilyLink` leads to the one they come with
- Under 255 blocks a realm (`BlockIndex` is a byte), about 167 now

## Made and picked

- `biomes_realm_spawn_system` (gam/zoxel/world/sys/biomes.c) makes them once the realm's blocks are numbered, their climates spread as
  evenly as any count can be (`climate_spread`)
- `biome_from_climate` (src/biomes/fun/generate.c): how green, bare, wooded and hilly one is, from its climate and seed
- `biome_pick_blocks` (src/biomes/fun/pick.c): one block of each family, the nearest its climate, less likely the more biomes
  have it, the seed between those as good. No two biomes have the same ground and stone
- It links its picks (`BlockLinks`). Terrain, plants and towns read them by tag (`biome_block_index`)
- Its sky is a hue of the realm's theme, far from its grass's so they stand apart

## Where they lie

- A climate is degrees (about -20 to 45) and moisture (0 to 100%) in data, 0 to 1 each as it's worked with (`climate_real`,
  `climate_unit`). A continent has a map of each (src/continents/fun/climate.c), a region a finer one
- A column is the biome whose `BiomeClimate` is nearest (src/biomes/fun/blend.c), heights blending over the edges
- `bash bsh/tool.sh maps --regions 16` draws them, `--view` takes pictures from the ground under each one's sky

Tests: realm_biomes (their blocks, counts and covers), biome_map, biome_heights, continent_climate.
