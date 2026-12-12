# Dungeons

[src/dungeons](../../src/dungeons): a region's dungeons, each a graph of rooms and corridors from its seed, carved into
terrain chunks as they generate. Design ideas (cores, growth, monsters): [design/dungeons.md](../design/dungeons.md).

## Lifecycle

```text
region   GenerateRegion: mountains → towns → homes → dungeons → population → end (0)
                                                        │
              dungeons_spawn_system (sys/spawn.c) ──────┘  for each dungeon placed:
                zone        region_zones_place_rect: a rect apart from mountains, towns, earlier dungeons
                floor       dungeon_floor_level: under the lowest ground over its zone, over the bottom chunk
                layout      dungeon_layout (fun/layout.c): pure, from its seed
                shaft       dungeon_layout_shaft: up to the ground at the entrance, if it's dry
                spawn       spawn_dungeon + spawn_dungeon_layout (ins/): its rooms and corridors as its children,
                            deferred, in the same merge as the dungeon, before its region moves on

chunk    GenerateChunk: landfill → vegetation → towns → dungeons → sunlight → end
                                                          │
              dungeon_chunk_system (sys/chunks.c) ────────┘  zoxp_octree_write, threaded
                waits       until its region (chunk → TunkLink → RegionLink) is at end: its layouts are all in
                gathers     dungeon_boxes_in (fun/region.c): its region's dungeons' boxes reaching the chunk
                carves      dungeon_boxes_in_chunk (fun/geometry.c), under its octree lock, at the chunk's depth
                passes      on to sunlight, carved or not
```

- A chunk never needs its neighbours: each voxel looks only at the boxes, so chunk borders, loading order and
  regenerating an unloaded chunk all give the same voxels.
- A loaded chunk (a save, `chunks3/io/sys/load.c`) goes straight to sunlight: dungeons never touch saved edits. A
  chunk changing lod regenerates from landfill unless it's `Loaded` (`terrains/voxel/sys/render_depth.c`).
- One layout for every lod: the entities are read at whatever depth the chunk has. A lod voxel is what its full detail
  blocks would make: air if any is, else wall if any is.

## The layout (fun/layout.c, dat/_.c)

- Its zone (48 to 128 blocks a side) holds a grid of 24 block cells, one room per used cell. Each room's inside
  stays 2 blocks inside its cell's edges and crosses the cell's middle lines.
- A tree grows from the entrance (`rooms[0]`): a random room joined to a random empty neighbouring cell, until its seed's
  room count. Every room is reachable from the entrance. Neighbouring rooms not yet joined get a corridor 25% of the
  time, which makes loops.
- Corridors are straight. They run along the middle line two neighbouring cells share, from one block inside one room
  to one inside the other, so they open both rooms' walls. They are 2 wide and 3 tall.
- The shaft rises from the entrance room's ceiling, 2 x 2, to a block over the ground.
- All its randomness is one seeded stream (`seed_stream`, `seed_next_*` in `maths/fun/seed.c`): the same seed gives
  the same layout, whatever else runs.

## Boxes and voxels (fun/geometry.c)

A box (`DungeonBox`: lowest corner, size) is open space. Its walls, floor and ceiling are the blocks one block round
it. The rules for each voxel, given its blocks:

| Voxel | Becomes |
|---|---|
| any box's inside reaches it | air |
| else a box's walls reach it, and it's solid | the realm's `BlockDungeonBricks` block |
| else | unchanged (the terrain's) |

Walls only replace solid voxels, so a shaft opens to the sky and a cave beside a room stays open.

## Entities

| Entity | Components | Parent |
|---|---|---|
| dungeon | `Dungeon`, `Seed`, `BlockPosition2` (its middle), `PlacementZone`, `ZoneSize` | its region |
| room | `DungeonRoom`, `BlockPosition`, `BlockSize`; the entrance also `DungeonEntrance` | its dungeon (non fragmenting) |
| corridor | `DungeonCorridor`, `BlockPosition`, `BlockSize`, `RoomLinks` to the rooms it joins; the shaft also `DungeonShaft`, linked to the entrance alone | its dungeon |

None of them has voxels. Deleting a region deletes its dungeons and their rooms; deleting a room unlinks it from its
corridors.

## Responsibilities

| Part | Owns |
|---|---|
| `fun/layout.c` | the graph and its boxes: pure, no world |
| `fun/geometry.c` | boxes into voxels: pure, an octree and boxes |
| `fun/region.c` | a chunk's view of its region's dungeon entities |
| `ins/layout.c` | a layout as entities |
| `sys/spawn.c` | placing dungeons in a region, their floor and shaft from the terrain's heights |
| `sys/chunks.c` | the chunk generation step |
| `dbg/map.c` | `--dungeon-map`: layouts as an image |
| `sys/expand.c` | a dungeon core block's slow growth (older, separate) |

## Tests and tools

| Name | Checks |
|---|---|
| `dungeon_layouts` | 256 seeds: one layout per seed, different for other seeds; every room reachable; corridors straight, opening both rooms and crossing no other; rooms apart; boxes inside their zone; the shaft only through ground. Each checker is also proven against a broken layout |
| `dungeon_chunks` | a layout at negative blocks, crossing x, y and z chunk borders, carved chunk by chunk, matches `dungeon_voxel_at`. Also: reverse order, a chunk unloaded and carved again, lods at 2 and 4 blocks a voxel, a far chunk untouched, a shaft's walls left as air above ground, and the antithesis (a corridor short fails) |
| `dungeons_spawn` | regions place dungeons apart from their zones and each other. Each dungeon's children match its layout, with one entrance, corridors linked to two rooms, every room reached over links, and no octrees. A deleted region takes its dungeons and rooms with it |
| `dungeon_chunk_states` | bare chunks wait while their region generates. Once it's done, full detail and lod chunks carve as the layout says, a far chunk passes untouched, and a chunk regenerated carves the same. An edit in a carved chunk is saved by `chunk3_save_system`, and a new chunk there is loaded by `chunk3_load_system` exactly as saved, not carved again |
| `maths_seed_stream` | the seeded streams the layout draws from |

`bash bsh/tools/dungeon_map.sh [--seed n]`: 16 layouts as `tst/dungeons/layouts.png`, drawn through `dungeon_voxel_at`
(~1s). `bash bsh/tools/view_dungeon.sh`: the player dropped down a real dungeon's shaft, its view captured.

## Later

Rooms of other shapes and levels, stairs instead of a shaft, light, doors, monsters, traps, loot, bosses, and the
dungeon core growing its dungeon ([todo.md](../todo/todo.md), Dungeon zones).
