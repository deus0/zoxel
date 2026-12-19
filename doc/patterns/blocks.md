# Blocks

A game's blocks live in the game, a file a block: [gam/zoxel/blocks](../../gam/zoxel/blocks/_.c). The engine keeps
what any game uses: the graph helpers and the node kinds (src/models/ins/block_graphs.c), the terrain kinds (soil,
stone, sand..) and the furniture its modules move (bed, door, chest). The weapon rack is the example
([weapon_rack.c](../../gam/zoxel/blocks/ins/weapon_rack.c)).

```text
gam/zoxel/blocks/
    _.c          the folder: its includes
    fun/home.c   spawn_home_block, home_block_seed
    ins/         a block a file: its palette, graph and realm spawn
    sys/         realm.c a realm's blocks, biome.c each biome's, in order
    tst/_.c      zoxel_block_graphs, a case a graph
```

## 1. The file: gam/zoxel/blocks/ins/weapon_rack.c

Its palette first, a `#define` a voxel: 1 its Color (the first tint), then its tints and swatches in order. Then its
graph's global.

```c
#define weapon_rack_wood 1
#define weapon_rack_wood_dark 2
#define weapon_rack_steel 3
#define weapon_rack_hilt 4
entity block_graph_weapon_rack = 0;
```

## 2. Its graph, from the helpers

The graph first (`spawn_model_graph`), its nodes after it (`last` starts as the graph). `block_graph_node`,
`block_graph_tint` (its Color times a brightness: its dark, a lighter), `block_graph_swatch` (a colour of its own:
the graph's input, a name), `block_graph_box` (a corner and a size in 16ths, not two corners; inside 0..16). No colour
in a graph: a swatch is white till its model sets its own, from its realm's theme (step 3). A part it repeats is a
small static function beside it. Need a node kind that isn't there, ask for it, don't write one.

```c
entity spawn_block_graph_weapon_rack(ecs* world) {
    const entity graph = spawn_model_graph(world, 0, "block weapon rack", 0);
    entity last = graph;
    block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_tint(world, &last, fracture_dark_multiplier);
    block_graph_swatch(world, graph, &last, "steel", 0);     // the blades
    block_graph_swatch(world, graph, &last, "hilt", 0);
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 2 }, (byte3) { 16, 2, 9 }, weapon_rack_wood_dark);    // the base
    ...
    block_graph_rack_sword(world, &last, 7, 11);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return graph;
}
```

A shade of its own colour is a tint, not a swatch: a crate's planks are its wood's dark. A block that's a kind the
engine has reuses its graph and writes none: snow is `block_graph_sand` in its own colour
([snow.c](../../gam/zoxel/blocks/ins/snow.c)).

## 3. Its realm spawn

Its seed its own (`seed_of`, [seeds](../engine/seeds.md)), every colour the realm's theme, never one in code: its
Color a `theme_pick` (`realm_color`), its swatches its picks, a `block_pick` an input (its name in the graph and a
`theme_pick`, [home.c](../../gam/zoxel/blocks/fun/home.c)). A home's furniture uses `spawn_home_block`, its picks last
(`NULL, 0` if it has none); a block spawning its own model sets them with `set_block_picks` (bed.c):

```c
static const block_pick weapon_rack_picks[] = { { "steel", theme_pick_steel }, { "hilt", theme_pick_metal } };

entity spawn_zoxel_block_weapon_rack(ecs* world, entity realm, lint realm_seed) {
    const lint seed = seed_of(realm_seed, "weapon rack", 0);
    return spawn_home_block(world, realm, seed, "weapon rack", block_graph_weapon_rack,
        vary_color(realm_color(world, realm, (theme_pick) theme_pick_wood), seed, 0.5f), zox_id(BlockWeaponRack),
        block_picks(weapon_rack_picks));
}
```

- a material the theme has no pick for: add one in [colors.c](../../gam/zoxel/sys/colors.c), a harmony, a
  lightness and a chroma, as `theme_pick_steel { Split, Light, Muted }` (the metal's hue, lighter)
- a terrain block is a biome's: it takes the biome, the realm and the biome's seed (snow.c, sand.c)
- its feel its data: `BlockHealth`, `BlockCrumble`, a hit sound, `BlockFriction` if it's slippery (ice.c: a body on
  it drags and pushes that much of the ground's)
- its tag with the others in [src/blocks/com/_.c](../../src/blocks/com/_.c) (`zox_tag`, `zoxd_tag`), if anything
  looks for it (landfill finds a biome's `BlockSnow`)

## 4. Wire it in

- `#include "weapon_rack.c"` in [ins/_.c](../../gam/zoxel/blocks/ins/_.c), its graph spawned in
  `spawn_zoxel_block_graphs`
- its spawn last in [sys/realm.c](../../gam/zoxel/blocks/sys/realm.c) (a biome's in sys/biome.c): a block's index
  is its place, one put between moves the rest (saves remap them, but keep it last)

## 5. Its test case

A line in [tst/_.c](../../gam/zoxel/blocks/tst/_.c): its name, graph, a fill, a seed and the game's depth (5).

```c
    { "weapon rack", &block_graph_weapon_rack, { 120, 80, 45, 255 }, 12, 0, 0, { 0 }, 5 },
```

`bash bsh/tst.sh zoxel_block_graphs`: its vox has voxels, each in its palette (a `#define` past its swatches
fails), and another of its seed is the same voxel for voxel. Its swatches are white there (no realm). The engine's own graphs: `block_vox_graphs`.

## 6. Look at it

```sh
zox_tst_realms=2 zox_tst_blocks="weapon rack,crate,snow,sand" bash bsh/tool.sh view_realm_blocks
```

Up to 7 blocks by name, a row a realm seed, from a corner so 3 sides show: tst/debug/realm_blocks/realms.png.
Look at it before you call it done: its shape from the front, its colours in two realms (wood still woody, metal
metallic, in each realm's own hues).
