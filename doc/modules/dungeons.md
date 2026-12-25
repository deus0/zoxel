# Dungeons

[src/dungeons](../../src/dungeons): a region's dungeons, each a graph of rooms and corridors from its seed, carved into
terrain chunks as they generate. Design ideas (cores, growth, monsters): [design/dungeons.md](../design/dungeons.md).

## Lifecycle

```text
region   core Generating: each module's observer adds its work (src/_/fun/generate.c), the last ends it
         GenerateDungeons, once the towns are placed (its query's !GenerateTowns)
                                                        │
              dungeons_spawn_system (sys/spawn.c) ──────┘  for each dungeon placed:
                zone        region_zones_place_rect: a rect apart from mountains, towns, earlier dungeons
                floor       dungeon_floor_level: under the lowest ground over its zone, over the bottom chunk
                layout      dungeon_layout (fun/layout.c): pure, from its seed
                exit        dungeon_layout_stairs: from the entrance to dry ground within the region
                            dungeon_layout_shaft: vertical exit where stairs cannot fit and the ground is dry
                roles       dungeon_layout_roles: monster rooms, treasure rooms and their chests
                spawn       spawn_dungeon + spawn_dungeon_layout (ins/): its rooms and corridors as its children,
                            deferred, in the same merge as the dungeon, as its GenerateDungeons goes

chunk    Generating: landfill → caves → vegetation → towns → dungeons → light (each its tag, src/_/fun/generate.c)
                                                          │
              dungeon_chunk_system (sys/chunks.c) ────────┘  zoxp_octree_write, threaded
                waits       while its region (chunk → TunkLink → RegionLink) is Generating: its layouts are all in
                gathers     dungeon_boxes_in (fun/region.c): checks each dungeon's 3D bounds, then its boxes
                carves      dungeon_boxes_in_chunk (fun/geometry.c), under its octree lock, at the chunk's depth
                chests      dungeon_chests_in_chunk: at full detail with block data, the chest block and its direction
                passes      on to sunlight, carved or not
```

- A chunk never needs its neighbours: each voxel looks only at the boxes, so chunk borders, loading order and
  regenerating an unloaded chunk all give the same voxels.
- A loaded chunk (a save, `chunks3/io/sys/load.c`) goes straight to sunlight: dungeons never touch saved edits. A
  chunk changing lod regenerates from landfill unless it's `Loaded` (`terrains/voxel/sys/render_depth.c`).
- Monsters: once a chunk can spawn npcs (near, full detail, generated), the npc spawner
  (`npcs/sys/spawn.c` `npcs_spawn_dungeon_monsters`) spawns each monster room whose floor is in it: its count of the
  realm's Monster types, on its floor, spots from the chunk's seed; they despawn and come back with the chunk as
  other npcs do (homes from 200 up).
- One layout for every lod: the entities are read at whatever depth the chunk has. A lod voxel is what its full detail
  blocks would make: air if any is, else floor, ceiling, then wall.

## The layout (fun/layout.c, dat/_.c)

- Its zone (48 to 128 blocks a side) holds a grid of 24 block cells, one room per used cell. Each room's inside
  stays at least 5 blocks inside its cell's edges and crosses the cell's middle lines.
- A tree grows from the entrance (`rooms[0]`): a random room joined to a random empty neighbouring cell, until its seed's
  room count. Every room is reachable from the entrance. Neighbouring rooms not yet joined get a corridor 25% of the
  time, which makes loops.
- Corridors are straight. They run along the middle line two neighbouring cells share, from one block inside one room
  to one inside the other, so they open both rooms' walls. They are 2 wide and 3 tall.
- Stairs rise one block at a time from a landing in the entrance wall. Each step is 2 blocks wide and has 4 blocks
  of headroom. The layout tries several positions around the entrance. The run can extend outside its placement
  zone, but its walls stay within the owning region so every step can be carved.
- Where stairs cannot fit, a 2 × 2 shaft can rise from the entrance room's ceiling to a block over dry ground.
- All its randomness is one seeded stream (`seed_stream`, `seed_next_*` in `maths/fun/seed.c`): the same seed gives
  the same layout, whatever else runs.

## Roles (fun/layout.c `dungeon_layout_roles`)

- From a stream of their own (salt 4): the rooms and corridors are the same with or without them.
- The entrance is safe. Each other room spawns monsters 60% of the time, one and one more each 64 blocks of floor,
  4 at most. The farthest room from the entrance (corridors walked) holds treasure, and 20% of the others.
- A treasure room's chest stands on its floor against a wall, facing in, away from the corners. It and the block in
  front of it keep clear of corridors and the surface exit. Its direction is block data's (quarter turns of the
  model's +z front).
- The chest block (`BlockChest`, `block_graph_chest`, `models/gen/furniture.c`) is the realm's last block
  (`gam/zoxel/blocks/ins/chest.c`): 1 x 1 x 1, wood, dark bands, a gold latch. It opens, its lid swinging, its loot
  rolled from its block and the realm's seed ([vodes.md](vodes.md), Chests).

## Boxes and voxels (fun/geometry.c)

A box (`DungeonBox`) gives the lowest corner and size of an open space. Each dungeon has a seeded wall thickness of
2 to 5 blocks, used for walls, floors and ceilings. Its inclusive carving bounds enclose every box and its walls,
including the surface exit. The rules for each voxel, given its blocks:

| Voxel | Becomes |
|---|---|
| any box's inside reaches it | air |
| a glow stone site in solid wall, floor or ceiling at full detail | the realm's `BlockGlowStone` block |
| else the slab under a box reaches it, and it's solid | the realm's `BlockDungeonFloor` block |
| else the slab over a box reaches it, and it's solid | the realm's `BlockDungeonCeiling` block |
| else a box's walls reach it, and it's solid | the realm's `BlockDungeonBricks` block |
| else | unchanged (the terrain's) |

A realm with no floor or ceiling block has its walls' there (`dungeon_blocks_of`), one with no wall of its own the
plain dark one (`spawn_dungeon_blocks`).

Walls only replace solid voxels, so a shaft opens to the sky and a cave beside a room stays open.

## Entities

| Entity | Components | Parent |
|---|---|---|
| dungeon | `Dungeon`, `Seed`, `ZoxName` (from its seed), `BlockPosition2` (its middle), `PlacementZone`, `ZoneSize`, `DungeonWall`, `DungeonBoundsMin`, `DungeonBoundsMax` | its region |
| room | `DungeonRoom`, `BlockPosition`, `BlockSize`; the entrance also `DungeonEntrance` | its dungeon (non fragmenting) |
| corridor | `DungeonCorridor`, `BlockPosition`, `BlockSize`, `RoomLinks` to the rooms it joins; exit boxes link to the entrance alone, with `DungeonStairLanding` on the first step or `DungeonShaft` on a shaft | its dungeon |
| chest | `DungeonChest` (its direction), `BlockPosition` | its dungeon |

A monster room also has `DungeonMonsters` (how many), a treasure room `DungeonTreasure`.

A player's character inside one (in a room, a corridor or on its stairs) has `InDungeon` and `DungeonLink`: a toast says its
name as it goes in, and the map marks the 3 closest dungeons with a skull.

None of them has voxels. Deleting a region deletes its dungeons and their rooms; deleting a room unlinks it from its
corridors.

## Responsibilities

| Part | Owns |
|---|---|
| `fun/layout.c` | the graph and its boxes: pure, no world |
| `fun/geometry.c` | boxes into voxels: pure, an octree and boxes |
| `fun/region.c` | a chunk's view of its region's dungeon entities |
| `ins/layout.c` | a layout as entities |
| `sys/spawn.c` | placing dungeons in a region, their floor and exit from the terrain's heights |
| `sys/chunks.c` | the chunk generation step |
| `dbg/map.c` | `--dungeon-map`: layouts as an image |
| `sys/in_dungeon.c` | which dungeon a player's character is in |
| `sys/expand.c` | a dungeon core block's slow growth (older, separate) |

## Tests and tools

| Name | Checks |
|---|---|
| `dungeon_layouts` | 256 seeds, roles too (the same each time, rooms unchanged by them, the entrance safe, the farthest room treasure, chests on floors against walls facing in, clear of corridors): one layout per seed, different for other seeds; every room reachable; corridors straight, opening both rooms and crossing no other; rooms apart; boxes inside their zone; the shaft only through ground. Each checker is also proven against a broken layout |
| `dungeon_chunks` | a layout at negative blocks, crossing x, y and z chunk borders, carved chunk by chunk, matches `dungeon_voxel_at`. Also: reverse order, a chunk unloaded and carved again, lods at 2 and 4 blocks a voxel, a far chunk untouched, a shaft's walls left as air above ground, and the antithesis (a corridor short fails) |
| `dungeon_room_blocks` | one room carved into stone: floor under it, ceiling over it, walls round it; walls all round where the realm has those alone |
| `dungeons_spawn` | each dungeon's roles and chests as its layout's (a moved chest fails it); regions place dungeons apart from their zones and each other. Each dungeon's children match its layout, with one entrance, corridors linked to two rooms, every room reached over links, and no octrees. An out-of-zone stair wall is found at the top bound. A deleted region takes its dungeons and rooms with it |
| `dungeon_chunk_states` | a chest written at full detail with its direction, none at a lod; bare chunks wait while their region generates. Once it's done, full detail and lod chunks carve as the layout says, a far chunk passes untouched, and a chunk regenerated carves the same. An edit in a carved chunk is saved by `chunk3_save_system`, and a new chunk there is loaded by `chunk3_load_system` exactly as saved, not carved again |
| `dungeon_monsters` | a chunk over monster rooms' floors spawns their count, each a Monster on its room's floor in the chunk; none again while they live; respawned, the same spots (the antithesis: a draw skipped for a live one moved the rest); a chunk with no floor, none |
| `in_dungeon` | a character in a dungeon's room is in it, in the rock beside the room or outside its bounds isn't |
| `map_dungeon_marker` | a dungeon by a map's player is marked on the map with a skull |
| `maths_seed_stream` | the seeded streams the layout draws from |

`bash bsh/tools/dungeon_map.sh [--seed n]`: 16 layouts as `tst/dungeons/layouts.png`, drawn through `dungeon_voxel_at`
with a synthetic flat surface. Stairs are blue, shafts red, monster rooms tinted red and chests gold.
`bash bsh/tools/view_dungeon.sh` captures a real dungeon from inside its entrance, looking up the stairs when
available, then beside its first chest. The tool logs the entrance, exit, chests and monsters.

## Later

Rooms of other shapes and levels, doors, traps, bosses, and the dungeon core growing its dungeon ([next.md](../todo/next.md), Dungeon zones).
