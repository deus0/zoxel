// tst: maths_clip, planes through matrices, and a projection's near plane laid on one (src/maths/fun/clip.c)
//  - a point is as far from a plane before a transform as after it
//  - clipped near: a point on the eye's side of the plane is clipped, one past it isn't, each where it was on the screen,
//    the farther of two still the farther, and its depth still tells how far ahead it is
//  - two kilometres out, a point a centimetre before another by a matrix of its own is before it, its depth from its w
//  - run: bash bsh/tst.sh maths_clip
static float4 zox_tst_clip_project(float4x4 m, float3 v) {
    return (float4) { float3_dot((float3) { m.x.x, m.y.x, m.z.x }, v) + m.w.x, float3_dot((float3) { m.x.y, m.y.y, m.z.y }, v) + m.w.y,
        float3_dot((float3) { m.x.z, m.y.z, m.z.z }, v) + m.w.z, float3_dot((float3) { m.x.w, m.y.w, m.z.w }, v) + m.w.w };
}

// how many of a wall's points come before the ones a centimetre off it, seen from up to 12 metres off
static int zox_tst_clip_far_out(float4x4 projection) {
    const float4 from_w = float4x4_depth_from_w(projection);
    int swapped = 0;
    for (int i = 0; i < zox_tst_maths_samples; i++) {
        const float3 at = { 2000.5f + zox_tst_maths_rand() * 8, 20.5f, 1400.5f + zox_tst_maths_rand() * 8 };
        const float turn = zox_tst_maths_rand() * 0.7f, away = 7.5f + zox_tst_maths_rand() * 4.5f;
        const float3 eye = { at.x + sinf(turn) * away, at.y + zox_tst_maths_rand(), at.z + cosf(turn) * away };
        const float4x4 view = float4x4_multiply(float4x4_inverse(float4x4_transform(eye, quaternion_from_normal_up(float3_normalize(float3_sub(eye, at)), (float3) { 0, 1, 0 }))), projection);
        const float3 chunk = { floorf(at.x / 16) * 16, 16, floorf(at.z / 16) * 16 };
        const float4 wall = zox_tst_clip_project(float4x4_multiply(float4x4_position(chunk), view), float3_sub(at, chunk));
        const float4 thing = zox_tst_clip_project(float4x4_multiply(float4x4_position((float3) { at.x, at.y, at.z + 0.01f }), view), float3_zero);
        swapped += float4_dot(from_w, (float4) { thing.x, thing.y, thing.w, 1 }) / thing.w >=
            float4_dot(from_w, (float4) { wall.x, wall.y, wall.w, 1 }) / wall.w;
    }
    return swapped;
}

void zox_tst_maths_clip_check(ecs* world) {
    (void) world;
    zox_tst_maths_seed = 77;
    zox_tst_maths_worst local = { 0 }, screen = { 0 }, ahead_of = { 0 };
    // 90 degrees up, 16:9, 0.003 to 700: the game's own
    const float nearest = 0.003f, farthest = 700;
    float4x4 projection = { { 9 / 16.0f, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, -(farthest + nearest) / (farthest - nearest), -1 },
        { 0, 0, -2 * farthest * nearest / (farthest - nearest), 0 } };
    int kept = 0, clipped = 0, wrong = 0, disordered = 0;
    for (int i = 0; i < zox_tst_maths_samples; i++) {
        const float3 v = zox_tst_maths_rand3(10);
        const float4x4 m = float4x4_transform_scale(zox_tst_maths_rand3(20), zox_tst_maths_rand_rotation(), 1.5f);
        const float3 n = float4_rotate_float3(zox_tst_maths_rand_rotation(), (float3) { 0, 0, 1 });
        const float4 p = { n.x, n.y, n.z, zox_tst_maths_rand() * 5 };
        const float4 at = float4x4_plane_to_local(m, p);
        zox_tst_maths_track(&local, fabsf(float3_dot(float4_xyz(at), v) + at.w - float3_dot(n, float4x4_multiply_float3(m, v)) - p.w), i);
        // a plane a few metres ahead, turned up to a radian or so from the view
        const float3 facing = float3_normalize((float3) { zox_tst_maths_rand(), zox_tst_maths_rand(), -1 });
        const float4 ahead = { facing.x, facing.y, facing.z, -(0.2f + (zox_tst_maths_rand() + 1) * 3) };
        const float4x4 oblique = float4x4_clip_near(projection, ahead);
        const float deep = 1 + (zox_tst_maths_rand() + 1) * 20;
        const float3 seen = { zox_tst_maths_rand() * deep * 1.7f, zox_tst_maths_rand() * deep * 0.95f, -deep };
        const float4 before = zox_tst_clip_project(projection, seen), after = zox_tst_clip_project(oblique, seen);
        zox_tst_maths_track(&screen, fabsf(before.x / before.w - after.x / after.w) + fabsf(before.y / before.w - after.y / after.w), i);
        const float past = float3_dot(facing, seen) + ahead.w;
        const byte in = after.z >= -after.w && after.z <= after.w;
        if (fabsf(past) > 0.01f) {
            wrong += in != (past > 0);
            kept += past > 0;
            clipped += past < 0;
        }
        if (past > 0.01f) {
            const float4 depth = float4x4_depth_plane(oblique);
            const float x = after.x / after.w, y = after.y / after.w, z = after.z / after.w;
            zox_tst_maths_track(&ahead_of, fabsf(depth.w / (z - (x * depth.x + y * depth.y + depth.z)) / deep - 1), i);
        }
        const float4 behind = zox_tst_clip_project(oblique, float3_scale(seen, 1.2f));
        disordered += past > 0 && behind.z / behind.w <= after.z / after.w;
    }
    zox_tst_maths_expect(local, 1e-3f, "float4x4_plane_to_local keeps a point's distance");
    zox_tst_maths_expect(screen, 1e-5f, "float4x4_clip_near leaves points where they were on the screen");
    zox_tst_maths_expect(ahead_of, 1e-2f, "float4x4_depth_plane tells how far ahead a point is");
    zox_tst_check(kept > 100 && clipped > 100, "[%i] points past the plane and [%i] before it, too few to tell", kept, clipped);
    zox_tst_check(!wrong, "[%i] points clipped that shouldn't be, or not that should", wrong);
    zox_tst_check(!disordered, "[%i] points behind another were drawn before it", disordered);
    const int swapped = zox_tst_clip_far_out(projection);
    zox_tst_check(!swapped, "[%i] of [%i] walls came before what's on them far out", swapped, zox_tst_maths_samples);
    const float4x4 same = float4x4_clip_near(projection, (float4) { 0, 0, 1, -1 });
    zox_tst_check(zox_tst_matrix_error(same, projection) == 0, "a plane behind the view changed it");
}
