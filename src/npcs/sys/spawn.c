uint total_spawned_npcs_count = 0;
// npcs a frame at most: each brings its children (stats, body, skeleton, label), chunks streaming in together
//  spawned many in one frame (lag spikes), the rest of the chunks spawn theirs next frame
#define npcs_spawned_per_frame_max 4
uint npcs_spawned_frame = UINT32_MAX;
uint npcs_spawned_this_frame = 0;

// Only cloned or combined bodies initialize their bounds through a child vox; instanced models already know theirs
static inline byte npc_spawn_movement_locks(ecs* world, entity npc) {
    return movement_lock_chunk | ((zox_has(npc, CharacterUnique) || zox_has(npc, SkeletonOwner)) ? movement_lock_bounds : 0);
}

// a monster above its kind's level by how dangerous its region is (RegionDanger), from about half of it up to it, a
//  dungeon's deeper still
#define npc_dungeon_levels 2
static inline void npc_raise_levels(ecs* world, entity npc, entity type, entity region, uint seed, byte more) {
    if (!zox_has(type, Monster)) {
        return;
    }
    const byte danger = zox_valid(region) && zox_has(region, RegionDanger) ? zox_getv(region, RegionDanger) : 0;
    const byte levels = seed_range(seed, (danger + 1) / 2, danger + 1) + more;
    if (levels) {
        zox_setv(npc, LevelsRaise, levels);
    }
}

// dungeon monsters: the monster rooms of its region's dungeons whose floor is in this chunk (dungeons
//  dungeon_monster_rooms_in), each its count of monsters on its floor, the realm's Monster types by their SpawnChance
//  - their homes from npc_dungeon_home up (a room's first, its count after), alive ones not spawned again
//  - spots from the chunk's seed and the room's index: the same chunk, the same monsters
#define npc_dungeon_home 200
#define npc_dungeon_rooms_max 8
static inline byte npcs_spawn_dungeon_monsters(ecs* world, entity chunk, entity realm, entity terrain, entity region,
    int3 chunk_block, int length, float scale, uint seed, const entity* types, uint types_count,
    byte distance, byte invisible) {
    float total = 0;
    for (uint k = 0; k < types_count; k++) {
        total += zox_has(types[k], Monster) ? zox_getv(types[k], SpawnChance) : 0;
    }
    DungeonBox rooms[npc_dungeon_rooms_max];
    byte counts[npc_dungeon_rooms_max];
    const int rooms_count = total > 0 ? dungeon_monster_rooms_in(world, region, chunk_block,
        int3_add(chunk_block, int3_single(length - 1)), rooms, counts, npc_dungeon_rooms_max) : 0;
    if (!rooms_count) {
        return 0;
    }
    uint alive[(256 - npc_dungeon_home + 31) / 32] = { 0 };
    zox_each_link(world, chunk, ChunkCharacters, npc) {
        if (zox_valid(npc) && zox_has(npc, NpcHome) && zox_getv(npc, NpcHome) >= npc_dungeon_home) {
            const byte h = zox_getv(npc, NpcHome) - npc_dungeon_home;
            alive[h / 32] |= 1u << (h & 31);
        }
    }
    npc_homes_kept(world, realm, chunk, npc_dungeon_home, 256 - npc_dungeon_home, alive);
    byte spawned = 0, home = 0;
    for (int r = 0; r < rooms_count; r++) {
        // its floor in this chunk
        const int3 max = dungeon_box_max(&rooms[r]);
        const int x0 = int_max(rooms[r].min.x, chunk_block.x), x1 = int_min(max.x, chunk_block.x + length - 1);
        const int z0 = int_max(rooms[r].min.z, chunk_block.z), z1 = int_min(max.z, chunk_block.z + length - 1);
        uint rng = seed_stream(seed, 1000 + r);
        for (byte m = 0; m < counts[r] && home < 256 - npc_dungeon_home; m++, home++) {
            const int3 at = { seed_next_range(&rng, x0, x1 + 1), rooms[r].min.y, seed_next_range(&rng, z0, z1 + 1) };
            float rolled = total * (seed_next(&rng) % 10000) / 10000.0f;
            entity type = 0;
            for (uint k = 0; k < types_count && !type; k++) {
                rolled -= zox_has(types[k], Monster) ? zox_getv(types[k], SpawnChance) : 0;
                type = rolled < 0 && zox_has(types[k], Monster) ? types[k] : 0;
            }
            const float turn = seed_next_range(&rng, 0, 360) * degreesToRadians;
            const uint npc_seed = seed_next(&rng) % 10000;  // every draw made, spawned or not: the rest stay put
            if (!type || (alive[home / 32] & (1u << (home & 31)))) {
                continue;
            }
            const float3 position = { (at.x + 0.5f) * scale, (at.y + 0.5f) * scale, (at.z + 0.5f) * scale };
            const entity npc = spawn_character3_npc(world, type, realm, terrain, npc_seed, distance, invisible,
                position, quaternion_from_euler((float3) { 0, turn, 0 }), NULL);
            if (!npc) {
                continue;
            }
            movement_lock(world, npc, npc_spawn_movement_locks(world, npc));
            zox_link(world, chunk, ChunkCharacters, npc);
            zox_setv(npc, NpcHome, npc_dungeon_home + home);
            zox_setv(npc, HomePosition, position);
            npc_raise_levels(world, npc, type, region, npc_seed, npc_dungeon_levels);
            spawned++;
        }
    }
    return spawned;
}

// its column's population on its region's map (fun/population.c): towns busy, the wild quiet, all of it till the map's made
static inline int npc_chunk_population(ecs* world, entity chunk) {
    const entity tunk = zox_get_link(world, chunk, TunkLink);
    const int length = octree_size(zox_getv(chunk, NodeDepth));
    const int3 p = zox_getv(chunk, ChunkPosition);
    return region_population_at(world, zox_valid(tunk) ? zox_get_link(world, tunk, RegionLink) : 0,
        (int2) { p.x * length, p.z * length }, length);
}

// npcs walk on the surface: its column's top chunk with voxels (the one above air, or none), buried ones spawn none
//  (characters can't dig out of a cave yet), dungeon monsters aside
static inline byte npc_chunk_is_surface(ecs* world, entity chunk) {
    const entity above = zox_get(chunk, ChunkNeighbors)->value[direction_up];
    if (!zox_valid(above)) {
        return 1;
    }
    const VoxelNode* voxels = zox_get(above, VoxelNode);
    return !voxels->value && is_closed_VoxelNode(voxels);
}

// the npcs a chunk spawns (fewer only if it runs out of ground), its dungeon monsters aside
static inline byte npc_chunk_spawn_rate(ecs* world, entity chunk) {
    if (!npc_chunk_is_surface(world, chunk)) {
        return 0;
    }
    if (max_npcs) {
        return character_spawn_rate_max;
    }
    const uint seed = zox_getv(chunk, Seed);
    return npc_spawn_count(seed_range(seed, character_spawn_rate_min, character_spawn_rate_max),
        npc_chunk_population(world, chunk), seed);
}

// we need to check if chunk has generated yet - is there a component for this?
void terrain_characters_spawn_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    float dbg_length = 0;
    if (disable_npcs || !character_spawn_rate_max) {
        return;
    }
    uint spawned_count = 0;
    if (npcs_spawned_frame != ecs_run_count) {
        npcs_spawned_frame = ecs_run_count;
        npcs_spawned_this_frame = 0;
    }
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(NpcSpawnZone);
    zox_sys_in(Seed);
    zox_sys_in(VoxelNode);
    zox_sys_in(NodeDepth);
    zox_sys_in(ChunkNeighbors);
    zox_sys_in(RenderDistance);
    zox_sys_in(ChunkPosition);
    zox_sys_in(Position3D);
    zox_sys_in(BlockScale);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(NpcSpawnZone, active);
        zox_sys_i(Seed, seed);
        zox_sys_i(VoxelNode, voctree);
        zox_sys_i(NodeDepth, depth);
        zox_sys_i(ChunkNeighbors, neighbors);
        zox_sys_i(RenderDistance, render_distance);
        zox_sys_i(ChunkPosition, chunk_position);
        zox_sys_i(Position3D, positionf);
        zox_sys_i(BlockScale, cscale);
        // Only spawn if fully loaded
        if (!active->value) {
            continue;
        }
        // this frame's share spawned, the chunk spawns its npcs next frame
        if (npcs_spawned_this_frame >= npcs_spawned_per_frame_max) {
            break;
        }
        entity terrain = zox_get_parent(world, e);
#ifdef zox_safety_checks
        if (!zox_valid(terrain)) {
            zox_loge("Terrain missing on chunk3_terrain");
            continue;
        }
#endif
        // getters
        entity realm = zox_get_parent(world, terrain);
#ifdef zox_safety_checks
        if (!zox_valid(realm)) {
            zox_loge("Terrain missing on chunk3_terrain");
            continue;
        }
#endif
        // NOTE: If has No children or all air, we avoid
        if (!has_children_VoxelNode(voctree) || !voctree->value) {
            continue;
        }
        entity realm_characters[zox_realm_characters_max];
        const uint realm_characters_count = zox_get_links(
            world,
            realm,
            CharacterLinks,
            realm_characters,
            zox_realm_characters_max);
        if (!realm_characters_count) {
            continue;
        }
        entity chunk_above = neighbors->value[direction_up];
        // its surface is known once the chunk above has generated (npc_chunk_is_surface)
        if (zox_valid(chunk_above) && zox_has(chunk_above, Generating)) {
            continue;
        }
        const VoxelNode* voctree_above =
            zox_valid(chunk_above) ?
                zox_get(chunk_above, VoxelNode) :
                NULL;
        const entity tunk = zox_get_link(world, e, TunkLink);
        const int chunk_length = octree_size(depth->value);
        const int population = npc_chunk_population(world, e);
        const byte character_spawn_rate = npc_chunk_spawn_rate(world, e);
        // each type's weight here: villagers in towns, monsters in the wild (fun/population.c)
        const float town = population_town_share(population);
        float weights[zox_realm_characters_max];
        float weights_total = 0;
        for (uint k = 0; k < realm_characters_count; k++) {
            const entity type = realm_characters[k];
            weights[k] = npc_spawn_weight(zox_getv(type, SpawnChance), zox_has(type, Villager), zox_has(type, Monster), town);
            weights_total += weights[k];
        }
        // its dungeons' monster rooms first: dungeons are dark under towns too, their monsters there
        npcs_spawned_this_frame += npcs_spawn_dungeon_monsters(world, e, realm, terrain,
            zox_valid(tunk) ? zox_get_link(world, tunk, RegionLink) : 0,
            int3_scale(chunk_position->value, chunk_length), chunk_length, cscale->value, seed->value,
            realm_characters, realm_characters_count, render_distance->value, zox_has(e, Invisible));
        if (weights_total <= 0) {
            zox_add(e, CharactersSpawned);
            continue;
        }
        // its npcs still alive (out walking), by home index: the same rolls are made, they aren't spawned again
        uint alive = 0;
        zox_each_link(world, e, ChunkCharacters, npc) {
            if (zox_valid(npc) && zox_has(npc, NpcHome) && zox_getv(npc, NpcHome) < npc_dungeon_home) {
                alive |= 1u << (zox_getv(npc, NpcHome) & 31);
            }
        }
        npc_homes_kept(world, realm, e, 0, 32, &alive);
        zox_srand(seed->value);
        for (byte j = 0; j < character_spawn_rate; j++) {
            // Find Position First
            byte3 in_chunk_position;
            if (!find_random_position_on_ground(voctree, voctree_above, depth->value, 32, &in_chunk_position)) {
                if (dbg_log) {
                    zox_log("Failed find Position for NPC at [%ix%ix%i]:%i", chunk_position->value.x, chunk_position->value.y, chunk_position->value.z, j);
                }
                break;
            }
            // a random character type, by its weight here, a town chunk's first a villager (every town has some)
            const float rolled = zox_rand() / (RAND_MAX + 1.0f);
            entity meta = npc_spawn_type(world, realm_characters, weights, realm_characters_count, rolled, !j && town >= 1);
            if (!meta) {
                meta = npc_spawn_type(world, realm_characters, weights, realm_characters_count, rolled, 0);
            }
            if (!meta) {
                zox_loge("failed to find a spawn character_meta");
                continue;
            }
            lint npc_seed = rand_range(0, 10000);
            float3 position = byte3_to_float3(in_chunk_position);
            float3_scale_p(&position, cscale->value);
            float3_add_float3_p(&position, positionf->value); // chunk
            float3_add_float3_p(&position, float3_single(cscale->value * 0.5f));
            float4 rotation = quaternion_from_euler((float3) { 0, (zox_rand() % 361) * degreesToRadians, 0 });
            if (alive & (1u << (j & 31))) {
                continue;   // its rolls made (rand), it's still out there
            }
            entity e2 = spawn_character3_npc(
                world,
                meta,
                realm,
                terrain,
                npc_seed,
                render_distance->value,
                zox_has(e, Invisible),
                position,
                rotation,
                NULL);
            if (!e2) {
                zox_loge("Spawning NPC Failed");
                continue;
            }
            movement_lock(world, e2, npc_spawn_movement_locks(world, e2));
            zox_link(world, e, ChunkCharacters, e2);
            zox_setv(e2, NpcHome, j);
            zox_setv(e2, HomePosition, position);
            npc_raise_levels(world, e2, meta, zox_valid(tunk) ? zox_get_link(world, tunk, RegionLink) : 0, npc_seed, 0);
            npcs_spawned_this_frame++;
            if (dbg_length) {
                spawn_arrow3D(
                    world,
                    position,
                    (float3) {
                        0,
                        cscale->value * dbg_length,
                        0
                    },
                    0.1f,
                    6,
                    20);
            }
            if (dbg_log) {
                zox_log("Chunk %s Spawned NPC [%i / %i] at [%fx%fx%f]",
                    zox_getn(e),
                    spawned_count,
                    total_spawned_npcs_count,
                    position.x,
                    position.y,
                    position.z);
            }
            spawned_count++;
            total_spawned_npcs_count++;
        }
        zox_add(e, CharactersSpawned);
    }
    zox_sys_on_end();
} zoxd_system(terrain_characters_spawn_system);
