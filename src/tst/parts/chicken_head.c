static uint zox_tst_chicken_head_features(ecs* world, entity model) {
    const ColorRGBs* palette = zox_get(model, ColorRGBs);
    int3 size;
    byte* grid = model_voxels_grid(world, model, &size);
    int left_eye = 0, right_eye = 0, beak = 0, comb = 0;
    for (int z = 0; z < size.z; z++)
    for (int y = 0; y < size.y; y++)
    for (int x = 0; x < size.x; x++) {
        const byte voxel = wfc_get(grid, size, x, y, z);
        if (!voxel || voxel > palette->length) {
            continue;
        }
        const color_rgb color = palette->value[voxel - 1];
        if (color_rgb_equals(color, (color_rgb) { 34, 34, 34 })) {
            left_eye += x < size.x / 2 && !wfc_get(grid, size, x - 1, y, z);
            right_eye += x >= size.x / 2 && !wfc_get(grid, size, x + 1, y, z);
        } else if (color_rgb_equals(color, (color_rgb) { 255, 102, 0 })) {
            beak += !wfc_get(grid, size, x, y, z + 1);
        } else if (color_rgb_equals(color, (color_rgb) { 255, 0, 0 })) {
            comb += y >= size.y * 2 / 3 && !wfc_get(grid, size, x, y + 1, z);
        }
    }
    zox_tst_check(left_eye && right_eye && beak && comb,
        "seed %u exposed features: eyes %i/%i, beak %i, comb %i",
        (uint) zox_getv(model, Seed), left_eye, right_eye, beak, comb);
    uint hash = 2166136261u;
    for (int i = 0; i < int3_array_size(size); i++) {
        hash = (hash ^ grid[i]) * 16777619u;
    }
    free(grid);
    return hash;
}

// Compare the two WFC2 modes at the same three seeds, with the source models in the first column.
static byte zox_tst_chicken_head_views_ready(ecs* world) {
    static entity models[8];
    static double began;
    static byte generated;
    if (!models[0]) {
        if (!zox_tst_views_app_ready(world) || !files_hashmap_voxes || !files_are_ready(world, main_app)) {
            return 0;
        }
        models[1] = string_hashmap_get(files_hashmap_voxes, new_string_data("chicken"));
        if (!zox_valid(models[1])) {
            zox_tst_check(0, "chicken.vox is missing");
            return 1;
        }
        models[0] = spawn_vox_lods(world, 0, "human_head_source", 4, NULL);
        const entity blueprint = spawn_blueprint_head(world, byte3_single(16), 4,
            (color) { 174, 121, 94, 255 }, (color) { 30, 30, 30, 255 });
        model_graph_run(world, blueprint, models[0]);
        return 0;
    }
    if (!models[2]) {
        if (zox_has(models[0], Generating)) {
            return 0;
        }
        const entity chicken = get_model_vox(world, models[1]);
        const entity shaped = spawn_blueprint_chicken_head(world, 0, models[0], chicken);
        const entity blend = spawn_blueprint_chicken_head(world, 0, models[0], chicken);
        if (getenv("zox_tst_wfc2_metrics")) {
            zox_tst_measure_wfc2(world, models[0], chicken, zox_get_link(world, shaped, NodeLink));
        }
        const entity mode = find_node_variable(world, blend, "mode");
        zox_setv(mode, ByteValue, wfc2_blend);
        for (int i = 2; i < 8; i++) {
            models[i] = spawn_vox_lods(world, 0, "chicken_head", 4, NULL);
            zox_set(models[i], Seed, { 23 + (i - 2) % 3 });
            model_graph_run(world, i < 5 ? shaped : blend, models[i]);
        }
        began = get_time_ms();
        return 0;
    }
    if (!generated) {
        for (int i = 2; i < 8; i++) {
            if (zox_has(models[i], Generating)) {
                zox_tst_waiting = "the chicken head graph runs";
                return 0;
            }
        }
        zox_log("[tst] [metric] 6 WFC2 graph runs (3 Shaped, 3 Blend) took %.2f ms wall time", get_time_ms() - began);
        const uint first = zox_tst_chicken_head_features(world, models[2]);
        byte varied = 0;
        for (int i = 3; i < 5; i++) {
            varied |= first != zox_tst_chicken_head_features(world, models[i]);
        }
        zox_tst_check(varied, "different seeds generated identical Shaped chicken heads");
        const entity comparison[] = { models[0], models[2], models[3], models[4], models[1], models[5], models[6], models[7] };
        zox_tst_model_views_compare(comparison, 8);
        generated = 1;
    }
    return zox_tst_model_views_ready(world);
}
