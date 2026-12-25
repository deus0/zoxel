// tst: perf_loose, what the loose bodies cost a frame (physics3/loose3)
//  - microseconds a frame of the whole system: 128 bodies standing with no loose box in the world; 64 boxes lying still among
//    them; 64 boxes each pushed by a body
//  - run: bash bsh/tst.sh perf_loose --release
#define zox_tst_perf_loose_boxes 64
#define zox_tst_perf_loose_frames 60
static entity zox_tst_perf_loose[zox_tst_perf_loose_boxes], zox_tst_perf_loose_bodies[zox_tst_perf_loose_boxes * 2];

static byte zox_tst_perf_loose_ready(ecs* world) {
    for (int i = 0; i < zox_tst_perf_loose_boxes * 2; i++) {
        zox_tst_perf_loose_bodies[i] = zox_tst_loose_stander(world, (float3) { i % 16 * 3.0f, 0.5f, i / 16 * 3.0f }, 60);
    }
    return 1;
}

static void zox_tst_perf_loose_time(ecs* world, const char* name, int boxes, byte pushed) {
    zox_tst_bench bench = { 0 };
    for (int f = 0; f < zox_tst_perf_loose_frames; f++) {
        for (int i = 0; i < boxes && pushed; i++) {
            zox_tst_loose_walk(world, zox_tst_perf_loose_bodies[i], (float3) { 0, 0, 1 }, 1.0f / 60);
        }
        zox_delta_time = 1.0 / 60;
        const double begin = get_time_ms();
        zox_run(world, zox_id(loose_near_system));
        zox_run(world, zox_id(loose3_system));
        zox_tst_bench_add(&bench, get_time_ms() - begin, 1);
        zox_tst_loose_run(world, zox_tst_perf_loose, boxes, 1, 1.0 / 60);
    }
    char unit[96];
    snprintf(unit, sizeof(unit), "ns a frame, slowest [%.0f]", bench.slowest);
    zox_tst_perf(name, zox_tst_bench_average(&bench), unit);
}

static void zox_tst_perf_loose_check(ecs* world) {
    zox_tst_perf_loose_time(world, "loose_none", 0, 0);
    for (int i = 0; i < zox_tst_perf_loose_boxes; i++) {
        zox_tst_perf_loose[i] = zox_tst_loose_box(world, (float3) { i % 16 * 3.0f, 0.3f, i / 16 * 3.0f + 0.8f }, float3_single(0.3f), 40);
    }
    zox_tst_perf_loose_time(world, "loose_still", zox_tst_perf_loose_boxes, 0);
    zox_tst_perf_loose_time(world, "loose_pushed", zox_tst_perf_loose_boxes, 1);
    zox_tst_check(zox_getv(zox_tst_perf_loose[0], Position3D).z > 0.85f, "they weren't pushed");
}

static void zox_tsts_perf_loose(void) {
    zox_tst_add("perf_loose", zox_tst_perf_loose_ready, zox_tst_perf_loose_check, 10);
    zox_tst_set_setup("perf_loose", NULL, 1);
    zox_tst_set_perf("perf_loose");
}
