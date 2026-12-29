// its palette's voxels: its Color (the first tint), then its swatches in order
#define bookshelf_wood 1
#define bookshelf_cloth 2
#define bookshelf_leather 3
#define bookshelf_dye 4
entity block_graph_bookshelf = 0;

// a block, stood on the one under it: a wooden frame, rows of books standing on its bottom and its shelf
entity spawn_block_graph_bookshelf(ecs* world) {
    const entity graph = spawn_model_graph(world, 0, "block bookshelf", 0);
    entity last = graph;
    block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_swatch(world, graph, &last, "cloth", 0);     // its books' covers
    block_graph_swatch(world, graph, &last, "leather", 0);
    block_graph_swatch(world, graph, &last, "dye", 0);
    block_graph_box(world, &last, 1, byte3_zero, (byte3) { 16, 2, 16 }, bookshelf_wood);
    block_graph_box(world, &last, 1, (byte3) { 0, 14, 0 }, (byte3) { 16, 2, 16 }, bookshelf_wood);
    block_graph_box(world, &last, 1, (byte3) { 0, 2, 0 }, (byte3) { 16, 12, 2 }, bookshelf_wood);
    block_graph_box(world, &last, 1, (byte3) { 0, 2, 2 }, (byte3) { 2, 12, 14 }, bookshelf_wood);
    block_graph_box(world, &last, 1, (byte3) { 14, 2, 2 }, (byte3) { 2, 12, 14 }, bookshelf_wood);
    block_graph_box(world, &last, 1, (byte3) { 2, 8, 2 }, (byte3) { 12, 1, 14 }, bookshelf_wood);
    const byte books[] = { bookshelf_cloth, bookshelf_leather, bookshelf_dye };
    for (byte i = 0; i < 6; i++) {
        block_graph_box(world, &last, 1, (byte3) { 2 + 2 * i, 2, 4 }, (byte3) { 2, 6, 10 }, books[i % 3]);
        block_graph_box(world, &last, 1, (byte3) { 2 + 2 * i, 9, 4 }, (byte3) { 2, 5, 10 }, books[(i + 1) % 3]);
    }
    block_graph_surface(world, &last, bookshelf_wood, surface_wood);
    block_graph_surface(world, &last, bookshelf_cloth, surface_cloth);
    block_graph_surface(world, &last, bookshelf_leather, surface_cloth);
    block_graph_surface(world, &last, bookshelf_dye, surface_cloth);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return graph;
}

// a home's bookshelf, its colour the realm's wood, its books three of its colours
static const block_pick bookshelf_picks[] = { { "cloth", theme_pick_cloth }, { "leather", theme_pick_leather },
    { "dye", theme_pick_dye } };

entity spawn_zoxel_block_bookshelf(ecs* world, entity realm, lint realm_seed) {
    const lint seed = home_block_seed(realm_seed, 5);
    const entity e = spawn_home_block(world, realm, seed, "bookshelf", block_graph_bookshelf,
        vary_color(realm_color(world, realm, (theme_pick) theme_pick_wood), seed, 0.5f), zox_id(BlockBookshelf),
        block_picks(bookshelf_picks));
    zox_add(e, BlockDecor);
    return e;
}
