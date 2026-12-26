// tst: loose_frame, loose bodies through real frames: what one is given the other gives, once, from where they are that frame
//  - 96 pairs of boxes in the air, all the same but where they are, one of each sent at the other: spread over every worker
//    (zox_cores=<n> sets how many)
//  - first one pair's frames are run by hand, a system at a time (who's near, the working out, their steps); then
//    every pair, every real frame, is where that one was: a list, a place or a push of the frame before is seen there, as is
//    one taken twice or half written
//  - the lists, the working out and the steps have a merge between each
//  - every frame each pair's momentum is what it began with. They do hit, or it saw nothing
//  - run: bash bsh/tst.sh loose_frame
#define zox_tst_loose_frame_pairs 96
#define zox_tst_loose_frame_frames 40
static entity zox_tst_loose_frame_ones[zox_tst_loose_frame_pairs][2];
static float3 zox_tst_loose_frame_way[zox_tst_loose_frame_frames][2];
static int zox_tst_loose_frame_at;
static float zox_tst_loose_frame_lost, zox_tst_loose_frame_apart;

static float3 zox_tst_loose_frame_place(int i) {
    return (float3) { i % 12 * 8, 0, i / 12 * 8 };
}

static void zox_tst_loose_frame_pair(ecs* world, int i) {
    entity* ones = zox_tst_loose_frame_ones[i];
    const float3 at = zox_tst_loose_frame_place(i);
    ones[0] = zox_tst_loose_box(world, at, float3_single(0.25f), 10);
    ones[1] = zox_tst_loose_box(world, float3_add(at, (float3) { 1, 0.125f, 0.0625f }), float3_single(0.25f), 30);
    for (byte k = 0; k < 2; k++) {
        zox_remove(ones[k], Frictioned);
        zox_remove(ones[k], Gravity3D);
    }
    zox_setv(ones[0], Velocity3D, ((float3) { 4, 0, 0 }));
}

static void zox_tst_loose_frame_by_hand(ecs* world) {
    zox_tst_loose_frame_pair(world, 0);
    for (int f = 0; f < zox_tst_loose_frame_frames; f++) {
        zox_run(world, zox_id(loose_near_system));
        zox_run(world, zox_id(loose3_system));
        zox_run(world, zox_id(acceleration3_system));
        zox_run(world, zox_id(spin3_system));
        for (byte k = 0; k < 2; k++) {
            zox_tst_loose_frame_way[f][k] = zox_getv(zox_tst_loose_frame_ones[0][k], Position3D);
        }
    }
    for (byte k = 0; k < 2; k++) {
        zox_delete(zox_tst_loose_frame_ones[0][k]);
    }
}

static byte zox_tst_loose_frame_ready(ecs* world) {
    entity (*ones)[2] = zox_tst_loose_frame_ones;
    if (!ones[0][0]) {
        zox_tst_step(1.0 / 60);
        if (fabs(zox_delta_time - 1.0 / 60) > 1e-9) {
            return 0;
        }
        zox_tst_loose_frame_by_hand(world);
        for (int i = 0; i < zox_tst_loose_frame_pairs; i++) {
            zox_tst_loose_frame_pair(world, i);
        }
        return 0;
    }
    for (int i = 0; i < zox_tst_loose_frame_pairs; i++) {
        const float3 momentum = float3_add(float3_scale(zox_getv(ones[i][0], Velocity3D), 10), float3_scale(zox_getv(ones[i][1], Velocity3D), 30));
        zox_tst_loose_frame_lost = fmaxf(zox_tst_loose_frame_lost, float3_distance(momentum, (float3) { 40, 0, 0 }) / 40);
        for (byte k = 0; k < 2; k++) {
            const float3 at = float3_sub(zox_getv(ones[i][k], Position3D), zox_tst_loose_frame_place(i));
            zox_tst_loose_frame_apart = fmaxf(zox_tst_loose_frame_apart, float3_distance(at, zox_tst_loose_frame_way[zox_tst_loose_frame_at][k]));
        }
    }
    zox_tst_progress(++zox_tst_loose_frame_at);
    return zox_tst_loose_frame_at >= zox_tst_loose_frame_frames;
}

static void zox_tst_loose_frame_check(ecs* world) {
    const float hit = zox_getv(zox_tst_loose_frame_ones[0][1], Velocity3D).x;
    zox_log("[tst] [metric] loose_frame: momentum lost [%.6f], off the one by hand [%.6f], hit to [%.2f]", zox_tst_loose_frame_lost,
        zox_tst_loose_frame_apart, hit);
    zox_tst_check(zox_tst_merged_between(world, "loose3_system", "acceleration3_system"), "a body steps as it's pushed");
    zox_tst_check(zox_tst_merged_between(world, "loose_near_system", "loose3_system"), "the lists are read as they're written");
    zox_tst_check(hit > 0.3f, "none hit, it goes [%.2f]", hit);
    zox_tst_check(zox_tst_loose_frame_lost < 0.0001f, "a pair lost [%.6f] of its momentum", zox_tst_loose_frame_lost);
    zox_tst_check(zox_tst_loose_frame_apart < 0.0005f, "a pair went [%.6f] off the one run by hand", zox_tst_loose_frame_apart);
    for (int i = 0; i < zox_tst_loose_frame_pairs; i++) {
        zox_delete(zox_tst_loose_frame_ones[i][0]);
        zox_delete(zox_tst_loose_frame_ones[i][1]);
    }
}

static void zox_tsts_loose_frame(void) {
    zox_tst_add("loose_frame", zox_tst_loose_frame_ready, zox_tst_loose_frame_check, 10);
    zox_tst_set_setup("loose_frame", NULL, 1);
}
