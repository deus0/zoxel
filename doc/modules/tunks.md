# Tunks

A tunk is a piece of a terrain's ground: a stack of 3D chunks bottom to top (`Chunk3Stack`) with `HeightMap` and
`BiomeMap` packed quadtrees at its lod. `TunkLod` is the depth its maps are made at, never lowered: coarser land reads
the finer maps. `TunkMapColors` shades each column top down by its first block from the top; the maps and map pieces
read it. `spawn_tunk` (`ins/tunk.c`) makes one under its terrain.

## Components

| Name | Holds |
|---|---|
| `Tunk` | tag on a map piece |
| `TunkTexture` | tag; a map piece's texture drawn by its kind's system |
| `GenerateTunkTexture` | tag; a map piece's texture drawn by its kind's system (`TunkTexture`, `RegionTexture`..) |
| `RegionTexture` | tag |
| `HeightsTexture` | tag |
| `TownTexture` | tag (towns/dbg/maps.c) |
| `TunkLodPending` | tag; simulated finer (`SimulationLod`) while its maps generate, made again once done |
| `TunkLod` | byte, the depth its maps are made at, never lowered: coarser land reads the finer maps |
| `TunkMapsDrawn` | tag; a mountain, town or highway drawn over its height and vegetation maps |
| `TunkPosition` | int2, where the tunk is |
| `BiomeMap`, `HeightMap` | packed quadtree, a value a column at its lod |
| `TunkLinks` | hashmap, an int2 column position to its tunk (on the terrain) |
| `Chunk3Stack` | arrayd of entity, a tunk's chunks bottom to top, index k is chunk y k - length / 2 |
| `Chunk3Stacked` | byte |
| `TunkMapColors` | arrayd color, a tunk's top down colours, a side a power of two (its chunks' depth) |
| `TunkMapsVersion` | int, raised when a tunk's colours were cleared: its terrain's maps redraw |
| `TunkLink` | link, names another entity |

## Systems and events

| Name | File | Does |
|---|---|---|
| `tunk_generated_event` | observer, `sys/stack_trigger.c`, registered in `sys/_.c` and `_.c` | a tunk's maps done (`Generating` removed): each chunk of its `Chunk3Stack` gets `UpdateBlockScale` |
| `tunk_lod_pending_system` | `zox_system` zoxp_update, `sys/stack_trigger.c`, registered in `sys/_.c` | a tunk simulated finer while its maps generated: raises `TunkLod` to its parent's `NodeDepth` less the `SimulationLod`, removes `TunkLodPending`, adds `Generating` |
| `tunk2_death_system` | `zox_system` zoxp_destroy, `sys/stream_shrink.c`, registered in `sys/_.c` | meant to delete tunks past `terrain_lod_far` and their chunks; it returns at once, so it does nothing |
| `tunk_map_colors_dirty` | observer, `fun/map_colors.c`, registered in `_.c` | a chunk's voxels changed (`chunks3.VoxelNodeDirty`): clears its tunk's `TunkMapColors`, raises the terrain's `TunkMapsVersion` |

`sys/region_link.c`, `sys/stack_link.c`, `sys/stream_grow.c`, `sys/stream_start.c` and `sys/vegetation.c` are empty.

## Functions others use

- `tunk_map_colors` (`fun/map_colors.c`): returns 1 when the tunk has its top down colours (made now or before), 0 while
  it or its chunks are still generating. Called from `src/maps/sys/view.c`, `src/maps/sys/tunk_texture.c`,
  `src/towns/dbg/maps_dump.c`, `src/towns/dbg/maps_slice.c`.

`tunk_map_colors_dirty` is used only inside src/tunks (registered as an observer).

## Tests

- `tunk_map_colors` (`src/tunks/tst/_.c`): a realm with two coloured blocks, a terrain and a tunk with a stack of two
  chunks; each column's colour is its top block's colour times its height over the stack's plus a boost, empty columns
  black, none made while the tunk generates, made once (a second call keeps them).