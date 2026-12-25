// What a dump's maps show, beside them, for the tool that reads them (bsh/tools/maps/):
//  - dump.tsv: a fact a row: its seed, blocks a pixel, first block, a region's blocks, the sea, where a game starts, and
//    the maps that are not the land (aside: drawings, lods); then a row a map saved (maps_dump_save)
//  - legend.tsv: a colour a map holds a row, with its value and name; a map with none is read by its colours alone
typedef struct {
    byte value;
    const char* name;
    color c;
} MapsKey;

static const MapsKey maps_town_keys[] = {
    { zox_town_type_none, "none", { 16, 16, 16, 255 } },
    { zox_town_type_zone, "zone", { 70, 64, 56, 255 } },
    { zox_town_type_wall, "wall", { 200, 200, 200, 255 } },
    { zox_town_type_wall_edge, "wall edge", { 225, 225, 225, 255 } },
    { zox_town_type_wall_spike, "wall spike", { 250, 250, 250, 255 } },
    { zox_town_type_gate, "gate", { 220, 80, 80, 255 } },
    { zox_town_type_home, "home", { 170, 120, 80, 255 } },
    { zox_town_type_road, "road", { 150, 140, 170, 255 } },
    { zox_town_type_lamp, "lamp", { 255, 230, 90, 255 } },
    { zox_town_type_torch, "torch", { 255, 180, 60, 255 } },
    { zox_town_type_highway, "highway", { 240, 150, 50, 255 } },
};
static const MapsKey maps_vegetation_keys[] = {
    { zox_vegetation_dirt, "dirt", { 110, 80, 50, 255 } },
    { zox_vegetation_grass, "grass", { 90, 170, 70, 255 } },
    { zox_vegetation_weeds, "weeds", { 140, 150, 60, 255 } },
    { zox_vegetation_trees, "trees", { 30, 90, 40, 255 } },
    { zox_vegetation_flowers, "flowers", { 230, 120, 180, 255 } },
};
#define maps_keys_count(keys) (sizeof(keys) / sizeof(MapsKey))

static inline color maps_key_color(const MapsKey* keys, byte count, byte value) {
    for (byte i = 0; i < count; i++) {
        if (keys[i].value == value) {
            return keys[i].c;
        }
    }
    return (color) { 128, 128, 128, 255 };
}

static inline void maps_legend_row(FILE* file, const char* map, int value, const char* name, color c) {
    fprintf(file, "%s\t%i\t%s\t%i\t%i\t%i\n", map, value, name, c.r, c.g, c.b);
}

static void maps_legend_keys(FILE* file, const char* map, const MapsKey* keys, byte count) {
    for (byte i = 0; i < count; i++) {
        maps_legend_row(file, map, keys[i].value, keys[i].name, keys[i].c);
    }
}

// a name without its id after it (desert_10286)
static inline void maps_legend_name(ecs* world, entity e, char* name, int size) {
    const char* named = zox_valid(e) ? zox_get_name(e) : NULL;
    snprintf(name, size, "%s", named ? named : "none");
    char* end = strrchr(name, '_');
    if (end) {
        *end = 0;
    }
}

// scale: blocks a pixel; low: the first block; top: the height its colours reach
void maps_legend_write(ecs* world, entity terrain, int scale, int low, int top) {
    const char* map = scale > 1 ? "regions_height" : "height";
    const int sea = terrain_sea_height * render_distance_y, middle = maps_dump_region_blocks(world, terrain) / 2;
    FILE* file = maps_plan_table("legend", "map\tvalue\tname\tr\tg\tb");
    if (file) {
        for (int height = 0; height <= top; height++) {
            maps_legend_row(file, map, height, height < sea ? "sea" : "land", maps_dump_height_color(height, sea, top));
        }
        const BiomeLinks* biomes = zox_get(zox_get_parent(world, terrain), BiomeLinks);
        for (int i = 0; i < biomes->length; i++) {
            char name[64];
            maps_legend_name(world, biomes->value[i], name, sizeof(name));
            maps_legend_row(file, scale > 1 ? "regions_biome" : "biome", i, name, maps_dump_biome_color(i));
        }
        if (scale == 1) {
            maps_legend_keys(file, "vegetation", maps_vegetation_keys, maps_keys_count(maps_vegetation_keys));
            maps_legend_keys(file, "town", maps_town_keys, maps_keys_count(maps_town_keys));
            // a slice's blocks, by their voxels (maps_slice.c)
            const BlockLinks* blocks = zox_get(zox_get_parent(world, terrain), BlockLinks);
            for (int i = 0; i < blocks->length; i++) {
                const entity block = blocks->value[i];
                char name[64];
                maps_legend_name(world, block, name, sizeof(name));
                maps_legend_row(file, "slice", i + 1, zox_valid(block) && zox_has(block, BlockRoad) ? "road" : name,
                    zox_valid(block) && zox_has(block, Color) ? zox_getv(block, Color) : color_black);
            }
        }
        fclose(file);
    }
    file = maps_plan_table("dump", "fact\tvalue");
    if (file) {
        fprintf(file, "seed\t%li\nscale\t%i\nlow\t%i\nregion\t%i\nsea\t%i\nstart_x\t%i\nstart_z\t%i\naside\t%s\n", (long) maps_dump_seed,
            scale, low, middle * 2, sea, middle, middle, scale > 1 ? "regions_lod regions_plan" : "lod plan overview");
        fclose(file);
    }
}

