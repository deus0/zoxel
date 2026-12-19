// the street lamp: 1 x 3 x 1 blocks, in towns beside roads (towns/sys/walls.c), its light seeded at its head there;
//  its graph the engine's (block_graph_lamp), its glass the realm's glow
static const block_pick lamp_picks[] = { { "glow", theme_pick_glow } };

entity spawn_zoxel_block_street_lamp(ecs* world, entity realm, lint realm_seed) {
    const lint seed = seed_of(realm_seed, "street lamp", 0);
    const color metal = vary_color(realm_color(world, realm, (theme_pick) theme_pick_metal), seed, 0.3f);
    const byte max_depth = block_furniture_depth(2);
    const entity model = spawn_model_lods_generated(world, realm, "street lamp", block_graph_lamp, metal, max_depth, seed);
    set_block_picks(world, realm, model, block_graph_lamp, block_picks(lamp_picks));
    const entity e = spawn_realm_block_model(world, realm, seed, "street lamp", metal, 1, max_depth, model, model,
        direction_front);
    zox_setv(e, BlockSize, ((int3) { 1, 3, 1 }));
    zox_setv(e, BlockLight, 220);
    zox_setv(e, BlockLightOffset, ((byte3) { 0, 2, 0 }));
    zox_add(e, BlockLamp);
    link_hit_sound(world, e, realm, &hit_sound_stone);
    return e;
}
