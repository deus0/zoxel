# World simulation

Proposal (2026-12-22), nothing built. Wanted: a world that grows by itself as in Dwarf Fortress, simulated by level of
detail: many years at the region level first, and edits to blocks once it's near.

**Contents:** [Levels](#levels) · [Far: regions, by the year](#far-regions-by-the-year) · [Near: blocks](#near-blocks) · [While playing](#while-playing) · [Steps](#steps) · [Open](#open)

## Levels

One simulation, its detail by distance. `SimulationLod` ([saves.md](saves.md)) is planned for this and not built.

| Level | Step | Holds | Changes |
|---|---|---|---|
| world | a year | points 64 blocks apart: land, water, resources, wear of the paths | sites founded, grown, left; which links are roads |
| region | when it's made, or something in it changed | its towns' size and age, roads' ways, ruins | the plan its tunks are drawn from |
| blocks | live, near a player | chunks | blocks placed and taken by the people there |

A level only reads the one above it. What happens near is told upwards as numbers (a town lost 12 people, a bridge
fell), never as blocks.

## Far: regions, by the year

At a realm's creation, before any chunk:

1. land: heights, water, biomes and resources at the points
2. sites founded where the land feeds people
3. each year: food and trade grow a site or shrink it, a full one sends settlers out, an empty one is a ruin
4. each trip wears its links, worn links are easier: path, road, highway; a rich busy link gets a bridge or a tunnel

Costs so far (a prototype, [highways.md](highways.md#measured)): the points of 16 x 16 regions made in 3ms and 64 KB,
1000 trips between near towns 38ms, with no mountains or town walls in it. A year's own cost isn't measured.

## Near: blocks

What happened is kept as a list of events on the region, each with its year (road laid, house built, house burnt).

- a chunk never saved is made from the region as it is now: no edits stored, nothing to replay
- a chunk with saved edits keeps the year it was last at. Loaded again, only the events since then are applied, as block
  edits through the same way a player's go (saves, lights and meshes follow)
- suggested: a block a player placed isn't changed by an event replayed this way

## While playing

- near: people build and break block by block, and the event is noted when it's done
- far: the world steps on at its own slow rate, a few sites a frame, on workers, as tagged systems
- a player's own acts count: a bridge they build makes its link cheaper, so trips begin to use it

## Steps

Each is seen on `bash bsh/tool.sh maps` before the next.

1. the points and sites over years, as data and a picture each few years, no blocks
2. paths worn by trips, roads and highways from them
3. regions read their towns and roads from it, in place of today's placing and lattice
4. events with years, applied to saved chunks
5. the world steps on while playing
6. more to simulate: ruins, factions, wars, families, goods

Tests assert data: the same seed gives the same history, every road's ends are sites, a chunk made fresh equals one
caught up by its events.

## Open

- a cube world's size: 8192 blocks a face is what was timed
- the graph over a cube's edges and corners, and terrain there: worlds are flat and endless today
- endless realms: a patch simulated at a time, the crossings between patches fixed by the seed
- how fast the world's years pass while playing
