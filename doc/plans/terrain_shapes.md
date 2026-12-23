# Terrain shapes: land made by causes, layer by layer

Steps approved 2026-12-23 ([world.md](../todo/world.md)), nothing landed yet. Nobody picks a shape: each is what the layer above it leads to. Shape code was
prototyped on the `terrain-shapes` branch; the layers that would drive it (continent, rock) are not built.

**Contents:** [Layers](#layers) · [The continent](#the-continents-data-and-systems) · [What causes each shape](#what-causes-each-shape) · [Rules in the realm](#rules-in-the-realm) · [Order of building](#order-of-building) · [Costs](#costs) · [What the prototypes show](#what-the-prototypes-show) · [Who reads a height](#who-reads-a-height) · [Landmarks](#landmarks) · [Limits](#limits) · [Open questions](#open-questions) · [Sources](#sources)

## Layers

A level only reads the one above it. Each is made from its parent and the seed, in any order.

| Level | Cells | Reads | Works out |
|---|---|---|---|
| continent | 32 x 32, a region each (512 blocks) | its seed | plates, then: base height, coast, uplift, rock, temperature, moisture, rivers' basins |
| region | 32 x 32, a tunk each (16 blocks) | the continent's cell and the 8 round it | slope, crests, rivers' branches, rock or soil |
| tunk | 16 x 16, a block each | its region | the height, ledges, banks, sand, how deep hollows go |
| chunk | blocks | its tunk | blocks: water, hollows, arches |

- **The prototype's 4 x 4 region area goes, and nothing replaces it.** It stood in for a continent. Its river planner works
  on 32 x 32 points, which is both a continent's map and a region's, so the same code runs once on each: great rivers on
  the continent, branches in the region.
- **Regions agree at their edges without reading each other.** Where a crest or a river crosses from cell to cell is worked
  out from those two continent cells: the place, the water's level, the width. Both regions get the same answer. Branches
  drain away from the edge, as they do now at an area's.
- **Plates:** a few seeded points a continent, each land or sea, with a drift. A cell belongs to the nearest. At a border the
  two drifts say if they close, part or slide past, and how fast.
- **Climate:** warm to cold across the planet and with height. Rain is carried by one wind from the sea and falls on rising
  ground, so land behind a range is dry.
- Today temperature and moisture are noises a column works out alone, not values a region holds. They would move up to
  the continent, and biomes would read them there.

## The continent's data and systems

Decided 2026-12-23: continents join, land runs on from one into the next as every level is connected. A continent plans the
plates of the 8 round it too, from the world's seed and their positions alone, so it needs none of them there. How much is
land is each one's own share, a sea with islands to nearly all land. (Sea all round each was tried first, the grid showed.)

| Data | On | What |
|---|---|---|
| `Seed`, `ContinentPosition`, `SimulationLod` | continent (built) | who it is |
| `LandPlate`, `PlatePosition`, `PlateDrift`, `PlateHeight` | a child each, 5 to 8 | a point in its cells, the way and speed it moves, how high it lies: under the sea's level it is a sea plate |
| `LandMap` | continent | base height, 32 x 32 bytes, a packed quadtree. The coast is where it crosses the sea's level, no map of its own |
| `UpliftMap` | continent | the same size, 128 still, over it closing, under it parting |
| `ContinentLink` | region (built) | its continent |

| System | Runs on | Does |
|---|---|---|
| `continent_plates_generate_event` | core `Generating` added to a `Continent` | adds its two work tags, counted (`generate_steps_begin`) |
| `continent_plates_system` | `GeneratePlates` | spawns the plates from its seed |
| `continent_land_system` | `GenerateLand` | each cell: the plates round it by how near they are, how fast each two close, then both maps. Worker threads, once a continent |
| `height_map_system` | its tunks | a column's land blended from the 4 cells round it (`continent_land_read`), lifting or sinking its biome's noise. A continent still `Generating`, or not there, is planned from the seed: the same byte, so nothing waits |

- `terrain_height_at` is the one place a height is read, so towns, roads, dungeons and the maps tool follow with no change.
- The grid moves half a continent, so the world's middle is the middle of continent 0, not its corner in the sea, and its
  middle plate is always land: a new game starts there.
- Both maps are made whole at any lod: 2 KB at most.
- Later steps read the same data: ranges stand on the plates' borders where uplift is high, climate reads the land's
  height and how far the sea is, rivers run down it.
- Climate (step 2, built): a cell's warmth is half a wave across the continent, less height, plus noise. Its rain walks 12 cells
  up the wind, filling over sea and emptying over land, faster where that rises. The realm's biomes are matched to it.

## What causes each shape

| Shape | Cause | Now |
|---|---|---|
| Plain | inside a plate, nothing closing: little uplift, soil lies deep | today's land, by noise |
| Range | two plates close: a crest along the border, higher the faster | shape built, placed by dice |
| Pass | soft rock on a crest, or an older river cut through it | every 4th point or so of a crest |
| Broken high ground | plates slide past, or a range is old: the noise ridges, low and wide | shape built, placed by noise |
| Lone peak, crater | a sea plate goes under land: cones in a row inland. A crater holds a lake where it is wet | not built; the reshaped circle is a start |
| Rift, long lake | plates part | not built |
| Cliff | steep, hard rock, dry. Rain wears it round | by moisture and height, no rock yet |
| River | rain over the land draining to it passes an amount: wet land has many, dry land a few from far off | built from the drainage, but rain is the same everywhere |
| Gorge | a river crosses rising ground. Dry keeps its walls steep, wet opens it to a valley | the cut is built, its walls are not by climate |
| Lake | a dip in wet land the rivers do not drain | by dice |
| Hollow | hard rock over soft, on a cliff or a river's outer bend | under a ledge by a noise, no rock yet |
| Arch | a river's bend or the sea wears through a thin wall of hard rock | built, on rivers, by dice |
| Beach, sea cliff | the coast: soft rock lies down, hard rock stands | beach only, by height |
| Dune | dry, flat, soft rock near, lines across the wind | not built |
| Snow | temperature less height | by height alone |

Ways marked weak as a menu:

- **Noise ridges come back** as the look of old or sheared high ground. They need no plan, only an amount from the continent.
- **Reshaped circles come back** only as single cones. As ranges they stay round hills.
- **Noise rivers stay out.** Nothing causes a river that has no source, no mouth and does not know which way is down.

## Rules in the realm

- The engine has the makers (crest, ridges, ledges, channel, hollow, arch, cone, dune) and the maps. It has no thresholds.
- The realm has its **rocks**: hardness, block, the sand it wears to. And its **land rules**: a layer's value, where it starts
  to count, where it counts whole, and the maker it feeds. A maker's amount is its rules multiplied.
- So "cliffs where it is dry" is a rule from moisture 0.56 down to 0.47 feeding ledges. A realm of sand or ice has other rules.
- The prototype's numbers in `src/heights/set/_.c` become the first realm's rules and the makers' sizes.
- `--land-mountains`, `--land-rivers`, `--land-overhangs` and `--land-levels` are debug switches to see one shape alone. The
  finished design needs none.

## Order of building

Decided 2026-12-24: old saves need not keep their land, a seed may make another world after each step.

Each step lands alone and the land is whole after it. Costs marked ~ are guesses, the others measured at full detail ([Costs](#costs)).

| | Step | Gives | Ready | Cost |
|---|---|---|---|---|
| 1 | **Continent**: its entity, plates, base height, coast | oceans, plains and high land instead of ponds everywhere | nothing | ~1ms a continent, 4 cells blended a column |
| 2 | **Climate** on the continent, biomes read it | deserts behind ranges, snow by cold | the biome picking | ~1ms a continent; a column drops two noises |
| 3 | **Rivers**: basins on the continent, branches in the region | rivers a continent long; road bridges | planner, channel, water, bridges. Missing: crossings at region edges | 4us a tunk; 0.3ms a plan |
| 4 | **Ranges** from closing plates, ridges from sliding ones | long ranges with few passes, borders that matter | both makers. Missing: crests from borders | 31us a tunk, 4us a chunk; 0.4ms a plan |
| 5 | **Rocks and rules** in the realm | cliffs, bare rock, soil, gorges by cause | ledges by moisture | ~1 lookup a column |
| 6 | **Hollows and arches** by rock and rivers | worn cliffs, landmarks | both makers | 7us a chunk |
| 7 | Lakes in dips, dunes, sea cliffs, cones | the rest of the table | lakes' bowls | not known |
| 8 | **Taller land, and a far layer** drawn from the continent's and regions' maps | ranges on the skyline | `--vertical 6 --land-levels 3` shows it | about twice the chunks up and down |

Step 1 changes the most and shows the least by itself, but everything after it reads it.

## Costs

Release build, one thread, nothing else running, 100 tunks over an area (`bash bsh/tst.sh land_cost --release`). Microseconds:

| Detail | Tunk's heights, today | all shapes | Chunk's landfill, today | all shapes |
|---|---|---|---|---|
| full | 55 | 106 | 37 | 51 |
| half | 15 | 26 | 10 | 12 |
| quarter | 5 | 8 | 7 | 8 |
| eighth | 3 | 4 | 7 | 7 |

- A full column, its tunk and 7 chunks: about 0.32ms today, 0.46ms with all of it. At the far end 0.05ms both ways. It is worker time
  while land streams in, nothing once it is there.
- A plan of 1024 points took 0.3 to 0.9ms. A region's own would cost about that, a region at a time.
- Measured on a test's one biome world: biomes that blend cost more, today as well. A frame's share in the game was not measured.
- About 900 lines of code, 850 of them in heights.

## What the prototypes show

One world, seed 1234, beside today's land. By cause: rivers follow the ground down and widen as they gather, they cut
where ground is in the way, and cliffs with hollows stand only where it is dry. By dice: where ranges, arches and lakes
are. By noise: base height, coast and climate.

- Its pictures came from a script of the prototype branch, `view_land`. The maps tool draws today's land (`bsh/tools/maps.sh --view`).
- Ranges cover about 4% of the land, noise mountains 10 to 17%, over 4 seeds.
- Rivers end in the area's widest ponds. There is no ocean to run to, which is what step 1 is for.
- At today's height a range rises about 35 blocks. It reads as a landmark near it, not from afar.

## Who reads a height

The height of a column stays **the top of the ground**. Hollows are cut under it and arches stand over it, so there is
still one height a column.

| Reader | Needs |
|---|---|
| landfill | cuts hollows, adds arches, fills rivers to their own level |
| towns, homes | nothing for hollows. Towns keep out of arches and refuse ground rising over 14 blocks |
| dungeons, caves | nothing for hollows. They don't keep out of arches yet: a mouth can open under one |
| highways | leave out a link where land stands over 8 blocks above the deck. Ground under a deck is the river's bed, so a crossing is a bridge |
| town walls | a gate for the water where a river runs under one |
| lakes | left out where a river would drain them |
| vegetation | none on rivers, bare rock or under arches |
| player and npc spawns | read blocks from the top down, so one can land on an arch |
| far lods | hollows and arches thin out as cells grow |

Towns, trade and roads can read the continent's and region's maps as they are: ground, water level, flow, what drains where.

## Landmarks

Views are 128 to 256 blocks, half a region at most, so to be seen from several regions away a landmark must be in the far
layer. One that is only a height is free there; an arch needs a mesh of its own.

| Idea | Cause | Needs |
|---|---|---|
| Giant peak | the fastest closing cell | taller land, a clear circle a region wide |
| Crater lake | an old cone in wet land | a ring in the height, a lake level of its own |
| Great arch | a great river through hard rock | the arch maker, larger |
| Mesa, lone pillar | hard rock over soft, dry, worn away round it | a height only |
| Waterfall | a river off a hard ledge | its level dropping at one point, falling water drawn |

## Limits

- The town and road maps tool colours only water under the sea's level, so rivers over it look dry there. It also takes the
  sea's height from the vertical chunks, wrong with `--land-levels`.
- Ground is a byte: 250 blocks at most.
- Now and then a single column stands as a spike where it alone reaches the next ledge.
- No core component and no phase was changed. Areas are planned by an observer as a region starts, on the main thread. A
  region's own plan can be a tagged step on workers like its towns, if tunks wait for it.

## Open questions

- [World simulation](world_simulation.md) has a continent's points 64 blocks apart, here 512. The region's maps have the finer
  ones: does the simulation read those?
- Plates or something plainer? Two slow noises could give uplift and coast, but not which side of a range is steep, nor
  cones, nor rifts.
- One wind for a planet, or by latitude?

## Sources

- [Plate local rivers](https://arxiv.org/pdf/2610.00301), the nearest to this plan
- [Rivers drained to their source](https://gist.github.com/alcatrazEscapee/8bd54572c8d3fe070d1ed92704dd6aed) in bounded parts, for Minecraft
- [Growing rivers from the coast](https://www.redblobgames.com/x/1723-procedural-river-growing/)
- [Luanti's map generators](https://github.com/luanti-org/luanti): v7 mountains and ridge rivers, valleys, carpathian. Ideas only, no code taken
- [A fast erosion filter](https://blog.runevision.com/2026/03/) and [noise derivatives](https://iquilezles.org/articles/morenoise)
- [Minecraft's terrain](https://minecraft.wiki/w/Terrain) and [Tectonic](https://modrinth.com/datapack/tectonic/changelog?page=5)
- [Landmarks and triangles in Zelda](https://gist.github.com/idbrii/e39fe96279aa1670319bfa521d907399)
- What players miss: [Vintage Story rivers](https://www.vintagestory.at/forums/topic/18299-regarding-rivers-and-world-generation/),
  [its world generation](https://www.vintagestory.at/forums/topic/15363-wolrd-gen-is-holding-back-the-game/?page=2),
  [Cube World](https://pcgamer.com/cube-worlds-infinite-fantasy-landscape-is-infinitely-boring)
