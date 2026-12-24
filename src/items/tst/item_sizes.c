// tst: item_sizes, vox items (cookies, grass, mushrooms) held or dropped are as big as each other
//  - each realm item with a vox model: its model's solid voxels' extent (item_vox_extent, what scales it) and its
//      mesh's vertices' extent, logged; they match, or it's scaled by the wrong size (grass was half a mushroom)
//  - small things (a cookie, a coin, a potion): at most half their grid of voxels a side, each held as wide as the
//      holder's (they were as big in the hand as a head)
//  - a realm of its own (world_only.c, no game, no player)
//  - run: bash bsh/tst.sh item_sizes

#define zox_tst_small_items 3
static entity zox_tst_item_sizes_small[zox_tst_small_items];

static entity zox_tst_item_sizes_spawn(ecs* world, entity model) {
    const entity item = zox_ins(world, prefab_item);
    zox_add(item, ItemVox);
    zox_link(world, item, ModelLink, model);
    zox_set_parent(world, item, zox_tst_world_realm);
    return item;
}

static void zox_tst_item_sizes_spawn_small(ecs* world) {
    const entity realm = zox_tst_world_realm;
    zox_defer_begin();     // made in a system, as a realm's are
    const entity graphs[zox_tst_small_items] = {
        spawn_model_nodegraph_cookie(world, realm, color_white, color_black),
        spawn_model_nodegraph_coin(world, realm, color_red),
        spawn_model_nodegraph_potion(world, realm, color_white, color_red, color_black) };
    const char* names[zox_tst_small_items] = { "fixture cookie", "fixture coin", "fixture potion" };
    for (int i = 0; i < zox_tst_small_items; i++) {
        const entity model = spawn_vox_lods(world, realm, names[i], block_depth, NULL);
        zox_setv(model, Seed, 666 + i);
        model_graph_run(world, graphs[i], model);
        zox_tst_item_sizes_small[i] = zox_tst_item_sizes_spawn(world, model);
        zox_set_unique_name(zox_tst_item_sizes_small[i], names[i]);
    }
    zox_defer_end();
}

static void zox_tst_item_sizes_small_check(ecs* world) {
    const float voxel = 0.02f;
    for (int i = 0; i < zox_tst_small_items; i++) {
        const entity item = zox_tst_item_sizes_small[i];
        const entity model = zox_get_link(world, item, ModelLink);
        int3 low, high;
        if (!vox_filled_bounds(world, model, &low, &high)) {
            zox_tst_check(0, "[%s] has no voxels", zox_getn(item));
            continue;
        }
        const int3 size = int3_add(int3_sub(high, low), int3_single(1));
        const int most = int_max(size.x, int_max(size.y, size.z)), grid = octree_size(zox_getv(model, NodeDepth));
        const float held = item_held_size(world, item, voxel, 1);
        zox_log("[tst] [metric] item_sizes [%s] [%ix%ix%i] voxels of [%i], held [%.3f]", zox_getn(item), size.x, size.y,
            size.z, grid, held);
        zox_tst_check(most * 2 <= grid, "[%s] is [%i] voxels, over half its grid [%i]", zox_getn(item), most, grid);
        zox_tst_check(fabsf(held - most * voxel) < 0.0001f, "[%s] is held [%.3f] across, not [%i] of its holder's voxels",
            zox_getn(item), held, most);
    }
}

// the realm's vox items with a mesh, and their meshes' vertices
static inline int zox_tst_item_sizes_meshed(ecs* world, entity realm, int* vertices) {
    int count = 0;
    *vertices = 0;
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity item = it.entities[i];
            if (zox_has(item, Item) && zox_has(item, ItemVox)) {
                const entity mesh = get_max_model_mesh(world, zox_get_link(world, item, ModelLink));
                const int length = zox_valid(mesh) && zox_has(mesh, MeshVertices) ? zox_get(mesh, MeshVertices)->length : 0;
                count += length > 0;
                *vertices += length;
            }
        }
    }
    return count;
}

byte zox_tst_item_sizes_ready(ecs* world) {
    // explicit vox items, their models generated without game content
    if (!zox_tst_world_ready(world)) {
        return 0;
    }
    static byte spawned = 0;
    if (!spawned) {
        spawned = 1;
        for (byte i = 0; i < 2; i++) {
            const entity model = spawn_model_lods_generated(world, zox_tst_world_realm, i ? "fixture mushroom" : "fixture grass",
                i ? block_graph_noisey : block_graph_rubble, i ? color_red : color_green, block_depth, 666 + i);
            zox_tst_item_sizes_spawn(world, model);
        }
        zox_tst_item_sizes_spawn_small(world);
        return 0;
    }
    // both meshed, their vertices held 3 frames (a remesh done), a 300 frame cap
    zox_tst_waiting = "the realm's vox items' meshes";
    static int last = -1, steady = 0, frames = 0;
    int vertices;
    const int count = zox_tst_item_sizes_meshed(world, zox_tst_world_realm, &vertices);
    zox_tst_progress(count);
    steady = count >= 2 + zox_tst_small_items && vertices == last ? steady + 1 : 0;
    last = vertices;
    return steady >= 3 || ++frames > 300;
}

void zox_tst_item_sizes_check(ecs* world) {
    const entity realm = zox_tst_world_realm;
    int count = 0;
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity item = it.entities[i];
            if (!zox_has(item, Item) || !zox_has(item, ItemVox)) {
                continue;
            }
            const entity model = zox_get_link(world, item, ModelLink);
            const entity mesh = get_max_model_mesh(world, model);
            if (!zox_valid(mesh) || !zox_has(mesh, MeshVertices)) {
                continue;
            }
            const MeshVertices* vertices = zox_get(mesh, MeshVertices);
            if (!vertices->length) {
                continue;
            }
            float3 low = vertices->value[0], high = vertices->value[0];
            for (int j = 1; j < vertices->length; j++) {
                const float3 v = vertices->value[j];
                low = (float3) { fminf(low.x, v.x), fminf(low.y, v.y), fminf(low.z, v.z) };
                high = (float3) { fmaxf(high.x, v.x), fmaxf(high.y, v.y), fmaxf(high.z, v.z) };
            }
            const float3 mesh_extent = float3_sub(high, low);
            const float3 extent = item_vox_extent(world, item);
            const float mesh_biggest = fmaxf(mesh_extent.x, fmaxf(mesh_extent.y, mesh_extent.z));
            const float biggest = fmaxf(extent.x, fmaxf(extent.y, extent.z));
            zox_log("[tst] item [%s] model extent [%.3f %.3f %.3f] mesh [%.3f %.3f %.3f], scaled to [%.2f]", zox_getn(item),
                extent.x, extent.y, extent.z, mesh_extent.x, mesh_extent.y, mesh_extent.z,
                biggest > 0 ? mesh_biggest / biggest : 0);
            zox_tst_check(biggest > 0 && fabsf(mesh_biggest / biggest - 1) < 0.1f,
                "item [%s]'s mesh is [%.3f] across, its model [%.3f]: scaled to [%.2f] of the others",
                zox_getn(item), mesh_biggest, biggest, biggest > 0 ? mesh_biggest / biggest : 0);
            count++;
        }
    }
    zox_tst_check(count >= 2 + zox_tst_small_items, "only [%i] vox items", count);
    zox_tst_item_sizes_small_check(world);
}

void zox_tsts_item_sizes(ecs* world) {
    zox_tst_add("item_sizes", zox_tst_item_sizes_ready, zox_tst_item_sizes_check, 120);
    zox_tst_set_setup("item_sizes", NULL, 1);
}
