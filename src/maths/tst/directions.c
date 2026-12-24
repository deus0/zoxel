// tst: maths_directions, direction helpers (fun/direction.c) agree with each other
//  - normal_to_direction inverts direction_to_normal for every named direction
//  - reverse_direction flips the normal a direction maps to
//  - reverse_direction is its own inverse and passes an unknown direction through
//  - run: bash bsh/tst.sh maths_directions
static void zox_tst_maths_directions_check(ecs* world) {
    (void) world;
    const byte directions[6] = { direction_left, direction_right, direction_down, direction_up, direction_back, direction_front };
    int back_ok = 0, flip_ok = 0, twice_ok = 0;
    for (int i = 0; i < 6; i++) {
        const byte d = directions[i];
        const byte d_back = normal_to_direction(direction_to_normal(d));
        back_ok += d_back == d;
        const float3 flipped = direction_to_normal(reverse_direction(d));
        flip_ok += float3_equals(flipped, float3_scale(direction_to_normal(d), -1));
        twice_ok += reverse_direction(reverse_direction(d)) == d;
    }
    zox_tst_check(back_ok == 6, "normal_to_direction(direction_to_normal(d)) gave d for [%i] of 6", back_ok);
    zox_tst_check(flip_ok == 6, "reverse_direction flipped the normal for [%i] of 6", flip_ok);
    zox_tst_check(twice_ok == 6, "reverse_direction twice gave d for [%i] of 6", twice_ok);
    zox_tst_check(reverse_direction(200) == 200, "an unknown direction [%i] didn't come back as it is", reverse_direction(200));
}
