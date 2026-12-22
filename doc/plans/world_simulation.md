# World simulation

A plan (2026-12-22), still being worked out, no step of it a task yet; roads would come first, homes and towns later. A
world that grows by itself as in Dwarf Fortress, simulated by level of detail: many years at the region level first, and
edits to blocks once it's near.

**Contents:** [Levels](#levels) · [Far: regions, by the year](#far-regions-by-the-year) · [Near: blocks](#near-blocks) · [While playing](#while-playing) · [Steps](#steps) · [Open](#open)

## Levels

One simulation, its detail by distance: `SimulationLod`, 0 full, a step up half the detail. Built (2026-12-22):

- tunks: the land's maps made by it
- regions: 0 the player's and those next to it, one coarser each time the distance doubles (terrains/voxel/sys/region_stream.c)

The realm has the time (its `ClockTime`), regions have none of their own: what simulates a region runs by the realm's, less
often the coarser its lod. Nothing does yet.

A realm is the data: items, skills, biomes, blocks, the rules. A universe is the place, made from a realm's data: the map,
and all of space in it (2026-12-22). Every planet in it shares that data, each its own seed and mix of it.

The levels of the place, top down (idea, 2026-12-22): universe, galaxy, star system, planet, continent, region, then the
ones there are. Steps of time are guesses.

| Level | Today | Step | Holds | Changes |
|---|---|---|---|---|
| universe | none, a terrain is right under its realm | never | its seed, its galaxies | |
| galaxy | none | an age | its stars, who rules where | realms known, empires |
| star system | none, its suns are the realm's | a year | its planets and their orbits | travel, trade between planets |
| planet | the terrain, flat and endless | a year | a cube's six faces: climate, seas, continents | peoples spread, ages |
| continent | none | a year | points 64 blocks apart: land, water, resources, wear of the paths | towns founded, grown, left; which paths are roads |
| region | regions | when something in it changed | its towns' size and age, roads' ways, ruins | the plan its tunks are drawn from |
| tunk, chunk | the same | live, near a player | the land's maps, blocks | blocks placed and taken by the people there |

A continent is a mega region with its own landmarks, a planet above it (2026-12-22). It is 32 x 32 regions, as a
region is 32 x 32 tunks, so a cell of its 32 x 32 maps is a region (16,384 blocks, a setting).
Ideas: sea between them; it decides its coast, its mountain range, its great rivers and its climate, regions fill them in;
one or two landmarks seen from far off that no other has; its own mix of biomes and style of towns.

On a planet the levels are flat, as now: continents, regions, tunks and chunks are all right under the terrain, each found by its
position (`RegionLinks`), each a coarser version of the same land. A region's continent is its position divided. From the planet
up each is a child of the one above. All are made from the seed only when needed: a galaxy is a few points until someone
looks closer.

Each level has its own scale of lod: its `SimulationLod` counts distance in its own size, tunks in tunks, regions in
regions (built), then continents in continents, planets in planets. 0 is the one the player is in, opened into the level
under it; the others stay a few numbers.

The land's shapes (ranges, rivers, cliffs, hollows) are decided by the levels, none picked by hand or by a setting
(2026-12-23): a continent causes ranges and river basins, a region's climate and height decide how they wear, tunks and
chunks draw it.

A level only reads the one above it. What happens near is told upwards as numbers (a town lost 12 people, a bridge
fell), never as blocks.

## Far: regions, by the year

At a realm's creation, before any chunk or player. The map starts empty: only land, its resources and a few groups of
settlers. No town is placed, history grows them all, so each is where it is, and as big as it is, for a reason
(2026-12-22):

1. land: heights, water, biomes and resources (food, wood, stone, ore) at the points
2. settlers: a few groups come in at the coast or an edge, with some food and tools. Each looks at the land it can reach
   and settles where food, water and wood are close, then stone and ore
3. each year: a site grows by the food and goods it can reach or shrinks when they run out, a full one sends settlers out,
   an empty one is a ruin
4. a town grows outward from its first homes and well, along the paths used most: fields, a market where paths meet, walls
   once it has something worth taking. What is round it makes its kind: a mine, a port, a farm town, a crossroads
5. each trip wears its links, worn links are easier: path, road, highway; a rich busy link gets a bridge or a tunnel
6. what happened is kept as a few lines a site (founded, by whom, grown, burnt, left), for its people and quests to tell

How many settlers, how rich the land is and how many years run are settings: few years is a young wild world, many an old
one with ruins.

Costs so far (a prototype, [highways.md](highways.md#measured)): the points of 16 x 16 regions made in 3ms and 64 KB,
1000 trips between near towns 38ms, with no mountains or town walls in it. A year's own cost isn't measured.

## Near: blocks

One living world: what a player changes is part of it, and the simulation builds on top of that (2026-12-22). Their
changes aren't kept apart and put back over a world made again.

- a changed chunk is saved as it is, as now, with the realm's time it was last at (new)
- a region keeps what the simulation did in it, each with the realm's time: road laid, home built, home burnt
- a changed chunk loaded again gets what was done since its time, in order, as block edits on what's there, the way a
  player's go. A chunk never changed is made from its region as it is now
- each is worked out on the land as it is: a road meets the ground a player dug or raised, joins their road, crosses
  their bridge
- so what a player changes is told upwards: the tunk's heights and what was built, to its region, for the simulation to
  plan with

## While playing

- near: people build and break block by block, and the event is noted when it's done
- far: the world steps on at its own slow rate, a few sites a frame, on workers, as tagged systems
- a player's own acts count: a bridge they build makes its link cheaper, so trips begin to use it

## Steps

Each is seen on `bash bsh/tool.sh maps` before the next.

1. an empty map with resources and settlers, its sites over years, as data and a picture each few years, no blocks
2. paths worn by trips, roads and highways from them
3. regions read their towns and roads from it, in place of today's placing and lattice
4. what the simulation did applied to changed chunks since their time, and players' changes told to their regions
5. the world steps on while playing
6. more to simulate: ruins, factions, wars, families, goods

The simulation runs without a game: no player, chunks or drawing, so tests run years of it on their own. They assert
data: the same seed gives the same history, every road's ends are sites, a changed chunk keeps its changes and gets what was
done since on top.

## Open

- a cube world's size, likely a realm setting: around a planet at a walk (2.9 blocks a second) is 48 minutes for 2048 blocks a
  face, 1.6 hours for 4096, 3.2 for 8192 (what was timed). A continent is 16,384, so a planet's
  face is likely 32,768 (13 hours round at a walk), a moon one small continent. Distances are for mounts, trains and
  teleporters: a train line a busy road between trading towns, upgraded
- the graph over a cube's edges and corners, and terrain there: worlds are flat and endless today
- endless realms: a patch simulated at a time, the crossings between patches fixed by the seed
- how fast the world's years pass while playing
- a planet's time (idea, 2026-12-22): its spin gives the day (`DayLength`, 20 minutes now, the sun's), its orbit the year and
  seasons, its tilt how strong they are, moons the same a level down, each planet its own. Set by what feels good in a
  play session, not by physics: a day 20 to 40 minutes, a year 8 to 12 days. All from the one clock, so it saves and skips ahead
- where the time goes: the realm has it now, though it is the place's rather than the data's
