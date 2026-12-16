# Blocks

A block type is four small changes, one per file. The anvil (1085d0cf) is the example.

## 1. The palette: src/models/dat/generation.c

A `#define` per colour the block uses, an index into the graph's swatches:

```c
#define anvil_iron 1
```

## 2. The graph: src/models/ins/block_graphs.c

Three lines: an `entity block_graph_anvil = 0;` at the top, the spawn function, and a call in `spawn_block_graphs`.
Build the block from the helpers already in the file; need a node kind that isn't there, ask for it, don't write one.

```c
// a block: dark iron, a wide foot, a narrow waist, a long top with a horn stepping out of its end
entity spawn_block_graph_anvil(ecs* world) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_swatch(world, &last, (color) { 70, 70, 75, 255 }, 0);    // the iron's dark grey
    block_graph_box(world, &last, 1, (byte3) { 2, 0, 4 }, (byte3) { 12, 3, 8 }, anvil_iron);     // the foot
    block_graph_box(world, &last, 1, (byte3) { 5, 3, 6 }, (byte3) { 6, 5, 4 }, anvil_iron);     // the waist
    block_graph_box(world, &last, 1, (byte3) { 0, 8, 4 }, (byte3) { 16, 4, 8 }, anvil_iron);    // the top
    block_graph_box(world, &last, 1, (byte3) { 13, 10, 12 }, (byte3) { 3, 2, 4 }, anvil_iron);  // the horn
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block anvil", first);
}
```

- `block_graph_box` takes a corner and a size, not two corners; every box stays in the block's 16 cubed, 0..16
- the swatches list is the palette the `#defines` index into, in order

## 3. The tag: src/blocks/com/_.c

`zox_tag(BlockAnvil);` with the other block tags, `zoxd_tag(BlockAnvil);` in `zox_components_blocks`.

## 4. The spawn: gam/zoxel/sys/blocks.c

One `spawn_home_block` line in `blocks_realm_spawn_system`, its colour from the realm's theme:

```c
spawn_home_block(world, e, block_seed + 8, "anvil", block_graph_anvil,
    vary_color(realm_color(world, e, (theme_pick) theme_pick_metal), block_seed + 8, 0.3f), zox_id(BlockAnvil));
```

- the colour comes from `realm_color` with a `theme_pick` (theme_pick_wood, _metal, _sand), never hard-coded in gam/

## Testing

`bash bsh/tst.sh block_vox_graphs`: each case's vox is generated from its graph and checked — a second vox of the
same seed is the same voxel for voxel, another seed's differs — and block_voxes.bmp is written out to look at.