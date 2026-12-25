# Add a block

Follow the [weapon rack](../../gam/zoxel/blocks/ins/weapon_rack.c) from its palette to a rendered model.
Zoxel owns the design in [gam/zoxel/blocks](../../gam/zoxel/blocks/_.c). The engine provides
[graph helpers](../../src/models/ins/block_graphs.c), common terrain kinds and interactions such as
opening a door. See [realm data](realms.md) for the ownership boundary.

## 1. Define palette indices

Keep the palette, graph builder and realm spawn in one file under `gam/zoxel/blocks/ins/`. Index 1 uses
the block's `Color`. Additional indices follow the order in which the graph adds tints and swatches.

```c
#define weapon_rack_wood 1
#define weapon_rack_wood_dark 2
#define weapon_rack_steel 3
#define weapon_rack_hilt 4
entity block_graph_weapon_rack = 0;
```

## 2. Build the graph

Start `last` at the graph and pass its address to each operation. A tint scales the base color.
A swatch names a separate input that defaults to white until the realm supplies a color. A box takes
a corner and a size in sixteenths. Keep the result within 0–16 on each axis. Factor repeated shapes such as
swords into a local helper. See the [node catalogue](../howto/nodes.md) and [graph pattern](nodes.md).

Then say what each colour is made of, with a `block_graph_surface` each after the boxes. The flat colour gets planks and
grain (`surface_wood`), upright planks (`surface_staves`), a log's cut end (`surface_rings`), a lit rim, scratches and
rivets on a hoop (`surface_metal`), a weave (`surface_cloth`), strands (`surface_straw`) or pressed clay (`surface_clay`), all in shades of itself
([surfaces.c](../../src/models/gen/surfaces.c)). Each box is one piece of it, so draw a plank or a post as its own box.
A barrel or a jar is round: `block_graph_round` in place of a box.
Leave a colour out to keep it flat: soil, petals, glowing or see through glass, a sign's board under its words.

```c
entity spawn_block_graph_weapon_rack(ecs* world) {
    const entity graph = spawn_model_graph(world, 0, "block weapon rack", 0);
    entity last = graph;
    block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_tint(world, &last, fracture_dark_multiplier);
    block_graph_swatch(world, graph, &last, "steel", 0);     // the blades
    block_graph_swatch(world, graph, &last, "hilt", 0);
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 2 }, (byte3) { 16, 2, 9 }, weapon_rack_wood_dark);    // the base
    // Remaining posts, bars and outer swords omitted from this excerpt.
    block_graph_rack_sword(world, &last, 7, 11);
    block_graph_surface(world, &last, weapon_rack_wood, surface_wood);
    block_graph_surface(world, &last, weapon_rack_wood_dark, surface_wood);
    block_graph_surface(world, &last, weapon_rack_steel, surface_metal);
    block_graph_surface(world, &last, weapon_rack_hilt, surface_metal);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return graph;
}
```

Reuse a graph when only the colors change. [Snow](../../gam/zoxel/blocks/ins/snow.c) uses the sand graph.

A solid ground has no graph file: [spawn_model_motif](../../src/models/ins/block_motif.c) gives it a graph of its own, a
`motif` node, its child, deleted with it. The node's `NodeMotif` holds the pattern ([motifs.c](../../src/models/gen/motifs.c)),
its size, its gaps and how much its second and third colours take. Those colours come from its first, by the theme's links
([colors.md](../modules/colors.md)). A game gives each kind a `BlockMotifs`, the motifs it comes in and how it feels, as in
[motifs.c](../../gam/zoxel/blocks/fun/motifs.c): a family's blocks take a motif each (`block_motif_turn`), a named ground its
own, as [basalt.c](../../gam/zoxel/blocks/ins/basalt.c). `bash bsh/tool.sh view_realm_blocks` shows a change across realms.

## 3. Choose colors and a seed

Derive a [role seed](../engine/seeds.md). Each `block_pick` maps a graph input name to a theme pick.
Use [spawn_home_block](../../gam/zoxel/blocks/fun/home.c) for furniture, passing `NULL, 0` for no swatches.
A custom model can call `set_block_picks` directly, as in [bed.c](../../gam/zoxel/blocks/ins/bed.c).

```c
static const block_pick weapon_rack_picks[] = { { "steel", theme_pick_steel }, { "hilt", theme_pick_metal } };

entity spawn_zoxel_block_weapon_rack(ecs* world, entity realm, lint realm_seed) {
    const lint seed = seed_of(realm_seed, "weapon rack", 0);
    return spawn_home_block(world, realm, seed, "weapon rack", block_graph_weapon_rack,
        vary_color(realm_color(world, realm, (theme_pick) theme_pick_wood), seed, 0.5f), zox_id(BlockWeaponRack),
        block_picks(weapon_rack_picks));
}
```

Choose harmony, lightness and chroma in [colors.c](../../gam/zoxel/colors/sys/colors.c) if a material needs a
new pick. Steel shares metal's hue and uses greater lightness. Terrain blocks take a hue of the theme by their seed (`realm_seeded_color`).
Set physical properties on the definition, such as [friction for ice](../../gam/zoxel/blocks/ins/ice.c).

## 4. Register the definition

- Include the file and create its graph in [ins/_.c](../../gam/zoxel/blocks/ins/_.c).
- Append the spawn to [realm.c](../../gam/zoxel/blocks/sys/realm.c), a natural block to [families.c](../../gam/zoxel/blocks/sys/families.c)
  with the climate it suits ([biomes.md](../features/biomes.md)).
  Inserting a block in the middle shifts later indices and requires save remapping.
- If another system selects the kind, register its tag alongside [the other block tags](../../src/blocks/com/_.c).

## 5. Check the graph

Add a case with the name, graph, fill, seed and depth to [the game fixture](../../gam/zoxel/blocks/tst/_.c).

```c
    { "weapon rack", &block_graph_weapon_rack, { 120, 80, 45, 255 }, 12, 0, 0, { 0 }, 5 },
```

Run `bash bsh/tst.sh zoxel_block_graphs`. It checks for solid voxels, valid palette indices and identical
output from the same seed. The fixture uses white swatches because it has no realm. The corresponding
engine test is `block_vox_graphs`.

## 6. Inspect realm colors

```sh
bash bsh/tool.sh view_realm_blocks "weapon rack,crate,snow,sand" --realms 2
```

Open `tst/realm_blocks/realms.png`. Each row is a realm seed ([tools.md](../engine/tools.md)). Compare the silhouette and the contrast between wood, steel and hilts across both palettes.
