// its palette's voxels: its Color (the first tint), then its swatches in order
#define bookshelf_wood 1
#define bookshelf_book_red 2
#define bookshelf_book_blue 3
#define bookshelf_book_green 4
entity block_graph_bookshelf = 0;

// a block, stood on the one under it: a wooden frame, rows of books standing on its bottom and its shelf
entity spawn_block_graph_bookshelf(ecs* world) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_swatch(world, &last, (color) { 150, 60, 50, 255 }, 0);   // a book's red
    block_graph_swatch(world, &last, (color) { 60, 90, 150, 255 }, 0);  // a book's blue
    block_graph_swatch(world, &last, (color) { 80, 130, 60, 255 }, 0);  // a book's green
    block_graph_box(world, &last, 1, byte3_zero, (byte3) { 16, 2, 16 }, bookshelf_wood);
    block_graph_box(world, &last, 1, (byte3) { 0, 14, 0 }, (byte3) { 16, 2, 16 }, bookshelf_wood);
    block_graph_box(world, &last, 1, (byte3) { 0, 2, 0 }, (byte3) { 16, 12, 2 }, bookshelf_wood);
    block_graph_box(world, &last, 1, (byte3) { 0, 2, 2 }, (byte3) { 2, 12, 14 }, bookshelf_wood);
    block_graph_box(world, &last, 1, (byte3) { 14, 2, 2 }, (byte3) { 2, 12, 14 }, bookshelf_wood);
    block_graph_box(world, &last, 1, (byte3) { 2, 8, 2 }, (byte3) { 12, 1, 14 }, bookshelf_wood);
    const byte books[] = { bookshelf_book_red, bookshelf_book_blue, bookshelf_book_green };
    for (byte i = 0; i < 6; i++) {
        block_graph_box(world, &last, 1, (byte3) { 2 + 2 * i, 2, 4 }, (byte3) { 2, 6, 10 }, books[i % 3]);
        block_graph_box(world, &last, 1, (byte3) { 2 + 2 * i, 9, 4 }, (byte3) { 2, 5, 10 }, books[(i + 1) % 3]);
    }
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block bookshelf", first);
}

// a home's bookshelf, its colour the realm's wood
entity spawn_zoxel_block_bookshelf(ecs* world, entity realm, lint realm_seed) {
    const lint seed = home_block_seed(realm_seed, 5);
    return spawn_home_block(world, realm, seed, "bookshelf", block_graph_bookshelf,
        vary_color(realm_color(world, realm, (theme_pick) theme_pick_wood), seed, 0.5f), zox_id(BlockBookshelf));
}
