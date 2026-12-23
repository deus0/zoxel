// tst: perf_voxel_bodies, perf_voxel_doors, crowds on voxel ground: a frame's collisions a body, the average, the slowest
//  run and the slowest frame, on one thread
//  - perf_voxel_bodies: 4096 bodies as big as a character on 8 x 8 chunks (perf_queries.c's ground):
//      still: stood on a flat floor; walk: pushed round in circles over the steps, into them and the pillars;
//      thrown: 40 m/s, every one swept; tumble: turned boxes kicked up spinning, landing on their corners
//      parts: 512 stood still with a skeleton of 16 parts each, every part a box of its own (a character's cost)
//    and what a body carries: body_bytes read or written by its collisions, idle_bytes a character carries as well that
//      no running system reads (Collision, CollisionDistance, LastPosition3D, LastUnstuck3)
//  - perf_voxel_doors: 1024 of them stood still beside 0, 16 and 64 solid moving bodies (DynamicCollider, a door), each
//      tested against each: the pairs a frame, the ns a pair
//  - checks none fell through the floor or went NaN
//  - run: bash bsh/tst.sh perf_voxel_bodies --release
#define zox_tst_vb_bodies 4096
#define zox_tst_vb_parts 16
#define zox_tst_vb_runs 10
#define zox_tst_vb_frames 10    // more and a debug run (10 times as slow) passes its time limit
enum { zox_tst_vb_still, zox_tst_vb_walk, zox_tst_vb_thrown, zox_tst_vb_tumble, zox_tst_vb_skeletons };

static void zox_tst_vb_skeleton(ecs* world, entity e) {
    const entity skeleton = spawn_skeleton(world, e);
    for (int i = 0; i < zox_tst_vb_parts; i++) {
        // 2 x 2 x 4, inside its body's box
        const float3 at = { i % 2 ? 0.08f : -0.08f, -0.36f + 0.24f * (i / 4), i / 2 % 2 ? 0.08f : -0.08f };
        const entity bone = spawn_body_bone(world, prefab_bone, skeleton, skeleton, at, at, (float3) { 0.08f, 0.12f, 0.08f });
        add_to_BoneLinks(zox_getm(skeleton, BoneLinks), bone);
        zox_setv(bone, BoneCentre, at);
        zox_setv(bone, Position3D, float3_add(zox_getv(e, Position3D), at));
    }
}

static void zox_tst_vb_control(ecs* world, entity e, int i, int frame, byte kind) {
    Velocity3D* velocity = zox_getm(e, Velocity3D);
    if (kind == zox_tst_vb_tumble) {
        if ((frame + i) % 60 == 0) {  // up a third of a second, then landing on its corners
            velocity->value.y = 2;
            zox_getm(e, Omega3D)->value = (float3) { (i % 7 - 3) * 1.5f, (i % 5 - 2) * 1.5f, (i % 3 - 1) * 1.5f };
        }
        return;
    }
    if (kind != zox_tst_vb_walk && kind != zox_tst_vb_thrown) {
        return;
    }
    const float3 at = zox_getv(e, Position3D);
    const float turn = frame * 0.03f + i;
    const byte out = fabsf(at.x) > 28 || fabsf(at.z) > 28;
    const float3 way = out ? float3_normalize((float3) { -at.x, 0, -at.z }) : (float3) { cosf(turn), 0, sinf(turn) };
    if (kind == zox_tst_vb_thrown) {
        velocity->value.x = way.x * 40;
        velocity->value.z = way.z * 40;
    } else {
        Acceleration3D* push = zox_getm(e, Acceleration3D);
        push->value = float3_add(push->value, float3_scale(way, 19));
    }
}

// a crowd on ground, spaced on a grid: a frame's collisions, ns a body
static zox_tst_crowd zox_tst_vb_crowd(ecs* world, entity terrain, zox_tst_tc_solid_fun is_solid, byte kind, int count, const char* what) {
    static entity bodies[zox_tst_vb_bodies];
    const int side = (int) ceilf(sqrtf(count));
    for (int i = 0; i < count; i++) {
        const float x = -28 + 56.0f * (i % side) / side + 0.21f, z = -28 + 56.0f * (i / side) / side + 0.17f;
        const zox_tst_tc_body body = { what, { x, zox_tst_perf_top(x, z, is_solid) + 0.5f, z }, float3_zero, 1, float3_zero,
            { 0.2f, 0.4922f, 0.2f } };
        const entity e = zox_tst_tc_spawn_body(world, terrain, &body);
        if (kind == zox_tst_vb_tumble) {
            zox_setv(e, Omega3D, float3_zero);
            zox_setv(e, Alpha3D, float3_zero);
        }
        if (kind == zox_tst_vb_skeletons) {
            zox_tst_vb_skeleton(world, e);
        }
        bodies[i] = e;
    }
    const double previous_dt = zox_delta_time;
    zox_delta_time = 1.0 / 60.0;
    zox_tst_crowd crowd = { 0 };
    for (int frame = -40; frame < zox_tst_vb_runs * zox_tst_vb_frames; frame++) {
        for (int i = 0; i < count; i++) {
            zox_tst_vb_control(world, bodies[i], i, frame + 40, kind);
        }
        if (frame < 0) {
            double moves_ms;
            zox_tst_physics_phase(world, &moves_ms);
        } else {
            zox_tst_crowd_step(world, &crowd, count, zox_tst_vb_frames);
        }
    }
    zox_delta_time = previous_dt;
    int lost = 0;
    for (int i = 0; i < count; i++) {
        const float3 at = zox_getv(bodies[i], Position3D);
        lost += !zox_tst_float3_finite(at) || at.y < 2;
        if (kind == zox_tst_vb_skeletons) {
            zox_delete(get_skeleton(world, bodies[i]));
        }
        zox_delete(bodies[i]);
    }
    zox_tst_check(!lost, "[%s] [%i] of [%i] bodies fell through the floor or went NaN", what, lost, count);
    return crowd;
}

static void zox_tst_perf_voxel_bodies_check(ecs* world) {
    const entity flat = zox_tst_perf_terrain(world, zox_tst_perf_flat);
    const entity ground = zox_tst_perf_terrain(world, zox_tst_perf_ground);
    zox_tst_crowd crowd = zox_tst_vb_crowd(world, flat, zox_tst_perf_flat, zox_tst_vb_still, zox_tst_vb_bodies, "still");
    zox_tst_crowd_log(&crowd, "still", zox_tst_vb_bodies);
    crowd = zox_tst_vb_crowd(world, ground, zox_tst_perf_ground, zox_tst_vb_walk, zox_tst_vb_bodies, "walk");
    zox_tst_crowd_log(&crowd, "walk", zox_tst_vb_bodies);
    crowd = zox_tst_vb_crowd(world, ground, zox_tst_perf_ground, zox_tst_vb_thrown, zox_tst_vb_bodies, "thrown");
    zox_tst_crowd_log(&crowd, "thrown", zox_tst_vb_bodies);
    crowd = zox_tst_vb_crowd(world, flat, zox_tst_perf_flat, zox_tst_vb_tumble, zox_tst_vb_bodies, "tumble");
    zox_tst_crowd_log(&crowd, "tumble", zox_tst_vb_bodies);
    crowd = zox_tst_vb_crowd(world, flat, zox_tst_perf_flat, zox_tst_vb_skeletons, 512, "parts");
    zox_tst_crowd_log(&crowd, "parts", 512);
    zox_tst_perf("body_bytes", sizeof(Bounds3D) + sizeof(Grounded) + sizeof(GroundFriction), "bytes a body");
    zox_tst_perf("door_bytes", sizeof(Bounds3D) + sizeof(ColliderOffset) + sizeof(CollisionDisabled), "bytes a solid moving body");
    zox_tst_perf("idle_bytes", sizeof(Collision) + sizeof(CollisionDistance) + sizeof(LastPosition3D) + sizeof(LastUnstuck3),
        "bytes a character no running system reads");
}

static void zox_tst_perf_voxel_doors_check(ecs* world) {
    const entity flat = zox_tst_perf_terrain(world, zox_tst_perf_flat);
    const int bodies = 1024, doors[] = { 0, 16, 64 };
    int spawned = 0;
    double alone = 0;
    for (int d = 0; d < 3; d++) {
        for (; spawned < doors[d]; spawned++) {
            const entity e = zox_new();
            zox_add(e, DynamicCollider);
            // over the crowd's heads, touching none
            zox_setv(e, Position3D, ((float3) { spawned % 8 * 6 - 24, 6, spawned / 8 * 6 - 24 }));
            zox_setv(e, Rotation3D, quaternion_from_axis_angle((float3) { 0, 1, 0 }, spawned * 0.1f));
            zox_setv(e, Bounds3D, ((float3) { 0.25f, 0.5f, 0.05f }));
        }
        const zox_tst_crowd crowd = zox_tst_vb_crowd(world, flat, zox_tst_perf_flat, zox_tst_vb_still, bodies, "doors");
        char what[32], unit[160];
        const double ns = zox_tst_bench_average(&crowd.runs);
        alone = d ? alone : ns;
        snprintf(what, sizeof(what), "doors_%i", doors[d]);
        snprintf(unit, sizeof(unit), "ns a body, slowest run [%.1f], slowest frame [%.1f], [%i] pairs a frame, [%.1f] ns a pair",
            crowd.runs.slowest, crowd.frames.slowest, bodies * doors[d], doors[d] ? (ns - alone) / doors[d] : 0.0);
        zox_tst_perf(what, ns, unit);
    }
}

static void zox_tsts_perf_voxel(void) {
    zox_tst_add("perf_voxel_queries", zox_tst_perf_voxel_ready, zox_tst_perf_voxel_queries_check, 60);
    zox_tst_set_setup("perf_voxel_queries", NULL, 1);
    zox_tst_set_perf("perf_voxel_queries");
    zox_tst_add("perf_voxel_bodies", zox_tst_perf_voxel_ready, zox_tst_perf_voxel_bodies_check, 120);
    zox_tst_set_setup("perf_voxel_bodies", NULL, 1);
    zox_tst_set_perf("perf_voxel_bodies");
    zox_tst_add("perf_voxel_doors", zox_tst_perf_voxel_ready, zox_tst_perf_voxel_doors_check, 60);
    zox_tst_set_setup("perf_voxel_doors", NULL, 1);
    zox_tst_set_perf("perf_voxel_doors");
}
