# World simulation

A plan (2026-12-22), still being worked out, no step of it a task yet; roads would come first, homes and towns later. A
world that grows by itself as in Dwarf Fortress, simulated by level of detail: many years at the region level first, and
edits to blocks once it's near.

**Contents:** [Levels](#levels) · [Far: regions, by the year](#far-regions-by-the-year) · [Near: blocks](#near-blocks) · [While playing](#while-playing) · [Steps](#steps) · [Open](#open)

## Levels

One simulation, its detail by distance: `SimulationLod`, 0 full, a step up half the detail. Built (2026-12-22):

- tunks: the land's maps made by it
- regions: 0 the player's and those next to it, one coarser each time the distance doubles (terrains/voxel/sys/region_lods.c)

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

Each is an entity, a child of the one above, made from its parent's seed only when it's needed: a galaxy is a few points
until someone looks closer.

Each level has its own scale of lod: its `SimulationLod` counts distance in its own size, tunks in tunks, regions in
regions (built), then continents in continents, planets in planets. 0 is the one the player is in, opened into the level
under it; the others stay a few numbers.

A level only reads the one above it. What happens near is told upwards as numbers (a town lost 12 people, a bridge
fell), never as blocks.

## Far: regions, by the year

At a realm's creation, before any chunk or player:

1. land: heights, water, biomes and resources at the points
2. sites founded where the land feeds people
3. each year: food and trade grow a site or shrink it, a full one sends settlers out, an empty one is a ruin
4. each trip wears its links, worn links are easier: path, road, highway; a rich busy link gets a bridge or a tunnel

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

1. the points and sites over years, as data and a picture each few years, no blocks
2. paths worn by trips, roads and highways from them
3. regions read their towns and roads from it, in place of today's placing and lattice
4. what the simulation did applied to changed chunks since their time, and players' changes told to their regions
5. the world steps on while playing
6. more to simulate: ruins, factions, wars, families, goods

The simulation runs without a game: no player, chunks or drawing, so tests run years of it on their own. They assert
data: the same seed gives the same history, every road's ends are sites, a changed chunk keeps its changes and gets what was
done since on top.

## Open

- a cube world's size: 8192 blocks a face is what was timed
- the graph over a cube's edges and corners, and terrain there: worlds are flat and endless today
- endless realms: a patch simulated at a time, the crossings between patches fixed by the seed
- how fast the world's years pass while playing
- where the time goes: the realm has it now, though it is the place's rather than the data's
