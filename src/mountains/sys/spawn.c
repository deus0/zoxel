// A region's mountains (GenerateMountains, its work as it starts generating: the observer below), each a circle zone
//  - where plates close (UpliftMap) they stand close and tall, a range from region to region; elsewhere on land a lone
//    hill or peak now and then
//  - no taller than fits under the world's top, so none is cut flat
#define mountain_range_closing 0.25f    // how hard plates close (0 to 1) where a range starts
#define mountain_lone_chance 35         // percent of the regions off them with one
#define mountain_least 6                // blocks, less isn't worth one

void region_mountain_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Seed);
    zox_sys_in(BlockPosition2);
    zox_sys_in(BlockSize2);
    zox_sys_out(GenerateCounter);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Seed, seed);
        zox_sys_i(BlockPosition2, block_position);
        zox_sys_i(BlockSize2, block_size);
        zox_sys_o(GenerateCounter, counter);
        const entity terrain = zox_get_parent(world, e);
        TerrainHeights th;
        if (!zox_valid(terrain) || !terrain_heights_begin(world, terrain, &th)) {
            generate_step_end(world, e, zox_id(GenerateMountains), counter);
            continue;
        }
        const int2 region = { floor_div(block_position->value.x, block_size->value.x),
            floor_div(block_position->value.y, block_size->value.y) };
        const byte2 ground = continent_ground_read(world, terrain, th.seed, region);
        const float closing = float_max(0, ground.y - continent_uplift_still) / 127.0f;
        const byte range = closing >= mountain_range_closing;
        uint random = seed_stream((uint) seed->value, 61);
        const byte count = range ? 3 + (byte) (closing * 6) :
            ground.x >= terrain_land_open_sea && seed_next_chance(&random, mountain_lone_chance);
        // the region's placement zones, each mountain a circle apart from them (regions/fun/zones.c)
        RegionZones zones;
        region_zones_find(world, e, &zones);
        // the region's lakes too, so no mountain fills one (tst lakes)
        region_zones_add_lakes(world, terrain, block_position->value, block_size->value, &zones);
        const int top = render_distance_y * th.terrain_length - 1;
        for (byte j = 0; j < count; j++) {
            int2 position;
            byte radius;
            if (!region_zones_place_circle(&zones, seed->value, block_position->value, block_size->value, range ? 48 : 32, 128,
                &position, &radius)) {
                continue;
            }
            const byte type = range || seed_next_chance(&random, 40) ? zox_mountain_type_peak : zox_mountain_type_hill;
            const int room = top - 1 - terrain_height_at(&th, position);
            const int height = room * seed_next_range(&random, range ? 60 : 40, 101) / 100;
            if (height >= mountain_least) {
                spawn_mountain(world, prefab_mountain, e, position_seed2(seed->value, position), type, position, radius, height);
            }
        }
        generate_step_end(world, e, zox_id(GenerateMountains), counter);
    }
    zox_sys_on_end();
} zoxd_system(region_mountain_system);

// a region starts generating (core Generating): its mountains are work to do
void region_mountains_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateMountains));
}
