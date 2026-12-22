// A tunk's biome map (GenerateBiomes, its work as it starts generating: the observer below), then its biome link
void biome_map_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TunkLod);
    zox_sys_in(TunkPosition);
    zox_sys_out(GenerateCounter);
    zox_sys_out(BiomeMap);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TunkLod, lod);
        zox_sys_i(TunkPosition, tunk_position);
        zox_sys_o(GenerateCounter, counter);
        zox_sys_o(BiomeMap, biomes);
        if (zox_disable_biomes) {
            generate_step_end(world, e, zox_id(GenerateBiomes), counter);
            continue;
        }
        entity terrain = zox_get_parent(world, e);
        #ifdef zox_safety_checks
        if (!zox_valid(terrain)) {
            zox_loge("Invalid terrain");
            continue;
        }
        #endif
        entity realm = zox_get_parent(world, terrain);
        #ifdef zox_safety_checks
        if (!zox_valid(realm)) {
            zox_loge("Invalid realm");
            continue;
        }
        #endif
        const BiomeLinks* realm_biomes = zox_get(realm, BiomeLinks);
        #ifdef zox_safety_checks
        if (!realm_biomes->length) {
            zox_loge("No Biomes on Realm");
            continue;
        }
        #endif
        byte biomes_count = byte_clamp(realm_biomes->length, 0, 255);
        lint seed = zox_getv(terrain, Seed);
        byte terrain_depth = zox_getv(terrain, NodeDepth);
        byte terrain_length = octree_size(terrain_depth);
        byte length = octree_size(lod->value);
        byte depth_difference = octree_size(terrain_depth - lod->value);
        int2 global_position_start = (int2) {
            tunk_position->value.x * terrain_length,
            tunk_position->value.y * terrain_length
        };
        const BiomeClimates climates = get_biome_climates(terrain_length, seed, biomes_count);
        // drawn by area, a biome's inside as one (biomes/fun/map.c)
        byte map[length * length];
        BiomeGrid grid = { &climates, seed, terrain_length, global_position_start, depth_difference, length, map, lod->value, biomes };
        draw_biome_square(&grid, int2_zero, length);
        from_array_BiomeMap(biomes, lod->value, map);
        biome_map_link(world, e, map, length * length);
        generate_step_end(world, e, zox_id(GenerateBiomes), counter);
    }
    zox_sys_on_end();
} zoxd_system(biome_map_system);

// a tunk starts generating (core Generating): its biome map is work to do
void tunk_biomes_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateBiomes));
}
