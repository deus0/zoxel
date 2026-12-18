// tst: sword_model, a sword's graph (ins/sword.c) from its inputs: its parts the sizes asked, in their own colours
//  - a blade 20 long and 4 wide, a guard 10 wide, a grip 6 long; red blade, green trim, blue grip (shades of each)
//  - its blade (1) all but its point's 4 cut voxels, its guard and pommel (2), its grip (3), its top at 29
//  - run: bash bsh/tst.sh sword_model
static entity zox_tst_sword_model;

static byte zox_tst_sword_model_ready(ecs* world) {
    static int step;
    zox_tst_progress(step);
    if (!step) {
        if (!zox_valid(prefab_node_model)) {
            return 0;
        }
        zox_defer_begin();     // made in a system, as a realm's are
        const entity holder = zox_new();
        const entity graph = spawn_model_nodegraph_sword(world, holder, 20, 4, 10, 6, color_red, color_green, color_blue);
        zox_tst_sword_model = spawn_vox_lods(world, holder, "tst_sword", nodegraph_max_depth, NULL);
        model_graph_run(world, graph, zox_tst_sword_model);
        zox_defer_end();
        step++;
        return 0;
    }
    zox_tst_waiting = "the sword generated";
    return !zox_has(zox_tst_sword_model, Generating);
}

static void zox_tst_sword_model_check(ecs* world) {
    const entity model = zox_tst_sword_model;
    const int blade = zox_tst_potion_count(world, model, 1);
    const int trim = zox_tst_potion_count(world, model, 2);
    const int grip = zox_tst_potion_count(world, model, 3);
    zox_tst_check(blade == 4 * 20 * 2 - 4, "the blade has [%i] voxels, not [%i]", blade, 4 * 20 * 2 - 4);
    zox_tst_check(trim == 4 * 2 * 4 + 10 * 2 * 4, "the guard and pommel have [%i] voxels, not [%i]", trim, 112);
    zox_tst_check(grip == 2 * 6 * 2, "the grip has [%i] voxels, not [%i]", grip, 24);
    const VoxelNode* tree = zox_get(model, VoxelNode);
    const byte depth = zox_getv(model, NodeDepth);
    zox_tst_check(getv_VoxelNode(tree, depth, (byte3) { 16, 29, 16 }) == 1 &&
        !getv_VoxelNode(tree, depth, (byte3) { 16, 30, 16 }), "the blade's tip isn't at 29");
    zox_tst_check(!getv_VoxelNode(tree, depth, (byte3) { 14, 29, 16 }) &&
        getv_VoxelNode(tree, depth, (byte3) { 14, 28, 16 }) == 1, "the blade has no point");
    const ColorRGBs* colors = zox_get(model, ColorRGBs);
    zox_tst_check(colors->length == 3, "its palette has [%i] colours, not 3", colors->length);
    if (colors->length == 3) {
        const color_rgb r = colors->value[0], g = colors->value[1], b = colors->value[2];
        zox_tst_check(r.r > 150 && !r.g && !r.b, "the blade [%i %i %i] isn't its red", r.r, r.g, r.b);
        zox_tst_check(g.g > 150 && !g.r && !g.b, "the trim [%i %i %i] isn't its green", g.r, g.g, g.b);
        zox_tst_check(b.b > 150 && !b.r && !b.g, "the grip [%i %i %i] isn't its blue", b.r, b.g, b.b);
    }
}
