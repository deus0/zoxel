// tst: held_grip, a held item's size and grip (ins/item_vox.c, used by actions/sys/hold.c) on a fixture sword
//  - a sword (models/ins/sword.c: a pommel 2, a grip 6, a guard 2, a blade 20) as an item, held by its grip
//      (ItemOffset, sword_grip_offset)
//  - scale: held by a body of 0.02 voxels, each of its voxels is 0.02 across (the cubes line up with the hand's)
//  - grip: its grip's middle (5 up from its bottom) on the hand, its bottom 5 voxels under it, its tip 25 over it
//  - no body (a voxel of 0): the size asked, as before
//  - run: bash bsh/tst.sh held_grip
static entity zox_tst_held_grip_item;

static byte zox_tst_held_grip_ready(ecs* world) {
    static int step;
    zox_tst_progress(step);
    if (!step) {
        if (!zox_valid(prefab_node_model) || !zox_valid(prefab_item)) {
            return 0;
        }
        zox_defer_begin();     // made in a system, as a realm's are
        const entity holder = zox_new();
        const entity graph = spawn_model_nodegraph_sword(world, holder, 20, 4, 10, 6, color_red, color_green, color_blue);
        const entity model = spawn_vox_lods(world, holder, "tst_held_grip", nodegraph_max_depth, NULL);
        model_graph_run(world, graph, model);
        zox_tst_held_grip_item = zox_ins(world, prefab_item);
        zox_add(zox_tst_held_grip_item, ItemVox);
        zox_link(world, zox_tst_held_grip_item, ModelLink, model);
        zox_setv(zox_tst_held_grip_item, ItemOffset, sword_grip_offset(20, 6));
        zox_defer_end();
        step++;
        return 0;
    }
    zox_tst_waiting = "the sword generated";
    return !zox_has(zox_get_link(world, zox_tst_held_grip_item, ModelLink), Generating);
}

static void zox_tst_held_grip_check(ecs* world) {
    const entity item = zox_tst_held_grip_item;
    const entity model = zox_get_link(world, item, ModelLink);
    const float voxel = 0.02f;
    const float size = item_held_size(world, item, voxel, 0.125f);
    const float scale = item_mesh_scale(world, item, size);
    const float wide = zox_getv(model, BlockScale) * scale;
    zox_tst_check(fabsf(wide - voxel) < 0.0001f, "its voxels are [%.4f] across held, not its holder's [%.4f]", wide, voxel);
    zox_tst_check(fabsf(size - 30 * voxel) < 0.0001f, "it's [%.3f] long held, not 30 voxels [%.3f]", size, 30 * voxel);
    // its bottom and top (y 0 and 30 in its voxels) in its mesh: -bounds + y * BlockScale, scaled, moved
    const float3 offset = item_mesh_held_offset(world, item, size);
    const float bounds = calculate_vox_bounds(zox_getv(model, ChunkSize), zox_getv(model, BlockScale)).y;
    const float bottom = -bounds * scale + offset.y;
    const float top = (-bounds + 30 * zox_getv(model, BlockScale)) * scale + offset.y;
    zox_tst_check(fabsf(bottom + 5 * voxel) < 0.0001f && fabsf(top - 25 * voxel) < 0.0001f,
        "its bottom is [%.3f] and its tip [%.3f] from the hand, not [%.3f] and [%.3f] (its grip's middle on it)",
        bottom, top, -5 * voxel, 25 * voxel);
    const float3 middle = item_mesh_offset(world, item, size);
    zox_tst_check(fabsf(offset.x - middle.x) < 0.0001f && fabsf(offset.z - middle.z) < 0.0001f,
        "held by its grip, it moved across [%.3f %.3f], not only along its length", offset.x - middle.x, offset.z - middle.z);
    zox_tst_check(item_held_size(world, item, 0, 0.125f) == 0.125f, "with no body it isn't the size asked");
}

void zox_tsts_held_grip(ecs* world) {
    zox_tst_add("held_grip", zox_tst_held_grip_ready, zox_tst_held_grip_check, 30);
}
