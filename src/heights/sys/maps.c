// A tunk's height map (GenerateHeights, its work as it starts generating: the observer below), once its biomes are
//  made (its query's !GenerateBiomes), the nearest tunks first
void height_map_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TunkLod);
    zox_sys_in(TunkPosition);
    zox_sys_in(BiomeMap);
    zox_sys_in(RenderDistance);
    zox_sys_out(GenerateCounter);
    zox_sys_out(HeightMap);
    byte nearest = 255;
    for (int i = 0; i < it->count; i++) {
        nearest = byte_min(nearest, RenderDistance_[i].value);
    }
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TunkLod, lod);
        zox_sys_i(TunkPosition, tunk_position);
        zox_sys_i(BiomeMap, biome_map);
        zox_sys_i(RenderDistance, distance);
        zox_sys_o(GenerateCounter, counter);
        zox_sys_o(HeightMap, heightmap);
        if (distance->value > nearest) {
            continue;
        }
#ifdef zox_safety_checks
        if (!zox_disable_biomes && !made_BiomeMap(biome_map, lod->value)) {
            zox_logw("[biome_map] biome map wasn't generated in time");
            continue;
        }
#endif
        const entity terrain = zox_get_parent(world, e);
        TerrainHeights th;
        if (!terrain_heights_begin(world, terrain, &th)) {
            zox_loge("Invalid terrain, realm or its biomes");
            continue;
        }
        const byte terrain_depth = zox_getv(terrain, NodeDepth);
        const byte terrain_length = th.terrain_length;
        // now generate heightmap
        byte length = octree_size(lod->value);
        int2 map_size = int2_single(length);
        byte depth_difference = octree_size(terrain_depth - lod->value);
        int2 global_position_start = (int2) {
            tunk_position->value.x * terrain_length,
            tunk_position->value.y * terrain_length
        };
        int2 global_position = global_position_start;
        int2 position = int2_zero;
        const byte refines = !zox_has(e, TunkMapsDrawn);
        byte map[length * length];
        for (position.x = 0; position.x < length; position.x++, global_position.x += depth_difference) {
            global_position.y = global_position_start.y;
            for (position.y = 0; position.y < length; position.y++, global_position.y += depth_difference) {
                const int index = int2_array_index(position, map_size);
                const byte2 column = { position.x, position.y };
                map[index] = refines && has_HeightMap(heightmap, lod->value, column) ?
                    getv_HeightMap(heightmap, lod->value, column) : terrain_height_at(&th, global_position);
            }
        }
        from_array_HeightMap(heightmap, lod->value, map);
        generate_step_end(world, e, zox_id(GenerateHeights), counter);
    }
    zox_sys_on_end();
} zoxd_system(height_map_system);

// a tunk starts generating (core Generating): its height map is work to do
void tunk_heights_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateHeights));
}
