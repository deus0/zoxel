// its palette's voxels: its Color (the first tint), then its swatches in order
#define torch_wood 1
#define torch_ember 2
#define torch_flame 3
#define torch_metal 4
#define torch_light 245

static inline entity torch_graph_begin(ecs* world, entity realm, const char* name, entity* last) {
    const entity graph = spawn_model_graph(world, realm, name, 0);
    *last = graph;
    block_graph_node(world, last, zox_id(ModelTintNode));
    block_graph_swatch(world, graph, last, "ember", 0);
    block_graph_swatch(world, graph, last, "flame", 255);
    block_graph_swatch(world, graph, last, "metal", 0);
    return graph;
}

// its head: a metal band round the stick's end, embers in it round a flame, its low back corner at: all of it round, as smooth
//  as Block Res is fine
static inline void torch_graph_head(ecs* world, entity* last, byte3 at) {
    block_graph_round(world, last, 1, at, (byte3) { 4, 2, 4 }, 0, torch_metal);
    block_graph_round(world, last, 1, (byte3) { at.x, at.y + 1, at.z }, (byte3) { 4, 2, 4 }, 0, torch_ember);
    block_graph_round(world, last, 1, (byte3) { at.x + 1, at.y + 2, at.z + 1 }, (byte3) { 2, 3, 2 }, 0, torch_flame);
}

static inline void torch_graph_end(ecs* world, entity* last) {
    block_graph_surface(world, last, torch_wood, surface_wood);
    block_graph_surface(world, last, torch_metal, surface_metal);
    block_graph_node(world, last, zox_id(ModelEndNode));
}

// a torch stood on the ground: a stick, its head on it
entity spawn_block_graph_torch(ecs* world, entity realm) {
    entity last;
    const entity graph = torch_graph_begin(world, realm, "block torch", &last);
    block_graph_round(world, &last, 1, (byte3) { 7, 0, 7 }, (byte3) { 2, 10, 2 }, 0, torch_wood);
    torch_graph_head(world, &last, (byte3) { 6, 9, 6 });
    torch_graph_end(world, &last);
    return graph;
}

// one on a block's side: it leans out from the voxel's back, one out every three up, its head with its stick, a bracket on
//  the wall holding it
entity spawn_block_graph_torch_mounted(ecs* world, entity realm) {
    entity last;
    const entity graph = torch_graph_begin(world, realm, "block torch mounted", &last);
    block_graph_box(world, &last, 1, (byte3) { 6, 3, 0 }, (byte3) { 4, 3, 1 }, torch_metal);
    block_graph_leaning(world, &last, 1, (byte3) { 7, 3, 0 }, (byte3) { 2, 9, 5 }, 3, torch_wood);
    block_graph_leaning(world, &last, 1, (byte3) { 6, 9, 1 }, (byte3) { 4, 3, 5 }, 1, torch_metal);
    block_graph_leaning(world, &last, 1, (byte3) { 6, 10, 1 }, (byte3) { 4, 3, 5 }, 1, torch_ember);
    block_graph_leaning(world, &last, 1, (byte3) { 7, 12, 3 }, (byte3) { 2, 3, 3 }, 1, torch_flame);
    torch_graph_end(world, &last);
    return graph;
}

static const block_pick torch_picks[] = { { "ember", theme_pick_shadow }, { "flame", theme_pick_glow }, { "metal", theme_pick_metal } };

// one of a torch's two blocks, its wood the realm's, its flames the realm's glow: walked through
static inline entity spawn_torch_block(ecs* world, entity realm, lint seed, const char* name, entity graph, entity tag,
    float3 fire)
{
    const entity e = spawn_home_block(world, realm, seed, name, graph,
        vary_color(realm_color(world, realm, (theme_pick) theme_pick_wood), seed, 0.5f), tag, block_picks(torch_picks));
    zox_setv(e, BlockCollider, zox_block_air);
    zox_setv(e, BlockLight, torch_light);
    zox_setv(e, BlockFire, fire);
    zox_setv(e, BlockFireColor, realm_color(world, realm, (theme_pick) theme_pick_glow));
    return e;
}

// a torch, its graphs the realm's children: the block its item stands on the ground, and the one it leans from a side
entity spawn_zoxel_block_torch(ecs* world, entity realm, lint realm_seed) {
    const lint seed = seed_of(realm_seed, "torch", 0);
    const entity e = spawn_torch_block(world, realm, seed, "torch", spawn_block_graph_torch(world, realm),
        zox_id(BlockTorch), (float3) { 0, 6.0f / 16, 0 });
    const entity mounted = spawn_torch_block(world, realm, seed, "torch mounted", spawn_block_graph_torch_mounted(world, realm),
        zox_id(BlockTorchMounted), (float3) { 0, 7.0f / 16, -3.5f / 16 });
    zox_add(mounted, BlockMounted);
    zox_link(world, e, BlockSideLink, mounted);
    return e;
}
