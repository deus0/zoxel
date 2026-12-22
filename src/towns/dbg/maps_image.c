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

// the sea darker the deeper, then land from its shore up: sand, green, tan, brown, white
static inline color maps_dump_height_color(int height, int sea, int max_height) {
    if (height < sea) {
        const byte v = (byte) (40 + height * 100 / int_max(sea, 1));
        return (color) { v / 4, v / 2, v + 60, 255 };
    }
    static const color ramp[] = { { 214, 196, 130, 255 }, { 84, 150, 62, 255 }, { 170, 160, 84, 255 }, { 128, 92, 62, 255 },
        { 250, 250, 250, 255 } };
    const float at = clampf((height - sea) / (float) int_max(max_height - sea, 1), 0, 1);
    // the shore's sand is the first 2 blocks, most land is low: the ramp by the root
    const float t = sqrtf(at) * 4;
    const byte i = (byte) int_min((int) t, 3);
    return color_mix(ramp[i + 1], ramp[i], t - i);
}

// a climate map's value, 0 to 255: cold blue to hot red, or dry sand to wet blue
static inline color maps_dump_climate_color(byte value, byte humidity) {
    const color low = humidity ? (color) { 214, 184, 120, 255 } : (color) { 60, 90, 200, 255 };
    const color high = humidity ? (color) { 30, 80, 170, 255 } : (color) { 210, 60, 40, 255 };
    return color_mix(high, low, value / 255.0f);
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
