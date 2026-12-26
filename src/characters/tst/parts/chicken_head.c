static byte zox_tst_head_voxel(const VoxelNode* tree, byte depth, int3 size, int x, int y, int z) {
    if (x < 0 || y < 0 || z < 0 || x >= size.x || y >= size.y || z >= size.z) {
        return 0;
    }
    return getv_VoxelNode(tree, depth, (byte3) { x, y, z });
}

static uint zox_tst_chicken_head_features(ecs* world, entity model) {
    const ColorRGBs* palette = zox_get(model, ColorRGBs);
    const byte depth = zox_getv(model, NodeDepth);
    const int length = octree_size(depth);
    const int3 chunk = zox_getv(model, ChunkSize);
    const int3 size = { int_min(chunk.x, length), int_min(chunk.y, length), int_min(chunk.z, length) };
    const VoxelNode* tree = zox_get(model, VoxelNode);
    spinlock* lock = zox_octree_lock(world, model);
    zox_octree_lock_begin(lock);
    uint hash = 2166136261u;
    int left_eye = 0, right_eye = 0, beak = 0, comb = 0;
    for (int z = 0; z < size.z; z++)
    for (int y = 0; y < size.y; y++)
    for (int x = 0; x < size.x; x++) {
        const byte voxel = zox_tst_head_voxel(tree, depth, size, x, y, z);
        hash = (hash ^ voxel) * 16777619u;
        if (!voxel || voxel > palette->length) {
            continue;
        }
        const color_rgb color = palette->value[voxel - 1];
        if (color_rgb_equals(color, (color_rgb) { 34, 34, 34 })) {
            left_eye += x < size.x / 2 && !zox_tst_head_voxel(tree, depth, size, x - 1, y, z);
            right_eye += x >= size.x / 2 && !zox_tst_head_voxel(tree, depth, size, x + 1, y, z);
        } else if (color_rgb_equals(color, (color_rgb) { 255, 102, 0 })) {
            beak += !zox_tst_head_voxel(tree, depth, size, x, y, z + 1);
        } else if (color_rgb_equals(color, (color_rgb) { 255, 0, 0 })) {
            comb += y >= size.y * 2 / 3 && !zox_tst_head_voxel(tree, depth, size, x, y + 1, z);
        }
    }
    zox_octree_lock_end(lock);
    zox_tst_check(left_eye && right_eye && beak && comb,
        "seed %u exposed features: eyes %i/%i, beak %i, comb %i",
        (uint) zox_getv(model, Seed), left_eye, right_eye, beak, comb);
    return hash;
}

static void zox_tst_head_matches(ecs* world, entity a, entity b, byte depth) {
    const VoxelNode* first = zox_get(a, VoxelNode);
    const VoxelNode* second = zox_get(b, VoxelNode);
    const int length = octree_size(depth);
    int different = 0;
    for (int z = 0; z < length; z++)
    for (int y = 0; y < length; y++)
    for (int x = 0; x < length; x++) {
        const byte3 p = { x, y, z };
        different += getv_VoxelNode(first, depth, p) != getv_VoxelNode(second, depth, p);
    }
    zox_tst_check(!different, "shared head changed [%i] voxels at depth [%i]", different, depth);
}

// Compare the two WFC2 modes at the same three seeds, with the source models in the first column.
static byte zox_tst_chicken_head_views_ready(ecs* world) {
    static entity models[8];
    static entity reference, library;
    static double began;
    static byte generated;
    static byte depth = 4;
    static int running;
    static int seeds = 3;
    static entity graphs[2];
    if (!models[0]) {
        if (!zox_tst_views_app_ready(world) || !files_hashmap_voxes || !files_are_ready(world, main_app)) {
            return 0;
        }
        models[1] = string_hashmap_get(files_hashmap_voxes, new_string_data("chicken"));
        if (!zox_valid(models[1])) {
            zox_tst_check(0, "chicken.vox is missing");
            return 1;
        }
        const char* depth_text = getenv("zox_tst_chicken_head_depth");
        if (depth_text) {
            depth = int_clamp(atoi(depth_text), 4, 6);
        }
        const char* extent_text = getenv("zox_tst_chicken_head_extent");
        const int limit = octree_size(depth);
        const int extent = extent_text ? int_clamp(atoi(extent_text), 8, limit) : limit;
        seeds = getenv("zox_tst_chicken_head_single_seed") ? 1 : 3;
        models[0] = spawn_vox_lods(world, 0, "human_head_source", depth, NULL);
        const int authoring_limit = octree_size(nodegraph_max_depth);
        const int authoring_extent = extent_text ? (extent * authoring_limit + limit / 2) / limit :
            int_min(limit, authoring_limit);
        library = zox_new();
        zox_set_parent_non_fragment(world, library, main_app);
        spawn_realm_shapes(world, library);
        const byte3 authoring_size = byte3_single(authoring_extent);
        const color skin = { 174, 121, 94, 255 }, eyes = { 30, 30, 30, 255 };
        const entity blueprint = spawn_blueprint_head_in_realm(world, library, authoring_size, nodegraph_max_depth, skin, eyes, (color) { 0 });
        model_graph_run(world, blueprint, models[0]);
        reference = spawn_vox_lods(world, 0, "human_head_reference", depth, NULL);
        const char* path = zox_tst_path("shared_head.graph");
        if (!save_nodegraph(world, blueprint, path)) {
            zox_tst_check(0, "a fitted head blueprint could not be saved");
            return 1;
        }
        const entity loaded = load_nodegraph(world, library, path);
        if (!zox_valid(loaded)) {
            zox_tst_check(0, "a fitted head blueprint could not be reloaded");
            return 1;
        }
        model_graph_run(world, loaded, reference);
        return 0;
    }
    if (!models[2]) {
        if (zox_has(models[0], Generating) || zox_has(reference, Generating)) {
            return 0;
        }
        zox_tst_head_matches(world, models[0], reference, depth);
        const entity chicken = get_model_vox(world, models[1]);
        const entity shaped = spawn_blueprint_chicken_head(world, getenv("zox_tst_wfc2_unconstrained") ? 0 : library, models[0], chicken);
        const entity blend = spawn_blueprint_chicken_head(world, getenv("zox_tst_wfc2_unconstrained") ? 0 : library, models[0], chicken);
        graphs[0] = shaped;
        graphs[1] = blend;
        if (getenv("zox_tst_wfc2_structure_baseline")) {
            for (int i = 0; i < 2; i++) {
                const entity node = zox_get_link(world, graphs[i], NodeLink);
                zox_setv(node, WfcRules, zox_getv(node, WfcRules) & ~wfc_rule_target_volume);
            }
        }
        if (getenv("zox_tst_wfc2_metrics")) {
            zox_tst_measure_wfc2(world, models[0], chicken, zox_get_link(world, shaped, NodeLink),
                child_named(world, library, zox_id(Shape3), "head"));
        }
        const entity mode = find_node_variable(world, blend, "mode");
        zox_setv(mode, ByteValue, wfc2_blend);
        for (int i = 2; i < 2 + 2 * seeds; i++) {
            models[i] = spawn_vox_lods(world, 0, "chicken_head", depth, NULL);
            zox_set(models[i], Seed, { 23 + (i - 2) % seeds });
            if (depth < 6 || i == 2) {
                model_graph_run(world, i < 2 + seeds ? shaped : blend, models[i]);
            }
        }
        running = depth < 6 ? 1 + 2 * seeds : 2;
        began = get_time_ms();
        return 0;
    }
    if (!generated) {
        zox_tst_progress(running);
        for (int i = 2; i <= running; i++) {
            if (zox_has(models[i], Generating)) {
                zox_tst_waiting = "the chicken head graph runs";
                return 0;
            }
        }
        if (running < 1 + 2 * seeds) {
            running++;
            model_graph_run(world, graphs[running >= 2 + seeds], models[running]);
            return 0;
        }
        zox_log("[tst] [metric] %i WFC2 graph runs (%i per mode) took %.2f ms wall time",
            2 * seeds, seeds, get_time_ms() - began);
        const uint first = zox_tst_chicken_head_features(world, models[2]);
        byte varied = 0;
        for (int i = 3; i < 2 + seeds; i++) {
            varied |= first != zox_tst_chicken_head_features(world, models[i]);
        }
        if (seeds > 1) {
            zox_tst_check(varied, "different seeds generated identical Shaped chicken heads");
        }
        entity comparison[8] = { models[0] };
        comparison[1 + seeds] = models[1];
        for (int i = 0; i < seeds; i++) {
            comparison[1 + i] = models[2 + i];
            comparison[2 + seeds + i] = models[2 + seeds + i];
        }
        zox_tst_model_views_compare(comparison, 2 + 2 * seeds);
        generated = 1;
    }
    return zox_tst_model_views_ready(world);
}
