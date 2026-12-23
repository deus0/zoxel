// its palette's voxels: its Color (the first tint), then its swatches in order
#define barrel_wood 1
#define barrel_hoop 2
entity block_graph_barrel = 0;

// a block: round, a little wider in the middle, upright staves, two metal hoops round it; hollow, a u thick (it's
//  smashed), its lid set a u under its rim
entity spawn_block_graph_barrel(ecs* world) {
    const entity graph = spawn_model_graph(world, 0, "block barrel", 0);
    entity last = graph;
    block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_swatch(world, graph, &last, "hoop", 0);
    block_graph_round(world, &last, 1, (byte3) { 1, 0, 1 }, (byte3) { 14, 16, 14 }, 2, barrel_wood);
    block_graph_round(world, &last, 1, (byte3) { 1, 2, 1 }, (byte3) { 14, 2, 14 }, 0, barrel_hoop);
    block_graph_round(world, &last, 1, (byte3) { 1, 12, 1 }, (byte3) { 14, 2, 14 }, 0, barrel_hoop);
    block_graph_round(world, &last, 1, (byte3) { 2, 1, 2 }, (byte3) { 12, 13, 12 }, 2, 0);
    block_graph_round(world, &last, 1, (byte3) { 4, 15, 4 }, (byte3) { 8, 1, 8 }, 0, 0);
    block_graph_round(world, &last, 1, (byte3) { 4, 14, 4 }, (byte3) { 8, 1, 8 }, 0, barrel_wood);
    block_graph_surface(world, &last, barrel_wood, surface_staves);
    block_graph_surface(world, &last, barrel_hoop, surface_metal);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return graph;
}

// a home's barrel, its colour the realm's wood, its hoops its metal
static const block_pick barrel_picks[] = { { "hoop", theme_pick_metal } };

entity spawn_zoxel_block_barrel(ecs* world, entity realm, lint realm_seed) {
    const lint seed = home_block_seed(realm_seed, 6);
    const entity e = spawn_home_block(world, realm, seed, "barrel", block_graph_barrel,
        vary_color(realm_color(world, realm, (theme_pick) theme_pick_wood), seed, 0.5f), zox_id(BlockBarrel),
        block_picks(barrel_picks));
    set_smash_block(world, e, realm, (float2) { 7, 10 }, &break_sound_wood);
    return e;
}
