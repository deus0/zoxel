// What the maps dump and its plan both draw with (maps_dump.c, maps_plan.c): rgb images, a pixel a block, into one folder
#define maps_dump_regions 3
char maps_dump_out[512] = "maps";

static inline int maps_dump_region_blocks(ecs* world, entity terrain) {
    return octree_size(zox_getv(terrain, NodeDepth)) * region_dividor;
}

static inline void maps_dump_set(byte* image, int side, int x, int y, color c) {
    if (x < 0 || y < 0 || x >= side || y >= side) {
        return;
    }
    byte* p = &image[((size_t) y * side + x) * 3];
    p[0] = c.r;
    p[1] = c.g;
    p[2] = c.b;
}

static inline byte maps_dump_save(const char* name, const byte* pixels, int side) {
    char path[640];
    snprintf(path, sizeof(path), "%s/%s.bmp", maps_dump_out, name);
    if (!zox_save_bmp(path, pixels, (int2) { side, side })) {
        zox_loge("[maps] couldn't write [%s]", path);
        return 0;
    }
    return 1;
}
