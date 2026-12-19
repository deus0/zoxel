// its palette's voxels: its wood (its Color), the wood's dark, the blades' steel, the hilts' dark metal
#define weapon_rack_wood 1
#define weapon_rack_wood_dark 2
#define weapon_rack_steel 3
#define weapon_rack_hilt 4
entity block_graph_weapon_rack = 0;

// a sword stood on its point in the rack: its blade from the base up, a crossguard, a grip, a pommel
static void block_graph_rack_sword(ecs* world, entity* last, byte x, byte guard_y) {
    block_graph_box(world, last, 1, (byte3) { x, 2, 7 }, (byte3) { 2, guard_y - 2, 1 }, weapon_rack_steel);
    block_graph_box(world, last, 1, (byte3) { x - 1, guard_y, 6 }, (byte3) { 4, 1, 3 }, weapon_rack_hilt);
    block_graph_box(world, last, 1, (byte3) { x, guard_y + 1, 7 }, (byte3) { 2, 2, 1 }, weapon_rack_wood_dark);
    block_graph_box(world, last, 1, (byte3) { x, guard_y + 3, 7 }, (byte3) { 2, 1, 1 }, weapon_rack_hilt);
}

// a block, its front +z: a wooden frame, a base, two posts at its back (-z) and two bars between them; three swords
//  stood in front of the bars, the middle one taller so the crossguards don't run together
entity spawn_block_graph_weapon_rack(ecs* world) {
    entity last = 0;
    const entity first = block_graph_node(world, &last, zox_id(ModelTintNode));
    block_graph_tint(world, &last, fracture_dark_multiplier);
    block_graph_swatch(world, &last, (color) { 190, 195, 205, 255 }, 0);  // the blades' steel
    block_graph_swatch(world, &last, (color) { 70, 70, 75, 255 }, 0);     // the hilts' dark metal
    block_graph_box(world, &last, 1, (byte3) { 0, 0, 2 }, (byte3) { 16, 2, 9 }, weapon_rack_wood_dark);    // the base
    block_graph_box(world, &last, 1, (byte3) { 1, 2, 3 }, (byte3) { 2, 14, 3 }, weapon_rack_wood);       // the posts
    block_graph_box(world, &last, 1, (byte3) { 13, 2, 3 }, (byte3) { 2, 14, 3 }, weapon_rack_wood);
    block_graph_box(world, &last, 1, (byte3) { 3, 5, 4 }, (byte3) { 10, 2, 2 }, weapon_rack_wood_dark);  // the bars
    block_graph_box(world, &last, 1, (byte3) { 3, 12, 4 }, (byte3) { 10, 2, 2 }, weapon_rack_wood_dark);
    block_graph_rack_sword(world, &last, 4, 9);
    block_graph_rack_sword(world, &last, 7, 11);
    block_graph_rack_sword(world, &last, 10, 9);
    block_graph_node(world, &last, zox_id(ModelEndNode));
    return spawn_model_graph(world, 0, "block weapon rack", first);
}

// a home's weapon rack, its wood the realm's
entity spawn_zoxel_block_weapon_rack(ecs* world, entity realm, lint realm_seed) {
    const lint seed = seed_of(realm_seed, "weapon rack", 0);
    return spawn_home_block(world, realm, seed, "weapon rack", block_graph_weapon_rack,
        vary_color(realm_color(world, realm, (theme_pick) theme_pick_wood), seed, 0.5f), zox_id(BlockWeaponRack));
}
