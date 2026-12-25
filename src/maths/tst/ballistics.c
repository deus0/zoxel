// tst: maths_ballistics, a throw lands where it's aimed: level, up a cliff, down one, straight up, with no gravity
//  - run: bash bsh/tst.sh maths_ballistics
void zox_tst_maths_ballistics_check(ecs* world) {
    (void) world;
    const float3 from = { 1, 2, 3 };
    const float3 aims[] = { { 9, 2, 3 }, { -4, 9, 6 }, { 5, -12, -8 }, { 1, 7, 3 }, { 1, 2, 3 } };
    const float3 gravities[] = { { 0, -9.8f, 0 }, { 0, 0, 0 }, { 3, 0, 0 } };
    for (int i = 0; i < (int) (sizeof(aims) / sizeof(aims[0])); i++) {
        for (int j = 0; j < 3; j++) {
            for (float seconds = 0.2f; seconds < 2; seconds += 0.6f) {
                const float3 v = ballistic_velocity(from, aims[i], gravities[j], seconds);
                const float off = zox_tst_maths_error3(ballistic_position(from, v, gravities[j], seconds), aims[i]);
                zox_tst_check(off < 0.001f, "aim [%i] gravity [%i] in [%.1f]s lands [%f] off", i, j, seconds, off);
            }
        }
    }
}
