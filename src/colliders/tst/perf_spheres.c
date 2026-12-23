// tst: perf_sphere_pairs, sphere overlaps between moving bodies (sphere_collide_system), each tested against each
//  - 256 and 1024 spheres spread in a cube (SphereCollider, SphereRadius, CollisionDisabled), one in 8 in a pair that
//    overlaps, their OverlapEvent counted: nothing else tests a body against a body today, and it only tells, it
//    doesn't push them apart
//  - logs the ns a pair, the pairs a frame and the ms a frame; checks each overlapping pair is told from both sides
//  - run: bash bsh/tst.sh perf_sphere_pairs --release
#define zox_tst_sp_most 1024
#define zox_tst_sp_runs 10
static int zox_tst_sp_overlaps;

static byte zox_tst_sp_overlap(ecs* world, entity e, entity other) {
    (void) world;
    zox_tst_sp_overlaps += zox_valid(e) && zox_valid(other);
    return 1;
}

static byte zox_tst_sp_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_sp_crowd(ecs* world, const int count, const int frames) {
    static entity spheres[zox_tst_sp_most];
    const float radius = 0.5f;
    for (int i = 0; i < count; i++) {
        // a grid 2 apart, every 8th beside the one before it
        const int place = i % 8 == 7 ? i - 1 : i;
        const entity e = zox_new();
        zox_setv(e, Position3D, ((float3) { place % 16 * 2 + (place != i ? 0.6f : 0), place / 16 % 16 * 2, place / 256 * 2 }));
        zox_setv(e, SphereRadius, radius);
        zox_setv(e, CollisionDisabled, 0);
        zox_add(e, SphereCollider);
        const OverlapEvent event = { zox_tst_sp_overlap };
        zox_set_ptr(e, OverlapEvent, event);
        spheres[i] = e;
    }
    const double pairs = (double) count * (count - 1);
    zox_tst_bench bench = { 0 };
    zox_run(world, zox_id(sphere_collide_system));
    for (int run = 0; run < zox_tst_sp_runs; run++) {
        zox_tst_sp_overlaps = 0;
        const double begin = get_time_ms();
        for (int frame = 0; frame < frames; frame++) {
            zox_run(world, zox_id(sphere_collide_system));
        }
        zox_tst_bench_add(&bench, get_time_ms() - begin, pairs * frames);
        zox_tst_check(zox_tst_sp_overlaps == count / 8 * 2 * frames, "[%i] overlaps told a frame of [%i] spheres, not [%i]",
            zox_tst_sp_overlaps / frames, count, count / 8 * 2);
    }
    char what[32], unit[128];
    snprintf(what, sizeof(what), "spheres_%i", count);
    snprintf(unit, sizeof(unit), "ns a pair, slowest [%.3f], [%.0f] pairs a frame [%.2fms]", bench.slowest, pairs,
        zox_tst_bench_average(&bench) * pairs / 1000000.0);
    zox_tst_perf(what, zox_tst_bench_average(&bench), unit);
    for (int i = 0; i < count; i++) {
        zox_delete(spheres[i]);
    }
}

static void zox_tst_sp_check(ecs* world) {
    zox_tst_sp_crowd(world, 256, 40);
    zox_tst_sp_crowd(world, zox_tst_sp_most, 4);
    zox_tst_perf("sphere_bytes", sizeof(SphereRadius) + sizeof(CollisionDisabled) + sizeof(OverlapEvent), "bytes a body");
}

static void zox_tsts_perf_spheres(void) {
    zox_tst_add("perf_sphere_pairs", zox_tst_sp_ready, zox_tst_sp_check, 60);
    zox_tst_set_setup("perf_sphere_pairs", NULL, 1);
    zox_tst_set_perf("perf_sphere_pairs");
}
