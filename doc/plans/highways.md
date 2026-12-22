# Highways: ways to make them

Proposal (2026-12-22), nothing decided or built. What others do, and which fits a world made a region at a time.

**Contents:** [Two questions](#two-questions) · [Which towns are joined](#which-towns-are-joined) · [What way a road takes](#what-way-a-road-takes) · [Region borders](#region-borders) · [Bridges and tunnels](#bridges-and-tunnels) · [Recommended](#recommended) · [Sources](#sources)

## Two questions

Every technique found answers two apart: which places are joined, then what way each road takes. The lattice answers both
at once (its nodes are the roads), so a town on a node breaks the network: 40 to 55% of links are left out, over 6 seeds.

## Which towns are joined

| Way | Result |
|---|---|
| nearest few of each | sparse, can leave groups cut off |
| relative neighbour graph (joined if no third place is nearer to both) | always one network, few loops: looks like real roads |
| Gabriel or Delaunay graph | always one network, more loops, more road to make |

All are cheap: a few dozen distances a region. Published networks lay highways first, then smaller roads that join them.

## What way a road takes

| Way | For | Against |
|---|---|---|
| **A.** shortest path over a fine grid | best routes: round hills, along valleys | reads the ground at every cell: 4096 a region at 8 blocks. Ours before cost 1 to 19ms, made again for tunks |
| **B.** shortest path over a sparse graph (points about 32 blocks apart, jittered) | same method, about 256 heights a region | coarser: small dips are left to the deck |
| **C.** straight links bent off what's in the way (the lattice mended) | cheapest change | a town or lake wider than the bend still breaks it |
| **D.** roads first, places fitted round them | nothing to go round | towns, mountains and dungeons lose freedom, their placing changes |
| **E.** noise: a road where a noise crosses 0 | nearly free, no planning | goes nowhere on purpose, never joins towns |

## Region borders

- Joints: both regions work out the same crossing points from the border's place and the seed, then plan alone. No waiting.
- Or layers: a coarse plan over a wider area first, regions read it. Needed for signs to far towns or a main road across the
  world, more to hold.
- Roads planned after land is drawn (as game mods do) can't change what's already there. Planning is before tunks here.

## Bridges and tunnels

The papers search for them as jumps inside the path search: 0.078s without, 3s with (2010, one road). Too dear. Cheaper:
find the way first with water and climbs costing more, smooth its heights, then the deck decides. High over the ground it's
a bridge, deep under it a tunnel.

## Recommended

B, with a relative neighbour graph for what's joined, joints at the borders and the deck deciding bridges.

- Towns stay where they're placed, and all are joined unless one can't be reached.
- Each region is planned once, on workers.
- From D, only one piece: the joints at a border are known before places are, so placing keeps off those few spots.
- To prove first: a region's plan in release, average and slowest, against A and C.

## Sources

- Galin and others, [Procedural Generation of Roads](https://perso.liris.cnrs.fr/egalin/Articles/2010-roads.pdf) (2010)
- Galin and others, [Authoring Hierarchical Road Networks](https://perso.liris.cnrs.fr/eric.guerin/download/pg2011.pdf) (2011)
- [LayerProcGen](https://runevision.com/tech/layerprocgen/), planning in layers for endless worlds
- Vagabond, [roads between cities](https://pvigier.github.io/2019/05/19/vagabond-borders-rivers-cities-roads.html)
- Game mods: [RoadWeaver](https://modrinth.com/mod/roadweaver), [RoadArchitect](https://modrinth.com/mod/roadarchitect)
