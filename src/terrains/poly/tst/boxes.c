// tst: poly_boxes, loose boxes on smooth land (collisions/sys/box.c), their frames run here
//  - let go just over a plane at 0, 15 and 22 degrees: it comes to rest lying along it and doesn't creep: under a millimetre in a second
//  - at 40 it slides down, on the plane, not in it
//  - run: bash bsh/tst.sh poly_boxes
#define zox_tst_poly_boxes_slopes 4
static const float zox_tst_poly_boxes_slope[zox_tst_poly_boxes_slopes] = { 0, 15, 22, 40 };
typedef struct { float crept, sunk, lies; } zox_tst_poly_boxes_measure;
static zox_tst_poly_boxes_measure zox_tst_poly_boxes[zox_tst_poly_boxes_slopes];

static void zox_tst_poly_boxes_frame(ecs* world, entity e) {
    zox_run(world, zox_id(loose_near_system));
    zox_run(world, zox_id(loose3_system));
    Acceleration3D* a = zox_getm(e, Acceleration3D);
    a->value = float3_add(a->value, zox_default_gravity);
    zox_run(world, zox_id(friction3_system));
    zox_run(world, zox_id(spin3_damped_system));
    zox_run(world, zox_id(poly_box_collision_system));
}

static byte zox_tst_poly_boxes_ready(ecs* world) {
    const double delta = zox_delta_time;
    zox_delta_time = 1.0 / 60;
    for (int i = 0; i < zox_tst_poly_boxes_slopes; i++) {
        const float rise = tanf(zox_tst_poly_boxes_slope[i] * (float) M_PI / 180);
        const float3 normal = float3_normalize((float3) { -rise, 1, 0 });
        const entity terrain = zox_new();
        PolyHeights heights = { 0 };
        initialize_PolyHeights(&heights, 81);
        for (int k = 0; k < 81; k++) {
            heights.value[k] = (k % 9) * 8 * rise;
        }
        zox_add(terrain, PolyTerrain);
        zox_set_ptr(terrain, PolyHeights, heights);
        dispose_PolyHeights(&heights);
        zox_setv(terrain, PolyCells, ((int2) { 8, 8 }));
        zox_setv(terrain, Size2, ((float2) { 64, 64 }));
        zox_setv(terrain, Position3D, ((float3) { -32, 0, -32 }));
        const entity e = zox_new();
        loose_body_add(world, e, (float3) { 0, 32 * rise + 0.25f, 0 }, (float3) { 0.15f, 0.1f, 0.12f }, 8);
        zox_set_link(world, e, TerrainLink, terrain);
        for (int f = 0; f < 120; f++) {
            zox_tst_poly_boxes_frame(world, e);
        }
        zox_tst_poly_boxes_measure* m = &zox_tst_poly_boxes[i];
        const float3 from = zox_getv(e, Position3D);
        for (int f = 0; f < 60; f++) {
            zox_tst_poly_boxes_frame(world, e);
        }
        const float3 at = zox_getv(e, Position3D);
        m->crept = float3_distance(from, at);
        m->lies = float3_dot(float4_rotate_float3(zox_getv(e, Rotation3D), float3_up), normal);
        const obb box = obb_new(at, zox_getv(e, Rotation3D), zox_getv(e, Bounds3D));
        m->sunk = obb_reach(&box, normal) - float3_dot(float3_sub(at, (float3) { 0, 32 * rise, 0 }), normal);
        zox_delete(e);
        zox_delete(terrain);
    }
    zox_delta_time = delta;
    return 1;
}

static void zox_tst_poly_boxes_check(ecs* world) {
    (void) world;
    for (int i = 0; i < zox_tst_poly_boxes_slopes; i++) {
        const zox_tst_poly_boxes_measure* m = &zox_tst_poly_boxes[i];
        zox_log("[tst] [metric] poly_boxes at [%.0f] degrees: went [%.4f] in a second, [%.4f] in the ground, lies along it [%.3f]", zox_tst_poly_boxes_slope[i], m->crept, m->sunk, m->lies);
        zox_tst_check(i == 3 ? m->crept > 0.3f : m->crept < 0.001f, "at [%.0f] degrees it went [%.4f] in a second", zox_tst_poly_boxes_slope[i], m->crept);
        zox_tst_check(fabsf(m->sunk) < 0.01f, "at [%.0f] degrees it's [%.4f] in the ground", zox_tst_poly_boxes_slope[i], m->sunk);
        zox_tst_check(i == 3 || m->lies > 0.99f, "at [%.0f] degrees it doesn't lie along the ground [%.3f]", zox_tst_poly_boxes_slope[i], m->lies);
    }
}

static void zox_tsts_poly_boxes(void) {
    zox_tst_add("poly_boxes", zox_tst_poly_boxes_ready, zox_tst_poly_boxes_check, 3);
    zox_tst_set_setup("poly_boxes", NULL, 1);
}
