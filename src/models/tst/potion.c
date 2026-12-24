// tst: potion_level, a potion's one graph (ins/potion.c) at a level, its liquid falling as it's run again
//  - made deferred (in a system, as a realm's: its pins can't be found to wire till the merge)
//  - three models at full, half and empty: the same glass (voxel 1) and cork (3); the liquid (2) its box's 4 x 8 x 4
//    full, half that, none empty
//  - a full one run again empty (potion_model_run, as a sip does): no liquid, its glass kept, its palette not grown
//  - one run with no level of its own (the realm item's): its graph's default, full
//  - its icon (generate_vox_texture, from the front): its middle the liquid through the glass (red, white over it),
//    the empty one's glass alone
//  - run: bash bsh/tst.sh potion_level
static entity zox_tst_potion_models[5];
static const float zox_tst_potion_levels[3] = { 1, 0.5f, 0 };

// a model's voxels of a value (a potion's liquid: 2), at its depth
int zox_tst_potion_count(ecs* world, entity model, byte voxel) {
    const byte depth = zox_getv(model, NodeDepth);
    const VoxelNode* tree = zox_get(model, VoxelNode);
    const int length = octree_size(depth);
    int count = 0;
    for (int x = 0; x < length; x++)
    for (int y = 0; y < length; y++)
    for (int z = 0; z < length; z++) {
        count += getv_VoxelNode(tree, depth, (byte3) { x, y, z }) == voxel;
    }
    return count;
}

static byte zox_tst_potion_level_ready(ecs* world) {
    static int step;
    static entity graph;
    zox_tst_progress(step);
    if (!step) {
        if (!zox_valid(prefab_node_model)) {
            return 0;
        }
        zox_defer_begin();     // made in a system, as a realm's are (its pins wired as they're made)
        const entity holder = zox_new();
        graph = spawn_model_nodegraph_potion(world, holder, color_white, color_red, color_black);
        for (int i = 0; i < 5; i++) {
            zox_tst_potion_models[i] = spawn_vox_lods(world, holder, "tst_potion", nodegraph_max_depth, NULL);
            if (i < 4) {
                potion_model_run(world, graph, zox_tst_potion_models[i], i < 3 ? zox_tst_potion_levels[i] : 1);
            } else {
                model_graph_run(world, graph, zox_tst_potion_models[i]);    // its graph's default: full
            }
        }
        zox_defer_end();
        step++;
        return 0;
    }
    zox_tst_waiting = "the potions generated";
    for (int i = 0; i < 5; i++) {
        if (zox_has(zox_tst_potion_models[i], Generating)) {
            return 0;
        }
    }
    if (step == 1) {
        potion_model_run(world, graph, zox_tst_potion_models[3], 0);
        step++;
        return 0;
    }
    return 1;
}

static void zox_tst_potion_level_check(ecs* world) {
    const int full = potion_liquid_width * potion_liquid_height * potion_liquid_width;
    const int expected[3] = { full, full / 2, 0 };
    const int glass = zox_tst_potion_count(world, zox_tst_potion_models[0], 1);
    const int cork = zox_tst_potion_count(world, zox_tst_potion_models[0], 3);
    zox_tst_check(glass > 0 && cork > 0, "the jar has [%i] glass and [%i] cork voxels", glass, cork);
    for (int i = 0; i < 3; i++) {
        const entity model = zox_tst_potion_models[i];
        const int liquid = zox_tst_potion_count(world, model, 2);
        zox_log("[tst] [metric] potion_level [%.1f]: liquid [%i] glass [%i]", zox_tst_potion_levels[i], liquid,
            zox_tst_potion_count(world, model, 1));
        zox_tst_check(liquid == expected[i], "at level [%.1f] the liquid is [%i] voxels, not [%i]", zox_tst_potion_levels[i],
            liquid, expected[i]);
        zox_tst_check(zox_tst_potion_count(world, model, 1) == glass, "at level [%.1f] the glass changed",
            zox_tst_potion_levels[i]);
    }
    const entity again = zox_tst_potion_models[3];
    const int palette = zox_get(again, ColorRGBs)->length;
    zox_tst_check(!zox_tst_potion_count(world, again, 2), "run again empty it kept [%i] liquid voxels",
        zox_tst_potion_count(world, again, 2));
    zox_tst_check(zox_tst_potion_count(world, again, 1) == glass, "run again its glass changed");
    zox_tst_check(palette == 3, "run again its palette has [%i] colours, not 3", palette);
    // icons: the full one's and the empty one's middle, from the front
    byte materials[256];
    const MaterialIDs ids = { .value = (byte*) potion_materials, .length = sizeof(potion_materials) };
    vox_material_table(&ids, materials);
    const int2 size = int2_single(octree_size(nodegraph_max_depth));
    color pixels[2][32 * 32];
    for (int i = 0; i < 2; i++) {
        const entity model = zox_tst_potion_models[i * 2];
        generate_vox_texture(pixels[i], size, zox_get(model, VoxelNode), zox_get(model, ColorRGBs)->value, direction_front,
            nodegraph_max_depth, int2_zero, size, color_clear, materials, 0.4f);
    }
    const color full_middle = pixels[0][int2_array_index(((int2) { 4, 4 }), size)];
    const color empty_middle = pixels[1][int2_array_index(((int2) { 4, 4 }), size)];
    zox_log("[tst] [metric] potion_level icon middle full [%i %i %i] empty [%i %i %i]", full_middle.r, full_middle.g,
        full_middle.b, empty_middle.r, empty_middle.g, empty_middle.b);
    zox_tst_check(full_middle.r > full_middle.g + 80 && full_middle.g > 40, "the full icon's middle [%i %i %i] isn't red through glass",
        full_middle.r, full_middle.g, full_middle.b);
    zox_tst_check(empty_middle.g > 100 && empty_middle.r == empty_middle.g, "the empty icon's middle [%i %i %i] isn't its glass", empty_middle.r, empty_middle.g,
        empty_middle.b);
    const int full_default = zox_tst_potion_count(world, zox_tst_potion_models[4], 2);
    zox_tst_check(full_default == full, "run by its graph's default the liquid is [%i] voxels, not [%i]", full_default, full);
}
