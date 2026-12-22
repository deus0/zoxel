// tst maths_perlin: 2D perlin never lines up with itself some cells along either axis (its land would repeat: x did every
//  8 cells, y every 32), differs by seed all over, and keeps the same for a seed and point
//  - run: bash bsh/tst.sh maths_perlin
#define zox_tst_perlin_cells 4096       // cells apart looked at
#define zox_tst_perlin_points 48        // points compared at each

// the first count of cells along an axis the noise is the same after, 0 none
static int zox_tst_perlin_repeats(uint seed, byte axis) {
    double first[zox_tst_perlin_points];
    for (int i = 0; i < zox_tst_perlin_points; i++) {
        first[i] = perlin_noise(32000.37 + i * 1.71, 32000.61 + i * 0.83, 1, seed);
    }
    for (int cells = 1; cells <= zox_tst_perlin_cells; cells++) {
        int same = 0;
        for (int i = 0; i < zox_tst_perlin_points; i++) {
            const double value = perlin_noise(32000.37 + i * 1.71 + (axis ? 0 : cells), 32000.61 + i * 0.83 + (axis ? cells : 0), 1, seed);
            same += fabs(value - first[i]) < 1e-6;
        }
        if (same > zox_tst_perlin_points / 2) {
            return cells;
        }
    }
    return 0;
}

static void zox_tst_perlin_check(ecs* world) {
    (void) world;
    const uint seeds[] = { 666, 1, 4242, 3000000007u };
    for (byte s = 0; s < 4; s++) {
        for (byte axis = 0; axis < 2; axis++) {
            const int cells = zox_tst_perlin_repeats(seeds[s], axis);
            zox_tst_check(!cells, "seed [%u] repeats every [%i] cells along [%s]", seeds[s], cells, axis ? "y" : "x");
        }
    }
    int differs = 0, same = 0;
    double low = 1, high = 0, total = 0;
    const int count = 100 * 100;
    for (int i = 0; i < count; i++) {
        const double x = 32000 + i % 100 * 0.37, y = 32000 + i / 100 * 0.37;
        const double value = perlin_octaves(x, y, 1, 666, 4);
        differs += perlin_octaves(x, y, 1, 666, 4) != value;
        same += fabs(perlin_octaves(x, y, 1, 667, 4) - value) < 1e-6;
        low = fmin(low, value);
        high = fmax(high, value);
        total += value;
    }
    zox_log("[tst] [metric] maths_perlin 4 octaves [%.3f] to [%.3f], average [%.3f]", low, high, total / count);
    zox_tst_check(!differs, "[%i] points differ the second time", differs);
    zox_tst_check(same < count / 100, "[%i] of [%i] points the same for the next seed", same, count);
    zox_tst_check(low > 0 && high < 1 && high - low > 0.4, "it goes from [%f] to [%f]", low, high);
}
