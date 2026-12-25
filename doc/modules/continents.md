# Continents

The level over regions: a continent is continent_dividor x continent_dividor regions, a cell of its maps one region.
Found under a terrain by its position (`ContinentLinks`), made from the world's seed as regions near it stream in
(`src/terrains/voxel/sys/area_stream.c`). The first is round the world's middle, its land runs on into the next.

## Components

| Component | What it holds |
|---|---|
| `Continent` | tag, a continent's entity |
| `ContinentLink` | tag, nf_link: a region to the continent it's in |
| `ContinentPosition` | int2, a region's cell in its continent |
| `ContinentLinks` | hashmap int2, a terrain's, by their positions |
| `LandMap` | packed quadtree, how high the land lies, the sea at continent_sea_level |
| `UpliftMap` | packed quadtree, how hard its plates close there, or part (continent_uplift_still neither) |
| `TemperatureMap` | packed quadtree, its climate; a region's own too, finer (biomes/sys/climate_maps.c) |
| `HumidityMap` | packed quadtree |
| `LandPlate` | tag, a plate, its continent's child: a piece of ground moving one way |
| `PlatePosition` | float2, in its continent's cells |
| `PlateDrift` | float2, the way it moves, 1 at the fastest |
| `PlateHeight` | byte, as a LandMap's |
| `GeneratePlates` | tag event, a continent's plates to spawn, then its maps to make: its work |
| `GenerateLand` | tag event |

## Systems and events

| Name | File | What it does |
|---|---|---|
| `continent_plates_system` | `sys/plates.c` | spawn: plans a continent's plates from its seed and spawns them |
| `continent_plates_generate_event` | `sys/plates.c` | on add of GeneratePlates, begins a continent's work |
| `continent_land_system` | `sys/land.c` | update: a continent's maps — its plates and those round it, its land from them, its climate from the land up the wind of each cell |
| `continent_land_generate_event` | `sys/land.c` | on add of GenerateLand, begins a continent's work |

## Functions others use

- `continent_area_read` (fun/read.c): src/towns/fun/portal_pairs.c, src/towns/fun/settled.c
- `continent_blend` (fun/read.c): src/biomes/fun/climate.c, src/heights/fun/land.c
- `continent_climate_read` (fun/read.c): src/biomes/fun/climate.c
- `continent_corner` (fun/read.c): src/biomes/fun/climate.c, src/heights/fun/land.c
- `continent_first_region` (fun/positions.c): src/heights/tst/_.c, src/terrains/voxel/sys/area_stream.c
- `continent_ground_read` (fun/read.c): src/mountains/sys/spawn.c
- `continent_land_read` (fun/read.c): src/heights/fun/land.c, src/towns/dbg/portals_map.c, src/towns/fun/settled.c, src/towns/tst/settled.c
- `region_position_to_continent_position` (fun/positions.c): src/terrains/voxel/sys/area_stream.c

## Tests

- `continent_positions`: a region's continent and its cell in it, the first continent round the world's middle
- `continent_land`: what the seeds' continents have: dry land where the world starts, some more land and some more sea, the next one's land running on from theirs
- `continent_climate`: mild middle unless high, a warm side and a cold one running on into the next, high land colder, a coast facing the wind wet, land far in dry, behind high land drier
- `continent_area`: a square of regions read at once (continent_area_read) says of each what it does read alone: ground and climate, none of their continents made
- `continent_maps`: a continent's entity ends with its plates as children and its maps the same as its seed makes
- `continent_blend`: the bilinear read of a cell's 4 corners and the corner a column lies in
