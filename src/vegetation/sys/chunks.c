// NOTE: Places vegetation, only in top chunks: a terrain chunk's generate step (GenerateVegetation, its work as it
//  starts generating: the observer below), after its landfill and caves (its query's !GenerateLandfill, !GenerateCaves)
void vegetation_chunk3_system(iter* it) {
    zox_sys_on_begin();
    short grass_height = terrain_grass_height * render_distance_y;
    short stone_height = terrain_stone_height * render_distance_y;
    byte max_process = 0; // 16;
    byte max_veggie_height = 16;    // max tree height / veggies
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(NodeDepth);
    zox_sys_in(ChunkPosition);
    zox_sys_out(GenerateCounter);
    zox_sys_out(VoxelNode);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(NodeDepth, depth);
        zox_sys_i(ChunkPosition, chunk_position);
        zox_sys_o(GenerateCounter, counter);
        zox_sys_o(VoxelNode, voctree);
        if (zox_disable_vegetation) {
            generate_step_end(world, e, zox_id(GenerateVegetation), counter);
            continue;
        }
        // NOTE: Delay if past limit [max_process]
        if (max_process && process_count > max_process) {
            continue;
        }
        entity terrain = zox_get_parent(world, e);
        entity realm = zox_get_parent(world, terrain);
#ifdef zox_safety_checks
        if (!zox_valid(realm)) {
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
        entity tunk = zox_get_link(world, e, TunkLink);
#ifdef zox_safety_checks
        if (!zox_valid(tunk)) {
            zox_loge("[Vegetation] Invalid [Tunk] at [%ix%ix%i]", chunk_position->value.x, chunk_position->value.y, chunk_position->value.z);
            continue;
        }
#endif
        // its tunk's lod raised since its landfill: its maps are made again, we wait
        if (zox_has(tunk, Generating)) {
            continue;
        }
        const byte build_depth = depth->value;
        byte terrain_depth = zox_getv(terrain, NodeDepth);
        byte is_max_depth = build_depth == terrain_depth;
        byte length = octree_size(build_depth);
        int3 chunk_block_position = chunk_position_to_block_position(chunk_position->value, terrain_depth);
        // lakes' bowls grow nothing (heights/fun lakes): no trees out of the water
        TerrainHeights lake_th;
        const byte has_lakes = terrain_heights_begin(world, terrain, &lake_th);
        // nor does a cave's mouth: its ground is open (the height map doesn't know, and a tree's ground can be in the
        //  chunk under this one, so its region's segments are asked, not the voxels)
        CaveSegments caves = { 0 };
        const int columns = octree_size(terrain_depth) - 1;
        cave_segments_in(world, zox_get_link(world, tunk, RegionLink),
            int3_sub(chunk_block_position, (int3) { 0, max_veggie_height, 0 }),
            int3_add(chunk_block_position, int3_single(columns)), &caves);
        // its tunk's maps, finer than it if raised: a cell's corner read, as a map its size is made
        const byte tunk_lod = zox_getv(tunk, TunkLod);
        const byte map_scale = octree_size(tunk_lod - build_depth);
        const int2 map_size = int2_single(octree_size(tunk_lod));
        byte hmultiplier = powers_of_two[terrain_depth - build_depth];
        const BiomeMap* biome_map = zox_get(tunk, BiomeMap);
        const HeightMap* height_map = zox_get(tunk, HeightMap);
        const VegetationMap* vegetation_map = zox_get(tunk, VegetationMap);
#ifdef zox_safety_checks
        if (!vegetation_map->length) {
            zox_loge("Invalid [Tunk] [vegetation_map] at [%ix%ix%i]", chunk_position->value.x, chunk_position->value.y, chunk_position->value.z);
            continue;
        }
#endif
        entity biome = 0;
        byte soil_grass_id = 0;
        byte grass_id = 0;
        byte wood_id = 0;
        byte flower_id = 0;
        byte leaves_id = 0;
        // its octree locked while written, readers can run alongside (thread_safety.md)
        spinlock* write_lock = zox_octree_lock(world, e);
        zox_octree_lock_begin(write_lock);
        byte3 position;
        for (position.x = 0; position.x < length; position.x++) {
            for (position.z = 0; position.z < length; position.z++) {
                const int2 map_position = { position.x * map_scale, position.z * map_scale };
                int index = int2_array_index(map_position, map_size);
#ifdef zox_safety_checks
                if (!zox_disable_biomes && index >= biome_map->length) {
                    zox_loge("Vegetation: Map Index OOB [%i] : [%i].. Pos [%ix%i] Size [%ix%i]", index, biome_map->length, map_position.x, map_position.y, map_size.x, map_size.y);
                    continue;
                }
#endif
                // Ignore fill if too high
                byte height = height_map->value[index];
                if (height + max_veggie_height < chunk_block_position.y) {
                    continue;
                }
                byte biome_id = !zox_disable_biomes ?
                    biome_map->value[index] :
                    0;
                byte veggie = vegetation_map->value[index];
                if (has_lakes) {
                    const int2 global = { chunk_block_position.x + position.x * hmultiplier, chunk_block_position.z + position.z * hmultiplier };
                    TerrainLake lake;
                    if (terrain_lake_in_cell(&lake_th, global, &lake) && terrain_lake_dip(&lake, global)) {
                        continue;
                    }
                }
                // NOTE: No need for vegetation under the sea
                //  (maybe some sea weed later)
                if (veggie == zox_vegetation_dirt) {
                    continue;
                }
                if (height <= grass_height || height >= stone_height) {
                    continue;
                }
                if (caves.length && cave_voxel_open(&caves, (int3) { chunk_block_position.x + position.x * hmultiplier,
                    height / hmultiplier * hmultiplier, chunk_block_position.z + position.z * hmultiplier }, hmultiplier)) {
                    continue;
                }
                // NOTE: Checks if outer bounds to determine if on top of world
#ifdef zox_safety_checks
                if (biome_id >= realm_biomes->length) {
                    zox_loge("Biome ID OOB [%i] of [%i]", biome_id, realm_biomes->length);
                    continue;
                }
#endif
                entity target_biome = realm_biomes->value[biome_id];
#ifdef zox_safety_checks
                if (!zox_valid(target_biome)) {
                    zox_loge("Biome is invalid [%i]", biome_id);
                    continue;
                }
#endif
                // NOTE: Updates our cache of our biome
                if (biome != target_biome) {
                    biome = target_biome;
                    // Get our biome vegetation blocks
                    entity soil_grass = zox_get_child_by_id(world, biome, zox_id(BlockSoilGrass));
                    entity grass = zox_get_child_by_id(world, biome, zox_id(BlockGrass));
                    entity wood = zox_get_child_by_id(world, biome, zox_id(BlockWood));
                    entity flower = zox_get_child_by_id(world, biome, zox_id(BlockFlower));
                    entity leaves = zox_get_child_by_id(world, biome, zox_id(BlockLeaves));
                    // Get IDs from Entitites
                    soil_grass_id = zox_valid(soil_grass) ? zox_getv(soil_grass, BlockIndex) : 0;
                    grass_id = zox_valid(grass) ? zox_getv(grass, BlockIndex) : 0;
                    wood_id = zox_valid(wood) ? zox_getv(wood, BlockIndex) : 0;
                    flower_id = zox_valid(flower) ? zox_getv(flower, BlockIndex) : 0;
                    leaves_id = zox_valid(leaves) ? zox_getv(leaves, BlockIndex) : 0;
                }
                // NOTE: All Vegetation has grass underneath except wood
                if (veggie != zox_vegetation_trees) {
                    int global_y = height;
                    if (height >= chunk_block_position.y) {
                        position.y = (global_y - chunk_block_position.y) / hmultiplier;
                        if (position.y >= 0 && position.y < length) {
                            if (height >= chunk_block_position.y && height < chunk_block_position.y + length) {
                                set_VoxelNode(
                                    voctree,
                                    build_depth,
                                    position,
                                    soil_grass_id);
                            }
                        }
                    }
                }
                // NOTE: Only do other vegetation if max depth
                if (!is_max_depth) {
                    continue;
                }
                if (veggie == zox_vegetation_weeds) {
                    if (grass_id) {
                        int global_y = height + 1;
                        if (global_y >= chunk_block_position.y) {
                            position.y = (global_y - chunk_block_position.y) / hmultiplier;
                            if (position.y >= 0 && position.y < length) {
                                if (!getv_VoxelNode(voctree, build_depth, position)) {
                                    set_VoxelNode(
                                        voctree,
                                        build_depth,
                                        position,
                                        grass_id);
                                }
                            }
                        }
                    }
                } else if (veggie == zox_vegetation_trees) {
                    // a trunk, seeded height, and leaves around its top (vegetation/fun), the canopy stays in the
                    //  tree's cell, so in this chunk's columns
                    const int2 column = (int2) { chunk_block_position.x + position.x * hmultiplier,
                        chunk_block_position.z + position.z * hmultiplier };
                    const int trunk = get_tree_height(column, zox_getv(terrain, Seed));
                    vegetation_draw_tree(voctree, build_depth, position, chunk_block_position.y, hmultiplier, height,
                        trunk, wood_id, leaves_id);
                } else if (veggie == zox_vegetation_flowers) {
                    if (flower_id) {
                        int global_y = height + 1;
                        if (global_y >= chunk_block_position.y) {
                            position.y = (global_y - chunk_block_position.y) / hmultiplier;
                            if (position.y >= 0 && position.y < length) {
                                if (!getv_VoxelNode(voctree, build_depth, position)) {
                                    set_VoxelNode(
                                        voctree,
                                        build_depth,
                                        position,
                                        flower_id);
                                }
                            }
                        }
                    }
                }
            }
        }
        zox_octree_lock_end(write_lock);
        dispose_CaveSegments(&caves);
        generate_step_end(world, e, zox_id(GenerateVegetation), counter);
        zox_sys_increment();
    }
    zox_sys_on_end();
} zoxd_system(vegetation_chunk3_system);

// a terrain chunk starts generating (core Generating), not a loaded one: its vegetation is work to do
void chunk_vegetation_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateVegetation));
}
