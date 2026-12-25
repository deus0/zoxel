// tst: turn_about, float3_turn_about and float3_angle_about (one undoes the other) and float_wrap, pure logic
//  - ahead (z) turned a quarter about up is right (x), the angle back between them a quarter, the other way round minus it
//  - turned about any axis what's along it stays, its length too
//  - float_wrap: inside it stays, past either end it comes round, its size is 0 again
//  - run: bash bsh/tst.sh turn_about
static void zox_tst_turn_about_check(ecs* world) {
    (void) world;
    const float quarter = (float) M_PI * 0.5f;
    const float3 up = { 0, 1, 0 }, ahead = { 0, 0, 1 }, right = { 1, 0, 0 };
    const float3 turned = float3_turn_about(ahead, up, quarter);
    zox_tst_check(float3_distance(turned, right) < 1e-5f, "ahead turned a quarter about up is (%f %f %f), want (1 0 0)", turned.x, turned.y, turned.z);
    zox_tst_check(fabsf(float3_angle_about(ahead, right, up) - quarter) < 1e-5f, "ahead to right is [%f], want a quarter", float3_angle_about(ahead, right, up));
    zox_tst_check(fabsf(float3_angle_about(right, ahead, up) + quarter) < 1e-5f, "right to ahead is [%f], want minus a quarter", float3_angle_about(right, ahead, up));
    const float3 along = float3_turn_about((float3) { 3, 2, 0 }, right, 1);
    zox_tst_check(fabsf(along.x - 3) < 1e-5f && fabsf(float3_length(along) - sqrtf(13)) < 1e-5f, "turned about x (3 2 0) is (%f %f %f)", along.x, along.y, along.z);
    const float wraps[5][2] = { { 1, 1 }, { 5, 1 }, { -1, 3 }, { -9, 3 }, { 4, 0 } };
    for (byte i = 0; i < 5; i++) {
        zox_tst_check(fabsf(float_wrap(wraps[i][0], 4) - wraps[i][1]) < 1e-6f, "[%f] in 4 is [%f], want [%f]", wraps[i][0], float_wrap(wraps[i][0], 4), wraps[i][1]);
    }
}

static void zox_tsts_turn_about(void) {
    zox_tst_add("turn_about", zox_tst_maths_ready, zox_tst_turn_about_check, 10);
    zox_tst_set_manual("turn_about");
    zox_tst_set_setup("turn_about", NULL, 1);
}
