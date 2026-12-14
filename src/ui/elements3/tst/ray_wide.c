// tst: ui3_ray_wide, a ray hits a wide canvas3 to its sides: its quad is its height across and its aspect wide
//  (layout3_system places x by it), so its far left and right edges are hits, their points its pixel edges
//  - a canvas 400 by 100 (aspect 4) at the origin, its scale 1: rays down -z at x 1.9 and -1.9 (inside), 2.1 (past it)
//  - before: the hit stopped at x 0.5 (as a square's), the Quest's pointer stopped early sideways

static byte zox_tst_ui3_ray_wide_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_ui3_ray_wide_check(ecs* world) {
    (void) world;
    const int2 size = { 400, 100 };
    const float4x4 model = float4x4_identity;
    float distance;
    float2 right, left, past;
    const byte hit_right = ui3_ray_hit((float3) { 1.9f, 0, 1 }, (float3) { 0, 0, -1 }, model, size, &distance, &right);
    const byte hit_left = ui3_ray_hit((float3) { -1.9f, 0, 1 }, (float3) { 0, 0, -1 }, model, size, &distance, &left);
    const byte hit_past = ui3_ray_hit((float3) { 2.1f, 0, 1 }, (float3) { 0, 0, -1 }, model, size, &distance, &past);
    zox_tst_check(hit_right && fabsf(right.x - 390) < 1, "the right edge [%i] hit at x [%.1f], not [390]", hit_right, right.x);
    zox_tst_check(hit_left && fabsf(left.x - 10) < 1, "the left edge [%i] hit at x [%.1f], not [10]", hit_left, left.x);
    zox_tst_check(!hit_past, "a ray past the right edge hit");
}
