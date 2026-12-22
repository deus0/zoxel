// tst: mountain_vegetation, a mountain's middle third is cleared of vegetation (mountain_clears_vegetation, sys/maps.c)
//  - the check read `distance < 2 / (radius * 3)`, integer division: 0, nothing was ever cleared
//  - run: bash bsh/tst.sh mountain_vegetation
byte zox_tst_mountain_vegetation_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tst_mountain_vegetation_check(ecs* world) {
    (void) world;
    const int radius = 30;
    int cleared = 0;
    for (int d = 0; d <= radius; d++) {
        cleared += mountain_clears_vegetation(d, radius);
    }
    zox_log("[tst] [metric] mountain_vegetation [%i] of [%i] distances from the middle cleared", cleared, radius + 1);
    zox_tst_check(mountain_clears_vegetation(0, radius), "a mountain's middle keeps its vegetation");
    zox_tst_check(mountain_clears_vegetation(radius / 3 - 1, radius), "inside its middle third keeps its vegetation");
    zox_tst_check(!mountain_clears_vegetation(radius / 2, radius), "half way out is cleared");
}

// tst: mountain_shape, a mountain's shape (mountain_ground_at): the ground outside it as it was, its middle as high as it
//  says, a peak's top small and not a plateau, its sides not a perfect cone (gullies)
//  - run: bash bsh/tst.sh mountain_shape
void zox_tst_mountain_shape_check(ecs* world) {
    (void) world;
    const int ground = 20, most = 47, radius = 60, height = 24;
    for (byte type = 0; type < 2; type++) {
        const byte peak = type == zox_mountain_type_peak;
        for (uint seed = 1; seed <= 5; seed++) {
            const MountainShape m = { .radius = radius, .height = height, .type = type, .seed = seed };
            int outside = 0, over = 0, top = 0, uneven = 0;
            for (int x = -radius - 4; x <= radius + 4; x++) {
                for (int y = -radius - 4; y <= radius + 4; y++) {
                    const int h = mountain_ground_at(&m, (int2) { x, y }, ground, most);
                    outside += x * x + y * y >= radius * radius && h != ground;
                    over += h > ground + height;
                    top += h >= ground + height - 1;
                    uneven += h != mountain_ground_at(&m, (int2) { -x, -y }, ground, most);
                }
            }
            zox_log("[tst] mountain_shape type [%i] seed [%i] top [%i] columns, [%i] uneven", type, seed, top, uneven);
            zox_tst_check(!outside && !over, "it raises [%i] columns outside it, [%i] over its height", outside, over);
            zox_tst_check(mountain_ground_at(&m, int2_zero, ground, most) == ground + height, "its middle isn't its height");
            zox_tst_check(!peak || (top < 60 && uneven > 1000), "a peak has a top of [%i] columns, [%i] uneven", top, uneven);
        }
    }
}

void zox_tsts_mountains() {
    zox_tst_add("mountain_shape", zox_tst_mountain_vegetation_ready, zox_tst_mountain_shape_check, 30);
    zox_tst_add("mountain_vegetation", zox_tst_mountain_vegetation_ready, zox_tst_mountain_vegetation_check, 30);
}
