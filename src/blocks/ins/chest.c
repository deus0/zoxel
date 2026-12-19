// a chest: 1 x 1 x 1, one model, placed facing its placer (BlockFacing, its block data), in dungeons' treasure rooms
//  (dungeons/sys/chunks.c); opened, its lid cut from that model swings (vodes/chests: its graph the engine's,
//  block_graph_chest); its corners and latch the realm's gold
static const block_pick chest_picks[] = { { "gold", theme_pick_gold } };

entity spawn_zoxel_block_chest(ecs* world, entity realm, lint realm_seed) {
    const lint seed = seed_of(realm_seed, "chest", 0);
    const color wood = vary_color(realm_color(world, realm, (theme_pick) theme_pick_wood), seed, 0.3f);
    const byte max_depth = block_model_depth();
    const entity model = spawn_model_lods_generated(world, realm, "chest", block_graph_chest, wood, max_depth, seed);
    set_block_picks(world, realm, model, block_graph_chest, block_picks(chest_picks));
    const entity e = spawn_realm_block_model(world, realm, seed, "chest", wood, 1, max_depth, model, model, direction_front);
    zox_add(e, BlockChest);
    zox_add(e, BlockFacing);
    link_hit_sound(world, e, realm, &hit_sound_wood);
    return e;
}
