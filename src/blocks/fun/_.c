// for now - voxels
int generate_voxel_seed(const lint seed, const byte index) {
    return (int) seed_rand((uint) seed * 2246822519u + index * 3266489917u);
}

color generate_random_voxel_color() {
    const byte color_margin = 32;
    return (color) { color_margin + zox_rand() % (255 - color_margin * 2), color_margin + zox_rand() % (255 - color_margin * 2), color_margin + zox_rand() % (255 - color_margin * 2), 255 };
}

#include "solids.c"
// a block's model's cube, its blocks a side: its BlockSize up to a power of two (a lamp three tall in four), 1 for most
static inline byte block_cube_blocks(ecs* world, entity block) {
    const int3 size = zox_valid(block) && zox_has(block, BlockSize) ? zox_getv(block, BlockSize) : (int3) { 1, 1, 1 };
    byte cube = 1;
    while (cube < int_max(size.x, int_max(size.y, size.z))) {
        cube <<= 1;
    }
    return cube;
}

// a block's persistent ID, its entity's name under its realm: its name, numbered past the first of it (block_dirt,
//  block_dirt_2..), so it's the same each load whatever its seed or look (saves: chunks3/io/sys/block_table.c)
#define block_id_max 64
static inline void block_id_of(const char* name, int number, char* id) {
    char key[block_id_max - 16];
    zox_persistent_key(name, key, sizeof(key));
    snprintf(id, block_id_max, number > 1 ? "block_%s_%i" : "block_%s", key, number);
}
