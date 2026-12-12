// --dungeon-map: dungeon layouts as an image, written at boot, then the game quits (bsh/tools/dungeon_map.sh)
//  - a sheet of 4 x 4 layouts, seeds from --dungeon-seed on (666), each zone sized by its seed as the spawner's range
//  - seen from above through its floor's first air layer, each block what a chunk makes of it (dungeon_voxel_at, the
//    voxels chunks carve): rock dark, walls grey, rooms sand, the entrance green, corridors brown, shafts red, stairs blue from dark at the landing to bright at the surface;
//    its zone's edge yellow, its grid's cells faint; monster rooms' floors red tinted, chests gold, a dark mark on
//    their front block (the way they face)
//  - pure: no world, the same seed draws the same image (compare a change's sheet before and after)
//  - logs each layout's rooms, corridors, loops, monster rooms, monsters and chests ([dungeon] lines)
#define dungeon_map_tiles 4
#define dungeon_map_tile (128 + 2 * (dungeon_stairs_max + dungeon_wall_max + 2))
#define dungeon_map_scale 2     // pixels a block
byte dungeon_map_enabled = 0;
uint dungeon_map_seed = 666;
const char* dungeon_map_out = "dungeons";

void process_arguments_dungeon_map(ecs* world, char* args[], int count) {
    (void) world;
    for (int i = 1; i < count; i++) {
        if (strcmp(args[i], "--dungeon-map") == 0) {
            dungeon_map_enabled = 1;
        } else if (strcmp(args[i], "--dungeon-seed") == 0 && i + 1 < count) {
            dungeon_map_seed = (uint) atol(args[++i]);
        } else if (strcmp(args[i], "--dungeon-out") == 0 && i + 1 < count) {
            dungeon_map_out = args[++i];
        }
    }
}

static inline color_rgb dungeon_map_color(const DungeonLayout* l, const DungeonBox* boxes, int count, int3 block,
    int2 center, byte2 zone, int2 origin, int2 cells)
{
    // Project the whole exit onto the floor slice, including steps above it.
    for (byte i = 0; i < l->exit_count; i++) {
        const DungeonBox* c = &l->corridors[l->exit_first + i];
        const int3 max = dungeon_box_max(c);
        if (block.x >= c->min.x && block.x <= max.x && block.z >= c->min.z && block.z <= max.z) {
            return l->exit_stairs ? (color_rgb) { 50, 90 + 130 * i / (l->exit_count - 1), 230 } :
                (color_rgb) { 200, 50, 40 };
        }
    }
    for (byte i = 0; i < l->chests_count; i++) {
        const DungeonChestSpot* chest = &l->chests[i];
        if (chest->at.x == block.x && chest->at.z == block.z) {
            return (color_rgb) { 250, 200, 40 };
        }
        const int3 front = int3_add(chest->at, block_direction_offset(chest->direction, (int3) { 0, 0, 1 }));
        if (front.x == block.x && front.z == block.z) {
            return (color_rgb) { 150, 110, 40 };
        }
    }
    const byte voxel = dungeon_voxel_at(boxes, count, block, block);
    if (voxel == dungeon_voxel_air) {
        for (byte i = 0; i < l->rooms_count; i++) {
            if (dungeon_box_overlaps(&l->rooms[i], block, block, 0)) {
                if (!i) {
                    return (color_rgb) { 120, 210, 110 };
                }
                return l->room_roles[i] & dungeon_role_monsters ? (color_rgb) { 225, 150, 130 } : (color_rgb) { 225, 205, 160 };
            }
        }
        return (color_rgb) { 160, 120, 70 };
    }
    if (voxel == dungeon_voxel_wall) {
        return (color_rgb) { 130, 130, 140 };
    }
    const int2 low = { center.x - zone.x / 2, center.y - zone.y / 2 };
    const int2 high = { low.x + zone.x - 1, low.y + zone.y - 1 };
    if ((block.x >= low.x && block.x <= high.x && (block.z == low.y || block.z == high.y)) ||
        (block.z >= low.y && block.z <= high.y && (block.x == low.x || block.x == high.x))) {
        return (color_rgb) { 230, 200, 60 };
    }
    const int2 grid = { block.x - origin.x, block.z - origin.y };
    if (grid.x >= 0 && grid.y >= 0 && grid.x <= cells.x * dungeon_cell && grid.y <= cells.y * dungeon_cell &&
        (grid.x % dungeon_cell == 0 || grid.y % dungeon_cell == 0)) {
        return (color_rgb) { 48, 48, 56 };
    }
    return (color_rgb) { 32, 30, 34 };
}

static int dungeon_map_surface(const void* context, int2 column) {
    (void) context;
    (void) column;
    return 16;
}

static byte dungeon_map_save(const char* path) {
    const int side = dungeon_map_tiles * dungeon_map_tile * dungeon_map_scale;
    byte* rgb = malloc((size_t) side * side * 3);
    if (!rgb) {
        return 0;
    }
    for (int t = 0; t < dungeon_map_tiles * dungeon_map_tiles; t++) {
        const uint seed = dungeon_map_seed + t;
        // its zone: the spawner's range (sys/spawn.c, 48 to 128), its seed's
        uint rng = seed_stream(seed, 3);
        const byte2 zone = { seed_next_range(&rng, 48, 129), seed_next_range(&rng, 48, 129) };
        const int2 center = int2_single(dungeon_map_tile / 2);
        DungeonLayout layout;
        dungeon_layout(&layout, seed, center, zone, 0);
        if (!dungeon_layout_stairs(&layout, seed, dungeon_map_surface, NULL)) {
            dungeon_layout_shaft(&layout, 16);
        }
        dungeon_layout_roles(&layout, seed);
        const int loops = layout.corridors_count - layout.exit_count - (layout.rooms_count - 1);
        int monster_rooms = 0, monsters = 0;
        for (byte i = 0; i < layout.rooms_count; i++) {
            monster_rooms += (layout.room_roles[i] & dungeon_role_monsters) != 0;
            monsters += layout.room_monsters[i];
        }
        zox_log("[dungeon] seed [%u] zone [%ix%i] rooms [%i] corridors [%i] loops [%i] monster rooms [%i] monsters [%i] chests [%i] exit [%s, %i boxes]",
            seed, zone.x, zone.y, layout.rooms_count, layout.corridors_count, loops, monster_rooms, monsters, layout.chests_count,
            layout.exit_stairs ? "stairs" : "shaft", layout.exit_count);
        const int2 cells = dungeon_grid_cells(zone);
        const int2 origin = dungeon_grid_origin(center, cells);
        DungeonBox boxes[dungeon_rooms_max + dungeon_corridors_max];
        const int count = dungeon_layout_boxes(&layout, boxes);
        const int tile_x = (t % dungeon_map_tiles) * dungeon_map_tile, tile_z = (t / dungeon_map_tiles) * dungeon_map_tile;
        for (int z = 0; z < dungeon_map_tile; z++) {
            for (int x = 0; x < dungeon_map_tile; x++) {
                // its floor's first air layer
                color_rgb c = dungeon_map_color(&layout, boxes, count, (int3) { x, 0, z }, center, zone, origin, cells);
                if (x == 0 || z == 0) {
                    c = (color_rgb) { 0, 0, 0 };
                }
                for (int py = 0; py < dungeon_map_scale; py++) {
                    for (int px = 0; px < dungeon_map_scale; px++) {
                        const int ix = (tile_x + x) * dungeon_map_scale + px, iz = (tile_z + z) * dungeon_map_scale + py;
                        byte* pixel = &rgb[((size_t) iz * side + ix) * 3];
                        pixel[0] = c.r;
                        pixel[1] = c.g;
                        pixel[2] = c.b;
                    }
                }
            }
        }
    }
    const byte ok = zox_save_png(path, rgb, side, side);
    free(rgb);
    return ok;
}

void dungeon_map_on_boot(ecs* world) {
    (void) world;
    if (!dungeon_map_enabled) {
        return;
    }
    char path[640];
    const int length = snprintf(path, sizeof(path), "%s/layouts.png", dungeon_map_out);
    if (length >= 0 && length < (int) sizeof(path) && zox_mkdirs(dungeon_map_out) && dungeon_map_save(path)) {
        zox_log("[dungeon] wrote [%s]", path);
    } else {
        zox_loge("[dungeon] couldn't write layouts.png in [%s]", dungeon_map_out);
    }
    engine_end();
}

void dungeon_map_boot_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        dungeon_map_on_boot(world);
    }
}
