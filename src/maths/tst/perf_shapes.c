// tst: perf_shapes, what one shape test costs (src/maths/bounds), pure logic, 1024 pairs of shapes made from a seed
//  - boxes against boxes (obb_contact): both aligned, a turned one against a block, both turned; each overlapping, and
//    the turned one apart (it stops at the first axis they're apart on)
//  - a turned box made from its rotation (obb_new) and the aligned box round it (obb_bounds)
//  - a sphere against a sphere, as sphere_collide_system tests it (a distance against both radii)
//  - a ray against an aligned box (ray_intersects_aabb), half of them hitting
//  - checks the answers: every pair made overlapping hits, every pair made apart misses
//  - capsules against triangles: perf_poly_shapes, a box against voxels: perf_voxel_queries
//  - run: bash bsh/tst.sh perf_shapes --release
#define zox_tst_ps_pairs 1024
#define zox_tst_ps_loops 100
#define zox_tst_ps_runs 20

static int zox_tst_ps_boxes(const obb* a, const obb* b, const char* what) {
    zox_tst_bench bench = { 0 };
    int hits = 0;
    float deep = 0;
    for (int run = 0; run < zox_tst_ps_runs; run++) {
        hits = 0;
        const double begin = get_time_ms();
        for (int loop = 0; loop < zox_tst_ps_loops; loop++) {
            for (int i = 0; i < zox_tst_ps_pairs; i++) {
                float3 normal = float3_zero;
                float depth = 0;
                hits += obb_contact(&a[(i + loop) % zox_tst_ps_pairs], &b[(i + loop) % zox_tst_ps_pairs], &normal, &depth);
                deep += depth + normal.y;
            }
        }
        zox_tst_bench_add(&bench, get_time_ms() - begin, zox_tst_ps_loops * zox_tst_ps_pairs);
    }
    zox_tst_check(isfinite(deep), "[%s] a depth went NaN or infinite", what);
    zox_tst_bench_log(&bench, what, "test");
    return hits / zox_tst_ps_loops;
}

static void zox_tst_perf_shapes_check(ecs* world) {
    (void) world;
    zox_tst_maths_seed = 4321;
    static obb aligned[zox_tst_ps_pairs], turned[zox_tst_ps_pairs], away[zox_tst_ps_pairs], other[zox_tst_ps_pairs], block[zox_tst_ps_pairs];
    static float4 rotations[zox_tst_ps_pairs];
    static float3 centres[zox_tst_ps_pairs], ways[zox_tst_ps_pairs];
    const float3 half = { 0.2f, 0.5f, 0.2f };       // as big as a character
    const float3 half_block = { 0.25f, 0.25f, 0.25f };
    for (int i = 0; i < zox_tst_ps_pairs; i++) {
        const float3 at = zox_tst_maths_rand3(20);
        rotations[i] = zox_tst_maths_rand_rotation();
        centres[i] = float3_add(at, zox_tst_maths_rand3(0.2f));     // its middle always in the block
        block[i] = obb_aligned(at, half_block);
        aligned[i] = obb_aligned(centres[i], half);
        turned[i] = obb_new(centres[i], rotations[i], half);
        other[i] = obb_new(at, zox_tst_maths_rand_rotation(), half_block);
        // past both their corners, to any side
        away[i] = turned[i];
        const float3 way = zox_tst_maths_rand3(1);
        away[i].centre = float3_add(at, float3_scale(float3_normalize(way), 1.2f));
        ways[i] = float3_normalize(zox_tst_maths_rand3(1));
    }
    int hits = zox_tst_ps_boxes(aligned, block, "box_block");
    zox_tst_check(hits == zox_tst_ps_pairs, "[%i] of [%i] aligned boxes hit the block they're in", hits, zox_tst_ps_pairs);
    hits = zox_tst_ps_boxes(turned, block, "turned_box_block");
    zox_tst_check(hits == zox_tst_ps_pairs, "[%i] of [%i] turned boxes hit the block they're in", hits, zox_tst_ps_pairs);
    hits = zox_tst_ps_boxes(turned, other, "turned_box_turned_box");
    zox_tst_check(hits == zox_tst_ps_pairs, "[%i] of [%i] turned boxes hit the box they're in", hits, zox_tst_ps_pairs);
    hits = zox_tst_ps_boxes(away, block, "turned_box_apart");
    zox_tst_check(!hits, "[%i] turned boxes apart from a block hit it", hits);

    zox_tst_bench make = { 0 }, spheres = { 0 }, rays = { 0 };
    float sum = 0;
    int touching = 0, ray_hits = 0;
    for (int run = 0; run < zox_tst_ps_runs; run++) {
        double begin = get_time_ms();
        for (int loop = 0; loop < zox_tst_ps_loops; loop++) for (int i = 0; i < zox_tst_ps_pairs; i++) {
            const obb box = obb_new(centres[i], rotations[(i + loop) % zox_tst_ps_pairs], half);
            sum += obb_bounds(&box).x;
        }
        zox_tst_bench_add(&make, get_time_ms() - begin, zox_tst_ps_loops * zox_tst_ps_pairs);
        touching = 0;
        begin = get_time_ms();
        for (int loop = 0; loop < zox_tst_ps_loops; loop++) for (int i = 0; i < zox_tst_ps_pairs; i++) {
            const float3 to = i % 2 ? away[i].centre : centres[i];
            touching += float3_distance(block[i].centre, to) <= 0.5f + 0.01f * loop / zox_tst_ps_loops;
        }
        zox_tst_bench_add(&spheres, get_time_ms() - begin, zox_tst_ps_loops * zox_tst_ps_pairs);
        ray_hits = 0;
        begin = get_time_ms();
        for (int loop = 0; loop < zox_tst_ps_loops; loop++) for (int i = 0; i < zox_tst_ps_pairs; i++) {
            const bounds box = { .center = block[i].centre, .extents = half_block };
            const float3 from = float3_sub(block[i].centre, float3_scale(ways[i], 5 + 0.01f * loop));
            float tmin = 0, tmax = 0;
            ray_hits += ray_intersects_aabb(from, i % 2 ? float3_scale(ways[i], -1) : ways[i], box, &tmin, &tmax);
            sum += tmin;
        }
        zox_tst_bench_add(&rays, get_time_ms() - begin, zox_tst_ps_loops * zox_tst_ps_pairs);
    }
    zox_tst_check(isfinite(sum), "a box's bounds or a ray's distance went NaN or infinite");
    zox_tst_check(touching == zox_tst_ps_loops * zox_tst_ps_pairs / 2, "[%i] sphere hits, half should", touching / zox_tst_ps_loops);
    zox_tst_check(ray_hits == zox_tst_ps_loops * zox_tst_ps_pairs / 2, "[%i] ray hits, half should", ray_hits / zox_tst_ps_loops);
    zox_tst_bench_log(&make, "turned_box_made", "box");
    zox_tst_bench_log(&spheres, "sphere_sphere", "test");
    zox_tst_bench_log(&rays, "ray_box", "test");
}

static void zox_tsts_perf_shapes(void) {
    zox_tst_add("perf_shapes", zox_tst_maths_ready, zox_tst_perf_shapes_check, 60);
    zox_tst_set_setup("perf_shapes", NULL, 1);
    zox_tst_set_perf("perf_shapes");
}
