# Blocks: more of them from fewer, reusable nodes

Goal: more block content by reusing node functions. A new block should be a graph of nodes that exist already plus
its settings (colours, seed, sizes), not new code. The conversion of today's generators is
[block_vox_nodes.md](block_vox_nodes.md) (soil kinds there; patterned kinds, bricks, wood, road, flowers, here and
there). This plan is what comes with and after it: the shared nodes, the look, new blocks.

Rules (from the user):
- One graph per kind. A block's settings are its vox's own components, read through its process's `ModelLink`,
  never graph copies.
- A node kind is a tag (`ModelFillNode`, ...); each does one thing, reused by many graphs.
- A node's work in a system when it's heavy (a loop over every voxel: all of these), an observer when it's light.
- No nodes core changes.

## Today

Every block is a block vox (its model baked into its faces, or the vox itself: grass, flowers, furniture): dirt,
grass, sand, stone, obsidian, wood, leaves, bricks, road, rose (flowers), debris, door filler. The dungeon's two
(dark bricks, the core) are textures from files still (dungeons/fun/realm_blocks.c), see Dungeon blocks.
Each generator is a whole block in one function: its palette, its pattern, its noise and its outline mixed together,
copied between them (every one rebuilds the palette, every one outlines). Nothing in one is usable by another.

## Shared nodes

The soil ones are in block_vox_nodes.md; the rest come out of the patterned kinds. "Used by" is today's blocks and
the proposed ones below: each node earns its place by being used by several.

| Node | Does | Settings (vox's components or the node's) | Used by |
|---|---|---|---|
| shades | the palette: shades of `Color`, the dark, the outline | `VoxUniqueColors`, `VoxColorRange`, `SecondaryColor` | all |
| voronoi | seeded regions, their borders the dark | `VRegions` | stone, dirt, cobblestone, gravel, ice, magma |
| noise | a random shade a voxel | | all |
| outline | the cube's 12 edges | | all (optional, see Look) |
| cells | a grid of boxes with gaps between them (the gaps the dark), rows staggered or not | cell size, gap, stagger | bricks, stone bricks, tiles, planks, cobbles, metal plate |
| edge wear | chips at cells' and regions' edges, voxels set to the dark | chance | bricks, stone bricks, cobblestone, old planks |
| band | a shell a few voxels thick on chosen sides (all, the sides, the top) | sides, thickness, its shades | wood's bark, road's curb, grass on dirt, snow, moss |
| rings | concentric bands about an axis, alternating two shade ranges | axis, period | wood, sawn log ends, agate |
| layers | horizontal strata, each its own shades, wavy by noise | count, wave | sandstone, clay, blended soil, shale |
| scatter | seeded spots of a voxel, as clusters, on or in the surface (models' sprinkle and speckle) | count, cluster size, on/in | flowers, ore, moss, gravel, crumbs |
| stems | vertical columns from the bottom, a top voxel on some | count, height range | flowers, grass tufts, reeds, hay, crystals |
| crevice shade | darkens voxels beside the dark (gaps, borders), a fake ambient occlusion | strength | anything with gaps (see Look) |

Twelve nodes, each a tag in models, a system for its per voxel loop. Today's blocks and those below are graphs of
these.

## Look

What makes blocks look better without new rendering:
- **Crevice shade**: voxels next to mortar, cracks and region borders one shade darker. Depth for free; today
  gaps are a flat colour against full bright voxels.
- **Hue in the shades, not only brightness**: shades vary hue a few degrees (warm and cool) and saturation, not only
  a multiplier; stone and dirt look less like one colour dimmed.
- **Softer outlines**: the outline the darkest shade of the block's own colour, not black, or none. Pure black edges
  on every block make a grid of the world; an option per block (`outline` node in its graph or not).
- **Tops**: grass, snow, moss as a `band` on the top of their base block's graph, the sides showing the base with a
  fringe, instead of a separate flat colour.
- **Edge wear**: corners and cell edges chipped, today only bricks have it.
- Later, needing approval (chunk rendering): a few variants per block (seeds) picked by position, so a wall of one
  block doesn't repeat.

## New blocks

Each is a graph of the nodes above, nothing new but its settings:

| Block | Graph | Notes |
|---|---|---|
| cobblestone | shades, voronoi (big regions), edge wear, crevice shade | roads in towns, dungeon floors |
| stone bricks | shades, cells (large, staggered), voronoi (few cracks), edge wear, crevice shade | castles, dungeons |
| planks | shades, cells (long thin, one axis), noise (grain), crevice shade | houses, floors |
| tiles | shades, cells (square, not staggered), crevice shade | town squares, interiors |
| gravel | shades (wide range), voronoi (many small regions), crevice shade | paths, river beds |
| sandstone | shades, layers (few, sand tones), noise | deserts |
| clay | shades, layers (many, thin, wavy) | river banks |
| snow | dirt's graph, band (top, thick, white) | cold biomes |
| mossy stone | stone's graph, scatter (green, on), band (top, thin, green) | ruins, forests |
| ore (copper, iron, gold) | stone's graph, scatter (clusters in, the ore's colour) | mining, crafting |
| ice | shades (pale blue, narrow), voronoi (few, light borders) | cold biomes, lakes |
| magma rock | obsidian's graph, voronoi borders a bright shade (not dark) | volcanic, dungeons |
| hay | shades (yellow), stems (dense, full height), band (sides) | farms |
| reeds | stems (sparse, tall, green and brown) | river banks (as flowers, its vox shown) |
| crystal cluster | stems (few, short, bright), scatter (sparkle) | caves |
| metal plate | shades (grey, narrow), cells (large, gap 1), scatter (rivets at cell corners) | dungeons, machines |
| log end | wood's graph with rings on the y axis | wood's top faces |

Order: the shared nodes as the patterned kinds move (cells, band, rings, stems from bricks, wood, road, flowers), then
the look, then new blocks a few at a time, each with a compare-free test (its graph runs, voxels in the expected
places) and a picture for the user.

## Dungeon blocks: wfc from a texture

The dungeon wall (`block_dark`, dark bricks) and the dungeon core are file textures now. Remade as block voxes, their
patterns from wfc with the texture as its input: the texture is the look, wfc makes each block's own variant of it.
- **texture source** node (new): a texture's pixels into a vox, a slice a pixel deep, extruded through the block, its
  colours the palette (nearest few), as the wfc's "source" input. The texture is the graph's input: any texture works
  (a file's, a texture graph's), so other blocks can be made from a picture the same way.
- **wfc** node (models' own, eve/wfc.c, a system on the vox): patches of that source into the block's box, its
  rules (`WfcRules`): the bricks' rows and mortar kept, each block arranged differently.
- Then the shared ones: crevice shade, outline. The core: the same from its texture, plus a glow (scatter of a bright
  shade, its light as today's).
- A picture of old and new side by side for the user, not a pixel compare: the look is meant to change.
- Checked: wfc's patches are the texture's (each 3x3 of the made vox found in the source), seeded the same twice gives
  the same vox.

## Open
- Which biomes and recipes use the new blocks: game data (gam/zoxel/sys/biome_blocks.c), the user's call.
- Variants per block (Look) touches chunk rendering: ask first.
