// its palette's voxels: its Color (the first tint), then its swatches in order
#define woodpile_bark 1
#define woodpile_end 2
entity block_graph_woodpile = 0;

// a block: logs lying along x, three rows of 4, 3 and 2, each row offset 2 on z so its logs nest in the ones
//  under it, each log's end faces lighter than its bark
entity spawn_block_graph_woodpile(ecs* world) {
    const entity graph = spawn_model_graph(world, 0, "block woodpile", 0);
    entity last = graph;
    block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_swatch(world, graph, &last, "end", 0);     // the log ends' cut wood
    // the bottom row, 4 logs
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 0 }, (byte3) { 16, 4, 4 }, woodpile_bark);
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 0 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 15, 0, 0 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 4 }, (byte3) { 16, 4, 4 }, woodpile_bark);
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 4 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 15, 0, 4 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 8 }, (byte3) { 16, 4, 4 }, woodpile_bark);
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 8 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 15, 0, 8 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 12 }, (byte3) { 16, 4, 4 }, woodpile_bark);
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 12 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 15, 0, 12 }, (byte3) { 1, 4, 4 }, woodpile_end);
    // the middle row, 3 logs, offset 2 on z so they nest in the gaps below
    block_graph_box(world, &last, 1, (byte3) { 0, 4, 2 }, (byte3) { 16, 4, 4 }, woodpile_bark);
    block_graph_box(world, &last, 1, (byte3) { 0, 4, 2 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 15, 4, 2 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 0, 4, 6 }, (byte3) { 16, 4, 4 }, woodpile_bark);
    block_graph_box(world, &last, 1, (byte3) { 0, 4, 6 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 15, 4, 6 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 0, 4, 10 }, (byte3) { 16, 4, 4 }, woodpile_bark);
    block_graph_box(world, &last, 1, (byte3) { 0, 4, 10 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 15, 4, 10 }, (byte3) { 1, 4, 4 }, woodpile_end);
    // the top row, 2 logs
    block_graph_box(world, &last, 1, (byte3) { 0, 8, 4 }, (byte3) { 16, 4, 4 }, woodpile_bark);
    block_graph_box(world, &last, 1, (byte3) { 0, 8, 4 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 15, 8, 4 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 0, 8, 8 }, (byte3) { 16, 4, 4 }, woodpile_bark);
    block_graph_box(world, &last, 1, (byte3) { 0, 8, 8 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_box(world, &last, 1, (byte3) { 15, 8, 8 }, (byte3) { 1, 4, 4 }, woodpile_end);
    block_graph_surface(world, &last, woodpile_bark, surface_wood);
    block_graph_surface(world, &last, woodpile_end, surface_rings);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return graph;
}

// a home's woodpile, its colour the realm's wood, its logs' ends its pale cut wood
static const block_pick woodpile_picks[] = { { "end", theme_pick_cut_wood } };

entity spawn_zoxel_block_woodpile(ecs* world, entity realm, lint realm_seed) {
    const lint seed = home_block_seed(realm_seed, 10);
    return spawn_home_block(world, realm, seed, "woodpile", block_graph_woodpile,
        vary_color(realm_color(world, realm, (theme_pick) theme_pick_wood), seed, 0.5f), zox_id(BlockWoodpile),
        block_picks(woodpile_picks));
}
