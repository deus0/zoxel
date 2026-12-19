// tst: body_builds, a part's models at builds (fun/build.c): one limb graph, a model per build, the nearest picked
//  - a small fixture, no game: a limb (limb_lobes) at its default build (0.5, 0.5) and lean (0, 0) and heavy (1, 1)
//    ones (part_builds_spawn), made deferred as a realm's are
//  - each model as tall (a body's height kept), from 0 across (a body centres a part by its bounds); lean clearly
//    thinner than the default (under 0.85 times), heavy clearly broader (over 1.15 times), inside its widest bounds
//  - a build picks its nearest model (part_build_model), no build (x below 0) the first
//  - run: bash bsh/tst.sh body_builds
static const float2 zox_tst_builds[3] = { { 0.5f, 0.5f }, { 0, 0 }, { 1, 1 } };
static entity zox_tst_builds_group = 0, zox_tst_builds_first = 0;
#define zox_tst_builds_nsize ((byte3) { 14, 24, 14 })

static byte zox_tst_body_builds_ready(ecs* world) {
    static int step;
    zox_tst_progress(step);
    if (!step) {
        if (!zox_valid(prefab_node_model) || !zox_valid(prefab_model_group)) {
            return 0;
        }
        zox_defer_begin();
        const entity holder = zox_new();
        const part_shape shape = { zox_tst_builds_nsize, 0.7f, float2_one };
        const entity graph = spawn_blueprint_limb(world, holder, shape, nodegraph_max_depth, color_white, 1,
            zox_tst_builds[0]);
        zox_set_parent(world, graph, holder);
        zox_tst_builds_group = zox_ins(world, prefab_model_group);
        zox_add(zox_tst_builds_group, ModelGroup);
        zox_set_parent(world, zox_tst_builds_group, holder);
        zox_tst_builds_first = spawn_model_lods_generated(world, zox_tst_builds_group, "tst_limb", 0, color_white,
            nodegraph_max_depth, 1);
        model_graph_run(world, graph, zox_tst_builds_first);
        part_builds_spawn(world, (entity2) { 0, zox_tst_builds_group }, graph, nodegraph_max_depth, 1, zox_tst_builds, 3,
            shape, limb_lobes);
        zox_defer_end();
        step++;
        return 0;
    }
    zox_tst_waiting = "the limb's builds generated";
    return !part_builds_generating(world, zox_tst_builds_first);
}

// a build's model's voxels' bounds, its size; at, their low corner
static int3 zox_tst_builds_size(ecs* world, float2 build, int3* at) {
    const entity model = part_build_model(world, zox_tst_builds_first, build);
    int3 high;
    if (!vox_filled_bounds(world, model, at, &high)) {
        return int3_zero;
    }
    return int3_add(int3_sub(high, *at), int3_single(1));
}

static void zox_tst_body_builds_check(ecs* world) {
    int3 sizes[3], at[3];
    for (byte i = 0; i < 3; i++) {
        sizes[i] = zox_tst_builds_size(world, zox_tst_builds[i], &at[i]);
        zox_tst_check(!at[i].x && !at[i].z, "build [%i] starts at [%i %i] across, not 0", i, at[i].x, at[i].z);
        zox_log("[tst] body_builds: build [%.1f %.1f] is [%ix%ix%i]", zox_tst_builds[i].x, zox_tst_builds[i].y,
            sizes[i].x, sizes[i].y, sizes[i].z);
    }
    zox_tst_check(sizes[0].y && sizes[0].y == sizes[1].y && sizes[0].y == sizes[2].y,
        "the builds aren't as tall: [%i] [%i] [%i]", sizes[0].y, sizes[1].y, sizes[2].y);
    zox_tst_check(sizes[1].x < 0.85f * sizes[0].x && sizes[2].x > 1.15f * sizes[0].x && sizes[1].z < sizes[2].z,
        "lean [%i], default [%i] and heavy [%i] aren't clearly thinner to broader", sizes[1].x, sizes[0].x, sizes[2].x);
    // a round fill its bounds' width covers one more (centre ± half, both ends in)
    const byte3 most = part_build_bounds(zox_tst_builds_nsize);
    zox_tst_check(sizes[2].x <= most.x + 1 && sizes[2].z <= most.z + 1, "heavy [%ix%i] is past its bounds [%ix%i]",
        sizes[2].x, sizes[2].z, most.x, most.z);
    const entity lean = part_build_model(world, zox_tst_builds_first, (float2) { 0.1f, 0.2f });
    zox_tst_check(lean != zox_tst_builds_first && zox_has(lean, BodyBuild) &&
        float2_distance(zox_getv(lean, BodyBuild), zox_tst_builds[1]) < 0.01f, "a lean build didn't pick the lean model");
    zox_tst_check(part_build_model(world, zox_tst_builds_first, (float2) { 0.6f, 0.4f }) == zox_tst_builds_first,
        "a middling build didn't pick the first (default) model");
    zox_tst_check(part_build_model(world, zox_tst_builds_first, (float2) { -1, -1 }) == zox_tst_builds_first,
        "no build didn't keep the first model");
}

void zox_tsts_body_builds(ecs* world) {
    zox_tst_add("body_builds", zox_tst_body_builds_ready, zox_tst_body_builds_check, 30);
    zox_tst_set_setup("body_builds", NULL, 1);
}
