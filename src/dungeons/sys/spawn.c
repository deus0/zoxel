// NOTE: Spawns Dungeons per Region: each a zone apart from the region's others, its layout (fun/layout.c) spawned
//  with it as its children, before the region goes on (chunks carve them once it's done, sys/chunks.c)
//  - under the ground: its floor beneath the lowest ground over its zone (fun/layout.c dungeon_floor_level), over the
//    terrain's bottom chunk (its obsidian)
//  - stairs to dry ground inside the region, with a shaft where stairs cannot fit
#define dungeon_ground_step 8   // blocks between the ground heights sampled over a zone

// the lowest ground over a zone, sampled every dungeon_ground_step blocks and along its edges
static inline int dungeon_ground_low(const TerrainHeights* th, int2 center, byte2 zone) {
    const int2 low = { center.x - zone.x / 2, center.y - zone.y / 2 };
    int ground = INT_MAX;
    for (int x = 0; x <= zone.x; x += dungeon_ground_step) {
        for (int z = 0; z <= zone.y; z += dungeon_ground_step) {
            const int2 column = { low.x + int_min(x, zone.x - 1), low.y + int_min(z, zone.y - 1) };
            ground = int_min(ground, terrain_height_at(th, column));
        }
    }
    return ground;
}

// the ground over a column for its stairs, dungeon_no_surface where it's wet
typedef struct {
    const TerrainHeights* heights;
    int sea;
    int2 low, high;
} DungeonSurface;

static int dungeon_surface_at(const void* context, int2 column) {
    const DungeonSurface* s = context;
    // A chunk only carves the layouts owned by its region. Keep the stair walls inside it too.
    if (column.x < s->low.x || column.x > s->high.x || column.y < s->low.y || column.y > s->high.y) {
        return dungeon_no_surface;
    }
    const int height = terrain_height_at(s->heights, column);
    return height >= terrain_water_level_at(s->heights, column, s->sea) ? height : dungeon_no_surface;
}

void dungeons_spawn_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    uint max_attempts = 100;
    byte2 spawn_counts = (byte2) { 1, 9 };
    byte2 min_size = (byte2) { 48, 48 };
    byte2 max_size = (byte2) { 128, 128 };
    byte2 margins = byte2_single(8);
    byte2 padding = byte2_single(12);
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Seed);
    zox_sys_in(BlockPosition2);
    zox_sys_in(BlockSize2);
    zox_sys_out(GenerateCounter);
    const int sea = terrain_sea_height * render_distance_y;
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Seed, seed);
        zox_sys_i(BlockPosition2, block_position);
        zox_sys_i(BlockSize2, block_size);
        zox_sys_o(GenerateCounter, counter);
        byte spawn_count = seed_range(seed->value, spawn_counts.x, spawn_counts.y);
        entity terrain = zox_get_parent(world, e);
        if (!zox_valid(terrain)) {
            continue;
        }
        // the ground over each dungeon, if the terrain has heights (a bare terrain has none: no shaft, floor at 0)
        TerrainHeights th;
        const byte has_heights = terrain_heights_begin(world, terrain, &th);
        const int bottom = zox_has(terrain, NodeDepth) ? -render_distance_y * octree_size(zox_getv(terrain, NodeDepth)) + 2 : INT_MIN / 2;
        // the region's placement zones (mountains, towns, earlier dungeons), each dungeon a rect apart from them
        RegionZones zones;
        region_zones_find(world, e, &zones);
        for (int j = 0; j < spawn_count; j++) {
            int2 position;
            byte2 size;
            if (!region_zones_place_rect(&zones, seed->value + j * 7919, block_position->value, block_size->value,
                margins, min_size, max_size, padding, max_attempts, &position, &size)) {
                continue;
            }
            const lint dungeon_seed = position_seed2(seed->value, position);
            const int ground = has_heights ? dungeon_ground_low(&th, position, size) : 0;
            DungeonLayout layout;
            dungeon_layout(&layout, dungeon_seed, position, size, dungeon_floor_level(dungeon_seed, ground, bottom));
            const int2 wall = int2_single(layout.wall);
            const DungeonSurface surface = {
                &th, sea, int2_add(block_position->value, wall),
                int2_sub(int2_add(block_position->value, block_size->value), int2_add(wall, int2_single(1)))
            };
            if (has_heights && !dungeon_layout_stairs(&layout, dungeon_seed, dungeon_surface_at, &surface)) {
                const int2 column = dungeon_shaft_column(&layout);
                const int surface = terrain_height_at(&th, column);
                if (surface >= terrain_water_level_at(&th, column, sea)) {
                    dungeon_layout_shaft(&layout, surface);
                }
            }
            dungeon_layout_roles(&layout, dungeon_seed);
            const entity dungeon = spawn_dungeon(world, prefab_dungeon, e, dungeon_seed, position, size);
            spawn_dungeon_layout(world, dungeon, &layout);
            if (dbg_log) {
                zox_log(" + Dungeon [%ix%i] Size [%ix%i] rooms [%i] corridors [%i]", position.x, position.y, size.x, size.y,
                    layout.rooms_count, layout.corridors_count);
            }
        }
        generate_step_end(world, e, zox_id(GenerateDungeons), counter);
    }
    zox_sys_on_end();
} zoxd_system(dungeons_spawn_system);

// a region starts generating (core Generating): its dungeons are work to do, once its towns are placed
void region_dungeons_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateDungeons));
}
