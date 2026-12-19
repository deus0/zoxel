# Block voxes from node graphs

Block models (the voxes baked into block faces, and the vox blocks: grass, debris, stalks, furniture) are model
graphs, as body parts, slimes and cookies are, and as textures are ([texture_nodes.md](texture_nodes.md)). They were
`VoxType` systems (src/models/generation), 11 of them each scanning every generating vox for its own type; those and
`VoxType` are gone. Done: every kind (soil, stone, leaves, sand, noisey, blended, rubble, bricks, wood, road, flowers,
bed, door, lamp, chest), then an art pass on the soil kinds.

## How

- **One graph per kind** (no copies per block or style), built once at boot (`spawn_block_graphs`, as
  `spawn_texture_graphs`), each a global (`block_graph_bricks`..), no ids.
- **A block's settings are its vox's own components**: `Color`, `SecondaryColor`, `Seed`, `VoxUniqueColors`,
  `VoxColorRange`, `VRegions` (stone 80, dirt 0). Nodes read them through their process's `ModelLink`.
- **Running**: a spawn function passes its kind's graph, `set_block_vox_graph(world, vox, block_graph_bricks)`: it
  runs it (`model_graph_run`, which adds core `Generating`; it goes as the run ends). A block's 6 face
  textures are generating from their spawn and wait on the model's `Generating`, so a tilemap waits on them.
- **Systems**: a node over every voxel is heavy work, so the block nodes are a system (`block_model_node_system`,
  one for all of them, by the node's tag), as fill and wfc are.
- **Random state**: a model process's `Seed` is its running random state (the colors node's already). Voronoi and
  noise nodes carry `seed ^ 0x9e3779b9` along it, as the old builders passed `random_state` from one step to the next:
  the same voxels, exactly.
- **Palette layout** (a block convention, the shades node's): its `VoxUniqueColors` shades of `Color` (each times
  `1 +- VoxColorRange`, `zox_srand(seed)`), then the fracture dark, then the outline black.
- No nodes core changes (lifecycle, Begin/End timing): [node_lifecycle.md](node_lifecycle.md) was rejected.

## Nodes (models/com, models/sys/block.c)

A palette node adds colours and keeps their range on its run (`ModelRun` range and dark); the nodes after it
work on the latest range. Every random draw is from the process's state.

| Node | Does |
|---|---|
| shades | `VoxUniqueColors` shades of `Color` (`ShadeSecondary`: `SecondaryColor`), their dark; `ShadeSorted`: darkest first, all in its range |
| ramp | `Count` brightening steps of `Color`, warm and cool by turns (sand) |
| voronoi | `VRegions` seeded regions, their borders the dark (0 regions: none) |
| noise | a random shade per voxel, not on the dark |
| erode | air eaten 1 to 5 deep into every side but the bottom |
| field | waves through the cube, a voxel's height along the range (sand) |
| layer | a band of random shades over the top, its bottom ragged (a grass top) |
| border | the range's voxels next to another layer above or below: the dark (a seam) |
| tufts | `RubbleCount` stalks up to `RubbleHeight` (tall grass) |
| rubble | 2 or 3 piles of small stones on the floor, each dropped onto the column under it, broken flat on a side, a shade each (lighter on top), chips of the dark around |
| fall | gravity: each voxel falls onto what's under it, then slides off heaps' edges (45 at most) till they settle |
| growth rings | rings about the y axis, light wood and a dark late-wood line by turns, wavering (a log's ends) |
| bark | 3 bark shades of `Color` and a groove's added; a shell on the 4 sides: plates a shade each, vertical grooves wavering up them, now and then a plate cracked across |
| strata | bands across the cube a shade lighter or darker, their edges wavering |
| pebbles | `Count` stones, a greyed lighter colour added, darker rims |
| roots | `Count` thin dark roots down from the top |
| grain | each voxel a shade up or down at random |
| sun | lit from above: the top third lighter, the bottom darker, a voxel under air lighter |
| veins | ore on the faces: winding plus shaped strokes of the range's shades, one a face first, more and longer as its vox is rarer (`rarity_level`), from Rare a glint at each tip |
| outline | the cube's 12 edges black |
| tint | a colour: the vox's `Color` times its `Brightness` (`HueComplement`: its complement) (furniture) |
| swatch | a colour: its input (`PinColor`), a graph variable its model sets its own of (its realm's pick), `NodeGlow` its glow (furniture's sheets, metal, a lamp's glass) |
| block box | a box of `NodeVoxel` at `Shape3Position`, `Shape3Size` in 16ths of a block, its cube `NodeBlocks` a side |

An end node with `EndCubeSize` gives its vox the whole cube as its `ChunkSize` (furniture sits in its cube's low
corner).

## Graphs (models/ins/block_graphs.c)

| Kind | Nodes |
|---|---|
| soil (dirt) | shades, voronoi, noise, strata, pebbles 10, roots, grain, sun, outline |
| stone (stone, obsidian, glow stone) | shades, voronoi (80 regions), noise, strata, grain, sun, outline |
| leaves | shades, voronoi, noise, erode, grain, sun, outline |
| noisey | shades, noise, strata, erode, sun, outline |
| sand | ramp, field, grain, pebbles 2, sun, outline |
| blended (grass block) | soil shades, voronoi, noise, strata, pebbles 3, roots, grass shades, layer, grain, sun, border, outline |
| rubble (tall grass) | shades, tufts, outline |
| debris (tst case rubble) | shades, rubble, fall |
| wood | shades, growth rings, bark, outline |
| ore | stone's nodes, then shades of `SecondaryColor` (the ore), veins, outline |
| bed, door, lamp, chest | tints and swatches, then a box a part, end (`EndCubeSize`) |

Bricks, road and flowers: see [blocks.md](blocks.md).

## Ores (gam/zoxel/blocks/ins/ore.c, heights/sys/landfill.c)

A realm has 3 to 6 ores from its seed, each `BlockOre` with a rarity tag (core: `Common` to `Legendary`, rolled from the
seed, common most often), its colour the realm theme's ore pick varied, its stone the theme's stone. Landfill puts them
in the stone: a 4³ cell is ore k at 1 in 32 << rarity, half its blocks. tst landfill_ores checks the rates.

## Checking (tst block_vox_graphs)

Each kind's vox has voxels, another of the same seed is the same voxel for voxel, one of another seed differs (but
furniture, its boxes fixed), and some have a look checked (road's cobbles, flowers and rubble on the ground, a lamp's glow, a grass
block's layers, more ore on a legendary than a common). Each kind first matched its old system's voxel for voxel (furniture's palettes and glows too) before
the old went (git history).

To look at them: `bash bsh/tool.sh view_blocks` (src/debug/tol/block_views.c), each kind drawn by the game at depths
4, 5 and 6 from 4 angles, labelled, to tst/debug/block_views/.

## Found on the way
- Unused, kept: gen/tiles.c, gen/orientation.c, models/dat/spawn_block_vox.c.
