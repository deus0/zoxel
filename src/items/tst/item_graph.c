// tst: item_graph, a cookie made by the consumable item graph (consumables/ins/graph.c) and by the old route (its model
//  graph run by spawn_blueprint_models, then spawn_item_consumable), one seed and depth, both made in a system
//  - the graph's item links a model and the texture baked from it, its stat and value its run's inputs, its times its
//    consumable node's
//  - the two models the same voxels, the two baked textures the same size and lit pixels (both some)
//  - run: bash bsh/tst.sh item_graph
static entity zox_tst_item_graph_items[2];     // the graph's, the old route's
static entity zox_tst_item_graph_stat;

static byte zox_tst_item_graph_ready(ecs* world) {
    static int step;
    zox_tst_progress(step);
    if (!step) {
        if (!zox_valid(prefab_node_model) || !zox_valid(prefab_item_active) || !zox_valid(item_graph_consumable)) {
            return 0;
        }
        const byte depth = 4;
        const lint seed = 4242;
        zox_defer_begin();     // made in a system, as a realm's are
        const entity holder = zox_new();
        zox_tst_item_graph_stat = zox_new();
        const entity blueprint = spawn_model_nodegraph_cookie(world, holder, (color) { 200, 160, 90, 255 },
            (color) { 70, 40, 20, 255 });
        const StackValue values[] = { { "depth", { .b = depth } }, { "value", { .f = 5 } },
            { "blueprint", { .e = blueprint } }, { "stat", { .e = zox_tst_item_graph_stat } } };
        zox_tst_item_graph_items[0] = item_graph_run(world, item_graph_consumable, holder, "tst_cookie", seed, values, 4);
        const entity model = spawn_blueprint_models(world, holder, blueprint, seed, "tst_cookie_old", depth, 1).y;
        zox_tst_item_graph_items[1] = spawn_item_consumable(world, holder, "tst_cookie_old", model, depth, model,
            direction_front, zox_tst_item_graph_stat, 5, 0);
        zox_defer_end();
        step++;
        return 0;
    }
    zox_tst_waiting = "both cookies' models and icons made";
    for (int i = 0; i < 2; i++) {
        const entity item = zox_tst_item_graph_items[i];
        if (!zox_valid(item) || zox_has(zox_get_link(world, item, ModelLink), Generating) ||
            texture_generating(world, zox_get_link(world, item, TextureLink))) {
            return 0;
        }
    }
    return 1;
}

static int zox_tst_item_graph_voxels(ecs* world, entity model) {
    const byte depth = zox_getv(model, NodeDepth);
    const VoxelNode* tree = zox_get(model, VoxelNode);
    const int length = octree_size(depth);
    int count = 0;
    for (int x = 0; x < length; x++)
    for (int y = 0; y < length; y++)
    for (int z = 0; z < length; z++) {
        count += getv_VoxelNode(tree, depth, (byte3) { x, y, z }) != 0;
    }
    return count;
}

static int zox_tst_item_graph_pixels(ecs* world, entity texture) {
    const TextureData* data = zox_get(texture, TextureData);
    int count = 0;
    for (int i = 0; data && i < data->length; i++) {
        count += data->value[i].a != 0;
    }
    return count;
}

static void zox_tst_item_graph_check(ecs* world) {
    const entity item = zox_tst_item_graph_items[0];
    const entity model = zox_get_link(world, item, ModelLink);
    const entity texture = zox_get_link(world, item, TextureLink);
    zox_tst_check(zox_valid(model) && zox_has(model, VoxelNode), "its item links no model");
    zox_tst_check(zox_valid(texture) && zox_has(texture, TextureData), "its item links no texture");
    zox_tst_check(zox_get_link(world, texture, ModelLink) == model, "its texture isn't baked from its model");
    zox_tst_check(zox_get_link(world, item, ConsumeStat) == zox_tst_item_graph_stat &&
        zox_getv(item, ConsumeValue) == 5, "its stat or value [%.1f] isn't its run's", zox_getv(item, ConsumeValue));
    zox_tst_check(zox_getv(item, WarmupTime) == 0 && zox_getv(item, CooldownTime) == 1 && zox_getv(item, SwingTime) == 1,
        "its times aren't its consumable node's");
    const entity old_model = zox_get_link(world, zox_tst_item_graph_items[1], ModelLink);
    const entity old_texture = zox_get_link(world, zox_tst_item_graph_items[1], TextureLink);
    const int voxels = zox_tst_item_graph_voxels(world, model);
    const int old_voxels = zox_tst_item_graph_voxels(world, old_model);
    zox_tst_check(voxels > 0 && voxels == old_voxels, "its model has [%i] voxels, the old route's [%i]", voxels,
        old_voxels);
    const int2 size = zox_getv(texture, TextureSize);
    const int2 old_size = zox_getv(old_texture, TextureSize);
    const int pixels = zox_tst_item_graph_pixels(world, texture);
    const int old_pixels = zox_tst_item_graph_pixels(world, old_texture);
    zox_tst_check(int2_equals(size, old_size) && pixels > 0 && pixels == old_pixels,
        "its icon is [%ix%i] with [%i] lit pixels, the old route's [%ix%i] with [%i]", size.x, size.y, pixels,
        old_size.x, old_size.y, old_pixels);
    if (getenv("zox_tst_shot")) {   // both icons to look at: tst/items/item_graph/
        save_texture_to_bmp(zox_tst_path("icon_graph.bmp"), zox_get(texture, TextureData), size);
        save_texture_to_bmp(zox_tst_path("icon_old.bmp"), zox_get(old_texture, TextureData), old_size);
    }
}

void zox_tsts_item_graph(ecs* world) {
    zox_tst_add("item_graph", zox_tst_item_graph_ready, zox_tst_item_graph_check, 30);
    zox_tst_set_setup("item_graph", NULL, 1);
}
