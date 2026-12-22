// tst maths_perlin3: seeded 3D perlin is the same for a seed and point, differs by seed, stays 0 to 1, spans it,
//  and steps a little between neighbours, also across each lattice face (where a broken fade jumps)
#define zox_tst_perlin3_samples 4000
#define zox_tst_perlin3_step 0.001          // lattice cells between neighbours
#define zox_tst_perlin3_step_change 0.01    // its slope stays under 10 a cell

static inline double zox_tst_perlin3_coordinate() {
    return (double) zox_tst_maths_rand() * 40.0;
}

static void zox_tst_perlin3_check(ecs* world) {
    (void) world;
    zox_tst_maths_seed = 1234;
    const double first = perlin3(1.3, -2.7, 5.1, 1.0, 7);
    perlin3(9.1, 4.2, -3.3, 1.0, 8);
    zox_tst_check(perlin3(1.3, -2.7, 5.1, 1.0, 7) == first, "perlin3 changed for the same seed and point");
    zox_tst_check(perlin3(0.0, 3.0, -4.0, 1.0, 7) == 0.5, "perlin3 isn't 0.5 on a lattice corner");
    int same_seed_differs = 0;
    int other_seed_same = 0;
    int out_of_range = 0;
    double low = 1.0;
    double high = 0.0;
    zox_tst_maths_worst step = { 0, 0 };
    zox_tst_maths_worst face_step = { 0, 0 };
    zox_tst_maths_worst octave_step = { 0, 0 };
    for (int i = 0; i < zox_tst_perlin3_samples; i++) {
        const double x = zox_tst_perlin3_coordinate();
        const double y = zox_tst_perlin3_coordinate();
        const double z = zox_tst_perlin3_coordinate();
        const uint seed = (uint) i * 31u;
        const double value = perlin3(x, y, z, 1.0, seed);
        same_seed_differs += perlin3(x, y, z, 1.0, seed) != value;
        other_seed_same += fabs(perlin3(x, y, z, 1.0, seed + 1) - value) < 1e-9;
        const double octaves = perlin3_octaves(x, y, z, 0.5, seed, 4);
        out_of_range += !(value >= 0.0 && value <= 1.0) || !(octaves >= 0.0 && octaves <= 1.0);
        low = value < low ? value : low;
        high = value > high ? value : high;
        // a neighbour along one axis, then a pair either side of a lattice face on that axis
        const int axis = i % 3;
        const double d = zox_tst_perlin3_step;
        const double dx = axis == 0 ? d : 0, dy = axis == 1 ? d : 0, dz = axis == 2 ? d : 0;
        zox_tst_maths_track(&step, (float) fabs(perlin3(x + dx, y + dy, z + dz, 1.0, seed) - value), i);
        zox_tst_maths_track(&octave_step, (float) fabs(perlin3_octaves(x + dx, y + dy, z + dz, 0.5, seed, 4) - octaves), i);
        const double fx = axis == 0 ? floor(x) : x, fy = axis == 1 ? floor(y) : y, fz = axis == 2 ? floor(z) : z;
        const double before = perlin3(fx - dx * 0.5, fy - dy * 0.5, fz - dz * 0.5, 1.0, seed);
        const double after = perlin3(fx + dx * 0.5, fy + dy * 0.5, fz + dz * 0.5, 1.0, seed);
        zox_tst_maths_track(&face_step, (float) fabs(after - before), i);
    }
    zox_tst_check(same_seed_differs == 0, "perlin3 gave [%i] different values for the same seed and point", same_seed_differs);
    zox_tst_check(other_seed_same < zox_tst_perlin3_samples / 100, "perlin3 matched the next seed at [%i] of [%i] points",
        other_seed_same, zox_tst_perlin3_samples);
    zox_tst_check(out_of_range == 0, "perlin3 left 0 to 1 at [%i] points", out_of_range);
    zox_tst_check(low < 0.2 && high > 0.8, "perlin3 only spans [%f] to [%f]", low, high);
    zox_tst_maths_expect(step, zox_tst_perlin3_step_change, "perlin3 neighbour step");
    zox_tst_maths_expect(face_step, zox_tst_perlin3_step_change, "perlin3 step across a lattice face");
    zox_tst_maths_expect(octave_step, zox_tst_perlin3_step_change * 4, "perlin3_octaves neighbour step");
}
