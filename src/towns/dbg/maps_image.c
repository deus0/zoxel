// What the maps dump and its plan both draw with (maps_dump.c, maps_plan.c): rgb images, a pixel a block, into one folder
#define maps_dump_regions 3
char maps_dump_out[512] = "maps";
lint maps_dump_seed = 666;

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
    // the dump's list of its maps: its folder may hold another's
    snprintf(path, sizeof(path), "%s/dump.tsv", maps_dump_out);
    FILE* file = fopen(path, "a");
    if (file) {
        fprintf(file, "map\t%s\n", name);
        fclose(file);
    }
    return 1;
}

static inline color maps_dump_height_color(int height, int sea, int max_height) {
    const byte v = (byte) int_clamp(40 + height * 215 / int_max(max_height, 1), 0, 255);
    return height < sea ? (color) { v / 4, v / 3, (byte) int_min(v + 60, 255), 255 } : (color) { v, v, v, 255 };
}

static inline color maps_dump_biome_color(byte biome) {
    return color_rgb_to_color(hsv_to_color_rgb((float3) { (biome * 67) % 360, 55, 75 }));
}

// a region generated, its towns' roads too
static inline byte maps_dump_region_done(ecs* world, entity region) {
    if (zox_has(region, Generating)) {
        return 0;
    }
    entity towns[zox_children_capacity];
    const uint count = zox_get_children_by_id(world, region, towns, zox_children_capacity, zox_id(Town));
    for (uint t = 0; t < count; t++) {
        if (zox_getv(towns[t], GenerateTown)) {
            return 0;
        }
    }
    return 1;
}
