// tst: body_height, a body fits its character's height (body_parts_fit_scale, sys/combine.c)
//  - a small fixture, no game: two parts stacked (legs, then a chest on them, 30 voxels each) and a hat on top (gear)
//  - at 1.5m and 1.9m the body's top in world units is its height (a block's a metre, default_vox_scale units), the hat
//    not counted
//  - run: bash bsh/tst.sh body_height
float zox_tst_body_height_units[2];     // the body's top at 1.5m and 1.9m, world units

// its top in world units, scaled to fit metres
static float zox_tst_body_height_fit(ecs* world, float metres) {
    const byte heights_of[3] = { 30, 30, 20 };
    CombinePositions positions = { 0 };
    CombineHeights heights = { 0 };
    entity_array_d* slots = create_entity_array_d(3);
    for (byte i = 0; i < 3; i++) {
        add_to_CombinePositions(&positions, (byte3) { 0, 30 * i, 0 });
        add_to_CombineHeights(&heights, heights_of[i]);
        const entity slot = zox_new();
        if (i == 2) {
            zox_add(slot, EquipSlot);
        }
        entity_array_d_add(slots, slot);
    }
    const float fit = body_parts_fit_scale(world, &positions, &heights, slots, metres);
    for (byte i = 0; i < 3; i++) {
        zox_delete(slots->data[i]);
    }
    dispose_CombinePositions(&positions);
    dispose_CombineHeights(&heights);
    dispose_entity_array_d(slots);
    return 60 * fit / octree_size(body_limb_depth() + 2);
}

byte zox_tst_body_height_ready(ecs* world) {
    zox_tst_body_height_units[0] = zox_tst_body_height_fit(world, 1.5f);
    zox_tst_body_height_units[1] = zox_tst_body_height_fit(world, 1.9f);
    return 1;
}

void zox_tst_body_height_check(ecs* world) {
    (void) world;
    const float* units = zox_tst_body_height_units;
    zox_log("[tst] body_height: 1.5m is [%.4f] units tall, 1.9m [%.4f]", units[0], units[1]);
    zox_tst_check(fabsf(units[0] - 1.5f * default_vox_scale) < 0.001f, "a 1.5m body is [%.4f] units, not [%.4f]",
        units[0], 1.5f * default_vox_scale);
    zox_tst_check(fabsf(units[1] - 1.9f * default_vox_scale) < 0.001f, "a 1.9m body is [%.4f] units, not [%.4f]",
        units[1], 1.9f * default_vox_scale);
}

void zox_tsts_body_height(ecs* world) {
    zox_tst_add("body_height", zox_tst_body_height_ready, zox_tst_body_height_check, 30);
    zox_tst_set_setup("body_height", NULL, 1);
}
