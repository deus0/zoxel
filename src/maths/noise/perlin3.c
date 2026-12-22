// perlin3: seeded 3D perlin noise (improved noise: quintic fade, edge gradients), for caves (doc/design/caves.md)
//  - the same seed and position give the same value on any thread: each lattice corner's gradient is hashed from
//    the seed and the corner (position_seed), so there's no table to fill
//  - continuous: the fade is 0 and 1 at each lattice face, with no slope there
//  - 0 to 1, lattice corners 0.5: the raw noise peaked at +-1.03 in a search (2026-12-22), so it is scaled by 1/1.04
//    and clamped for any rarer peak
//  - frequency is lattice cells per unit, as perlin_noise
//  - tst maths_perlin3
static inline double perlin3_fade(const double t) {
    return t * t * t * (t * (t * 6.0 - 15.0) + 10.0);
}

// one of twelve edge directions (sixteen with four repeated) dotted with the offset from its corner
static inline double perlin3_gradient(const uint seed, const int x, const int y, const int z,
    const double dx, const double dy, const double dz) {
    const uint h = position_seed(seed, (int3) { x, y, z }) & 15;
    const double u = h < 8 ? dx : dy;
    const double v = h < 4 ? dy : (h == 12 || h == 14 ? dx : dz);
    return ((h & 1) ? -u : u) + ((h & 2) ? -v : v);
}

static inline double perlin3_lerp(const double a, const double b, const double t) {
    return a + (b - a) * t;
}

double perlin3(double x, double y, double z, const double frequency, const uint seed) {
    x *= frequency;
    y *= frequency;
    z *= frequency;
    const double fx = floor(x);
    const double fy = floor(y);
    const double fz = floor(z);
    const int ix = (int) fx;
    const int iy = (int) fy;
    const int iz = (int) fz;
    const double dx = x - fx;
    const double dy = y - fy;
    const double dz = z - fz;
    const double u = perlin3_fade(dx);
    const double v = perlin3_fade(dy);
    const double w = perlin3_fade(dz);
    const double x00 = perlin3_lerp(perlin3_gradient(seed, ix, iy, iz, dx, dy, dz),
        perlin3_gradient(seed, ix + 1, iy, iz, dx - 1, dy, dz), u);
    const double x10 = perlin3_lerp(perlin3_gradient(seed, ix, iy + 1, iz, dx, dy - 1, dz),
        perlin3_gradient(seed, ix + 1, iy + 1, iz, dx - 1, dy - 1, dz), u);
    const double x01 = perlin3_lerp(perlin3_gradient(seed, ix, iy, iz + 1, dx, dy, dz - 1),
        perlin3_gradient(seed, ix + 1, iy, iz + 1, dx - 1, dy, dz - 1), u);
    const double x11 = perlin3_lerp(perlin3_gradient(seed, ix, iy + 1, iz + 1, dx, dy - 1, dz - 1),
        perlin3_gradient(seed, ix + 1, iy + 1, iz + 1, dx - 1, dy - 1, dz - 1), u);
    const double noise = perlin3_lerp(perlin3_lerp(x00, x10, v), perlin3_lerp(x01, x11, v), w);
    const double value = 0.5 + noise * (0.5 / 1.04);
    return value < 0.0 ? 0.0 : (value > 1.0 ? 1.0 : value);
}

// octaves: each doubles the frequency, halves the weight and takes its own seed; the weighted mean stays 0 to 1
double perlin3_octaves(const double x, const double y, const double z, const double frequency, const uint seed,
    const int octaves) {
    double total = 0.0;
    double weights = 0.0;
    double amplitude = 1.0;
    double octave_frequency = frequency;
    for (int i = 0; i < octaves; i++) {
        total += perlin3(x, y, z, octave_frequency, seed + (uint) i * 0x9E3779B9u) * amplitude;
        weights += amplitude;
        amplitude *= 0.5;
        octave_frequency *= 2.0;
    }
    return weights > 0.0 ? total / weights : 0.5;
}
