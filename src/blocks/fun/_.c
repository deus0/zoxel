// for now - voxels
int generate_voxel_seed(const lint seed, const byte index) {
    return (int) seed_rand((uint) seed * 2246822519u + index * 3266489917u);
}

color generate_random_voxel_color() {
    const byte color_margin = 32;
    return (color) { color_margin + zox_rand() % (255 - color_margin * 2), color_margin + zox_rand() % (255 - color_margin * 2), color_margin + zox_rand() % (255 - color_margin * 2), 255 };
}

#include "solids.c"