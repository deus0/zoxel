// tst: perf_poly_shapes, perf_poly_bodies, capsules on smooth terrain (collisions/)
//  - perf_poly_shapes: a standing capsule against one triangle (collider_capsule_depth), against the triangles of the cells
//      under it on an island (collider_capsule_push, 1 to 4 cells of 2 triangles) and the height under it (collider_height_at)
//  - perf_poly_bodies: 2048 capsules on the island (256 x 128 cells), still, walking (6 m/s) and thrown (90 m/s, moved
//      in steps of their radius); a frame's average, its slowest run and slowest frame; bytes a body
//  - checks the capsules stay on the surface
//  - run: bash bsh/tst.sh perf_poly_bodies --release
#define zox_tst_capsules_bodies 2048
#define zox_tst_capsules_runs 10
#define zox_tst_capsules_frames 20
#define zox_tst_capsules_places 1024
static const int2 zox_tst_capsules_cells = { 256, 128 };
static const float2 zox_tst_capsules_size = { 256, 128 };

static float2 zox_tst_capsules_place(int i, int count) {
    const int side = (int) ceilf(sqrtf(count));
    return (float2) { 40 + 176.0f * (i % side) / side + 0.013f * i / side, 30 + 68.0f * (i / side) / side };
}

static void zox_tst_perf_poly_shapes_check(ecs* world) {
    const entity terrain = zox_tst_capsule_terrain(world, zox_tst_capsules_cells, zox_tst_capsules_size, NULL);
    const float* heights = zox_get(terrain, PolyHeights)->value;
    const float half_axis = zox_tst_capsule_height * 0.5f - zox_tst_capsule_radius;
    static float3 bottoms[zox_tst_capsules_places], tops[zox_tst_capsules_places];
    static collider_triangle3 triangles[zox_tst_capsules_places];
    for (int i = 0; i < zox_tst_capsules_places; i++) {
        const float2 at = zox_tst_capsules_place(i, zox_tst_capsules_places);
        const float y = collider_height_at(heights, zox_tst_capsules_cells, zox_tst_capsules_size, at.x, at.y);
        bottoms[i] = (float3) { at.x, y + zox_tst_capsule_radius * 0.7f, at.y };    // sunk a little
        tops[i] = (float3) { at.x, bottoms[i].y + 2 * half_axis, at.y };
        const int x = (int) at.x, z = (int) at.y;
        triangles[i] = collider_triangle3_new(collider_height_vertex(heights, zox_tst_capsules_cells, zox_tst_capsules_size, x, z),
            collider_height_vertex(heights, zox_tst_capsules_cells, zox_tst_capsules_size, x + 1, z + 1),
            collider_height_vertex(heights, zox_tst_capsules_cells, zox_tst_capsules_size, x + 1, z));
    }
    zox_tst_bench one = { 0 }, push = { 0 }, height = { 0 };
    float sum = 0;
    int hits = 0;
    const int loops = 20;
    for (int run = 0; run < zox_tst_capsules_runs; run++) {
        double begin = get_time_ms();
        for (int loop = 0; loop < loops; loop++) for (int i = 0; i < zox_tst_capsules_places; i++) {
            sum += collider_capsule_depth(bottoms[i], tops[i], zox_tst_capsule_radius, triangles[i]);
        }
        zox_tst_bench_add(&one, get_time_ms() - begin, loops * zox_tst_capsules_places);
        hits = 0;
        begin = get_time_ms();
        for (int loop = 0; loop < loops; loop++) for (int i = 0; i < zox_tst_capsules_places; i++) {
            float3 out = float3_zero, normal = float3_zero;
            hits += collider_capsule_push(heights, zox_tst_capsules_cells, zox_tst_capsules_size, bottoms[i], tops[i], zox_tst_capsule_radius,
                &out, &normal);
            sum += out.y;
        }
        zox_tst_bench_add(&push, get_time_ms() - begin, loops * zox_tst_capsules_places);
        begin = get_time_ms();
        for (int loop = 0; loop < loops; loop++) for (int i = 0; i < zox_tst_capsules_places; i++) {
            sum += collider_height_at(heights, zox_tst_capsules_cells, zox_tst_capsules_size, bottoms[i].x + 0.01f * loop, bottoms[i].z);
        }
        zox_tst_bench_add(&height, get_time_ms() - begin, loops * zox_tst_capsules_places);
    }
    zox_tst_check(isfinite(sum), "a depth went NaN or infinite");
    zox_tst_check(hits == loops * zox_tst_capsules_places, "[%i] of [%i] sunk capsules were pushed out", hits / loops, zox_tst_capsules_places);
    zox_tst_bench_log(&one, "capsule_triangle", "test");
    zox_tst_bench_log(&push, "capsule_ground", "capsule");
    zox_tst_bench_log(&height, "height_at", "read");
    zox_delete(terrain);
}

static void zox_tst_capsules_crowd(ecs* world, entity terrain, const char* what, float speed) {
    static entity bodies[zox_tst_capsules_bodies];
    const float* heights = zox_get(terrain, PolyHeights)->value;
    for (int i = 0; i < zox_tst_capsules_bodies; i++) {
        const float2 at = zox_tst_capsules_place(i, zox_tst_capsules_bodies);
        const float y = collider_height_at(heights, zox_tst_capsules_cells, zox_tst_capsules_size, at.x, at.y);
        bodies[i] = zox_tst_capsule_spawn(world, terrain, (float3) { at.x, y + zox_tst_capsule_height * 0.5f, at.y });
    }
    const double previous_dt = zox_delta_time;
    zox_delta_time = 1.0 / 60.0;
    zox_tst_crowd crowd = { 0 };
    for (int frame = -20; frame < zox_tst_capsules_runs * zox_tst_capsules_frames; frame++) {
        for (int i = 0; i < zox_tst_capsules_bodies && speed; i++) {
            // round in circles, back to the middle from the sides
            const float3 at = zox_getv(bodies[i], Position3D);
            Velocity3D* velocity = zox_getm(bodies[i], Velocity3D);
            const float turn = frame * 0.05f + i;
            const byte out = at.x < 40 || at.x > 216 || at.z < 30 || at.z > 98;
            const float3 way = out ? float3_normalize((float3) { 128 - at.x, 0, 64 - at.z }) : (float3) { cosf(turn), 0, sinf(turn) };
            velocity->value.x = way.x * speed;
            velocity->value.z = way.z * speed;
        }
        if (frame < 0) {
            double moves_ms;
            zox_tst_physics_phase(world, &moves_ms);
        } else {
            zox_tst_crowd_step(world, &crowd, zox_tst_capsules_bodies, zox_tst_capsules_frames);
        }
    }
    zox_delta_time = previous_dt;
    int under = 0;
    heights = zox_get(terrain, PolyHeights)->value;
    for (int i = 0; i < zox_tst_capsules_bodies; i++) {
        const float3 at = zox_getv(bodies[i], Position3D);
        const float surface = collider_height_at(heights, zox_tst_capsules_cells, zox_tst_capsules_size, at.x, at.z);
        under += !(at.y - zox_tst_capsule_height * 0.5f >= surface - 0.05f);
        zox_delete(zox_get_link(world, bodies[i], ColliderLink));
        zox_delete(bodies[i]);
    }
    zox_tst_check(!under, "[%s] [%i] capsules under the ground", what, under);
    zox_tst_crowd_log(&crowd, what, zox_tst_capsules_bodies);
}

static void zox_tst_perf_poly_bodies_check(ecs* world) {
    const entity terrain = zox_tst_capsule_terrain(world, zox_tst_capsules_cells, zox_tst_capsules_size, NULL);
    zox_tst_capsules_crowd(world, terrain, "still", 0);
    zox_tst_capsules_crowd(world, terrain, "walk", 6);
    zox_tst_capsules_crowd(world, terrain, "thrown", 90);
    zox_tst_perf("body_bytes", sizeof(RadiusFloat) + sizeof(HeightFloat) + sizeof(LocalPosition3D) + sizeof(Grounded),
        "bytes a body, in its capsule's own entity but its ground");
    zox_delete(terrain);
}

static void zox_tsts_perf_poly(void) {
    zox_tst_add("perf_poly_shapes", zox_tst_poly_heights_ready, zox_tst_perf_poly_shapes_check, 60);
    zox_tst_set_setup("perf_poly_shapes", NULL, 1);
    zox_tst_set_perf("perf_poly_shapes");
    zox_tst_add("perf_poly_bodies", zox_tst_poly_heights_ready, zox_tst_perf_poly_bodies_check, 60);
    zox_tst_set_setup("perf_poly_bodies", NULL, 1);
    zox_tst_set_perf("perf_poly_bodies");
}
