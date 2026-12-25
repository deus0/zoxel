// its palette's voxels: its Color (the first tint), then the frame's shade and its board
#define sign_wood 1
#define sign_wood_dark 2
#define sign_panel 3

static inline entity sign_graph_begin(ecs* world, entity parent, const char* name, entity* last) {
    const entity graph = spawn_model_graph(world, parent, name, 0);
    *last = graph;
    block_graph_node(world, last, zox_id(ModelTintNode));
    block_graph_tint(world, last, fracture_dark_multiplier);
    block_graph_swatch(world, graph, last, "board", 0);
    return graph;
}

// its board, 16 x 10 with its low back corner at y and z, its frame a voxel past it. The board has no grain: its words
//  are read on it
static inline void sign_graph_board(ecs* world, entity* last, byte y, byte z) {
    block_graph_box(world, last, 1, (byte3) { 1, y + 1, z }, (byte3) { 14, 8, 2 }, sign_panel);
    block_graph_box(world, last, 1, (byte3) { 0, y, z }, (byte3) { 16, 1, 3 }, sign_wood_dark);
    block_graph_box(world, last, 1, (byte3) { 0, y + 9, z }, (byte3) { 16, 1, 3 }, sign_wood_dark);
    block_graph_box(world, last, 1, (byte3) { 0, y + 1, z }, (byte3) { 1, 8, 3 }, sign_wood_dark);
    block_graph_box(world, last, 1, (byte3) { 15, y + 1, z }, (byte3) { 1, 8, 3 }, sign_wood_dark);
    block_graph_surface(world, last, sign_wood, surface_wood);
    block_graph_surface(world, last, sign_wood_dark, surface_wood);
}

// a sign stood on the ground: its board (front +z) on a stick
entity spawn_block_graph_sign(ecs* world, entity realm) {
    entity last;
    const entity graph = sign_graph_begin(world, realm, "block sign", &last);
    block_graph_box(world, &last, 1, (byte3) { 7, 0, 7 }, (byte3) { 2, 6, 2 }, sign_wood);
    sign_graph_board(world, &last, 6, 7);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return graph;
}

// one hung on a block's side: its board flat on it, at the voxel's back
entity spawn_block_graph_sign_mounted(ecs* world, entity realm) {
    entity last;
    const entity graph = sign_graph_begin(world, realm, "block sign mounted", &last);
    sign_graph_board(world, &last, 3, 0);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return graph;
}

static const block_pick sign_picks[] = { { "board", theme_pick_cut_wood } };

// one of a sign's two blocks, its wood the realm's: walked through, its words on its board (vodes/signs) in the realm's dark
static inline entity spawn_sign_block(ecs* world, entity realm, lint seed, const char* name, entity graph, entity tag,
    float3 board)
{
    const entity e = spawn_home_block(world, realm, seed, name, graph,
        vary_color(realm_color(world, realm, (theme_pick) theme_pick_wood), seed, 0.5f), tag, block_picks(sign_picks));
    zox_setv(e, BlockCollider, zox_block_air);
    zox_setv(e, SignBoardPosition, board);
    zox_setv(e, SignBoardSize, ((float2) { 14.0f / 16, 8.0f / 16 }));
    zox_setv(e, FontFillColor, realm_color(world, realm, (theme_pick) theme_pick_shadow));
    return e;
}

// a sign, its graphs the realm's children: the block its item stands on the ground, and the one it hangs on a side
entity spawn_zoxel_block_sign(ecs* world, entity realm, lint realm_seed) {
    const lint seed = seed_of(realm_seed, "sign", 0);
    const entity e = spawn_sign_block(world, realm, seed, "sign", spawn_block_graph_sign(world, realm), zox_id(BlockSign),
        (float3) { 0, 3.0f / 16, 1.0f / 16 });
    const entity mounted = spawn_sign_block(world, realm, seed, "sign mounted",
        spawn_block_graph_sign_mounted(world, realm),
        zox_id(BlockSignMounted), (float3) { 0, 0, -6.0f / 16 });
    zox_add(mounted, BlockMounted);
    zox_link(world, e, BlockSideLink, mounted);
    return e;
}
