#ifndef zox_module_universe
// tst: npcs_after_load, a loaded game has npcs round the player (they were gone after loading, outside towns)
//  - continues a saved game (continue_game), waits after the player spawns, counts npcs and the chunks that spawn them
//  - regular: one known wild spot; npcs_after_load_world: the original four spots, town and wild, for the game soak
//      npcs near it (across the ground) and the population there; out of towns, where its chunks spawned theirs, some
//      npcs (the wild rounded its spawn rolls down to none)
//  - run: bash bsh/tst.sh npcs_after_load (zox_tst_save=<realm folder> for a real save)
#define zox_tst_nal_spots 4
int zox_tst_nal_total = 1;

byte zox_tst_continue_game_ready(ecs* world);  // tst/_.c, below
double zox_tst_nal_spawned = 0, zox_tst_nal_arrived = 0, zox_tst_nal_streamed = 0;
int zox_tst_nal_npcs = 0, zox_tst_nal_zones = 0, zox_tst_nal_spawned_chunks = 0, zox_tst_nal_near = 0, zox_tst_nal_population = 0;
int zox_tst_nal_spot = -1;
float3 zox_tst_nal_start;
int zox_tst_nal_spot_near[zox_tst_nal_spots], zox_tst_nal_spot_population[zox_tst_nal_spots];
byte zox_tst_nal_spot_town[zox_tst_nal_spots];
int zox_tst_nal_spot_tunk[zox_tst_nal_spots], zox_tst_nal_spot_region[zox_tst_nal_spots], zox_tst_nal_spot_chunks[zox_tst_nal_spots];
// the chunks round it: the npcs the spawner rolls (npc_chunk_spawn_rate), the ones linked to them (ChunkCharacters)
int zox_tst_nal_spot_expected[zox_tst_nal_spots], zox_tst_nal_spot_homed[zox_tst_nal_spots];

// npcs within distance blocks of p across the ground (any height)
static inline int zox_tst_nal_count_near(ecs* world, float3 p, float distance) {
    int count = 0;
    ecs_iter_t it = ecs_each_id(world, zox_id(Npc));
    while (ecs_each_next(&it)) {
        for (int i = 0; i < it.count; i++) {
            if (zox_has(it.entities[i], Position3D)) {
                const float3 n = zox_getv(it.entities[i], Position3D);
                count += float2_distance((float2) { n.x, n.z }, (float2) { p.x, p.z }) < distance;
            }
        }
    }
    return count;
}

// the population (0 to 255) of the chunk column at p
static inline int zox_tst_nal_population_at(ecs* world, entity terrain, float3 p) {
    const float scale = zox_getv(terrain, BlockScale);
    const int chunk_length = octree_size(zox_getv(terrain, NodeDepth));
    const int3 chunk = real_position_to_chunk_position(p, chunk_length, scale);
    const entity region = zox_tst_player_region(world);
    return region_population_at(world, region, (int2) { chunk.x * chunk_length, chunk.z * chunk_length }, chunk_length);
}

static inline byte zox_tst_npcs_spawn_settled(ecs* world, int* zones, int* spawned, int* dirty_out, int* pending_out) {
    int dirty = 0, pending = 0;
    *zones = 0;
    *spawned = 0;
    ecs_iter_t it = ecs_each_id(world, zox_id(NpcSpawnZone));
    while (ecs_each_next(&it)) {
        const NpcSpawnZone* values = ecs_field(&it, NpcSpawnZone, 0);
        for (int i = 0; i < it.count; i++) {
            const entity chunk = it.entities[i];
            *zones += values[i].value != 0;
            *spawned += zox_has(chunk, CharactersSpawned);
            dirty += zox_has(chunk, NpcSpawnZoneDirty) && zox_getv(chunk, NpcSpawnZoneDirty);
            if (zox_getv(chunk, RenderDistance) <= character_spawn_distance) {
                const entity terrain = zox_get_parent(world, chunk);
                const byte depth = zox_valid(terrain) ? zox_getv(terrain, NodeDepth) : 0;
                const byte lod = zox_has(chunk, ChunkLodDirty) ? zox_getv(chunk, ChunkLodDirty) : zox_chunk_lod_dirty_end;
                pending += zox_has(chunk, GenerateChunk) || !zox_valid(terrain) ||
                    zox_getv(chunk, RenderDepth) != depth || zox_getv(chunk, NodeDepth) != depth ||
                    (lod != zox_chunk_lod_dirty_end && lod < zox_chunk_lod_dirty_spawn);
                if (zox_has(chunk, VoxelNode)) {
                    const VoxelNode* voxels = zox_get(chunk, VoxelNode);
                    if (has_children_VoxelNode(voxels) && voxels->value && !zox_has(chunk, CharactersSpawned)) {
                        pending++;
                    }
                }
            }
        }
    }
    if (dirty_out) *dirty_out = dirty;
    if (pending_out) *pending_out = pending;
    return *zones > 0 && !dirty && !pending;
}

// a column's chunks that spawned theirs: the npcs they rolled (npc_chunk_spawn_rate, 0 under the surface), the ones
//  homed in them (dungeon monsters aside)
static inline void zox_tst_nal_column(ecs* world, entity tunk, int* expected, int* homed) {
    if (!zox_valid(tunk)) {
        return;
    }
    const Chunk3Stack* stack = zox_get(tunk, Chunk3Stack);
    for (int k = 0; k < stack->length; k++) {
        const entity c = stack->value[k];
        if (!zox_valid(c) || !zox_has(c, CharactersSpawned)) {
            continue;
        }
        *expected += npc_chunk_spawn_rate(world, c);
        zox_each_link(world, c, ChunkCharacters, npc) {
            *homed += zox_valid(npc) && zox_has(npc, NpcHome) && zox_getv(npc, NpcHome) < npc_dungeon_home;
        }
    }
}

byte zox_tst_npcs_after_load_ready(ecs* world) {
    zox_set_enabled(camera_render3_system, 0);
    zox_set_enabled(camera_render_ui_system, 0);
    if (!zox_tst_nal_spawned) {
        if (!zox_tst_continue_game_ready(world)) {
            return 0;
        }
        zox_tst_nal_spawned = zox_current_time;
        zox_set_enabled(camera_render3_system, 0);
        zox_set_enabled(camera_render_ui_system, 0);
    }
    zox_tst_waiting = "npcs after loading";
    zox_tst_progress((int) (zox_current_time - zox_tst_nal_spawned));
    const entity character = zox_tst_player_character(world);
    const entity terrain = zox_get_link(world, character, TerrainLink);
    const float scale = zox_getv(terrain, BlockScale);
    if (zox_tst_nal_spot < 0) {
        const byte settled = zox_tst_npcs_spawn_settled(world, &zox_tst_nal_zones, &zox_tst_nal_spawned_chunks, NULL, NULL);
        if (!settled && zox_current_time - zox_tst_nal_spawned < 8) {
            return 0;
        }
        zox_tst_nal_npcs = zox_count_types(Npc);
        const float3 p = zox_getv(character, Position3D);
        zox_tst_nal_near = zox_tst_nal_count_near(world, p, 32 * scale);
        zox_tst_nal_population = zox_tst_nal_population_at(world, terrain, p);
        zox_tst_nal_start = p;
        zox_tst_nal_spot = 0;
        zox_tst_nal_arrived = zox_current_time;
    }
    // the spot: 120 blocks out each way from the start, held high up while the land round it streams in
    const float2 ways[zox_tst_nal_spots] = { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 } };
    const float out = 120 * scale;
    const int way = zox_tst_nal_total == 1 ? 1 : zox_tst_nal_spot;
    const float3 spot = { zox_tst_nal_start.x + ways[way].x * out, 90 * scale,
        zox_tst_nal_start.z + ways[way].y * out };
    zox_setv(character, Position3D, spot);
    zox_setv(character, Velocity3D, float3_zero);
    // until its land has streamed in (its tunk, up to 30s), then a while for its npcs
    {
        const int chunk_length = octree_size(zox_getv(terrain, NodeDepth));
        const int3 chunk = real_position_to_chunk_position(spot, chunk_length, scale);
        const entity tunk = int2_hashmap_get(zox_get(terrain, TunkLinks)->value, (int2) { chunk.x, chunk.z });
        if (!zox_valid(tunk) && zox_current_time - zox_tst_nal_arrived < 30) {
            return 0;
        }
        if (zox_valid(tunk) && !zox_tst_nal_streamed) {
            zox_tst_nal_streamed = zox_current_time;
        }
        int zones, spawned;
        if (zox_tst_nal_streamed && !zox_tst_npcs_spawn_settled(world, &zones, &spawned, NULL, NULL) &&
            zox_current_time - zox_tst_nal_streamed < 8)
        {
            return 0;
        }
    }
    zox_log("[tst] spot [%i] at block [%.0fx%.0f], streamed after [%.1fs]", zox_tst_nal_spot, spot.x / scale, spot.z / scale,
        zox_tst_nal_streamed ? zox_tst_nal_streamed - zox_tst_nal_arrived : -1.0);
    zox_tst_nal_streamed = 0;
    const int s = zox_tst_nal_spot;
    zox_tst_nal_spot_near[s] = zox_tst_nal_count_near(world, spot, 48 * scale);
    zox_tst_nal_spot_population[s] = zox_tst_nal_population_at(world, terrain, spot);
    zox_tst_nal_spot_town[s] = town_at(world, (int2) { (int) floorf(spot.x / scale), (int) floorf(spot.z / scale) }) != 0;
    // its tunk, the tunk's region, and its chunks that spawned their npcs
    const int chunk_length = octree_size(zox_getv(terrain, NodeDepth));
    const int3 chunk = real_position_to_chunk_position(spot, chunk_length, scale);
    const entity tunk = int2_hashmap_get(zox_get(terrain, TunkLinks)->value, (int2) { chunk.x, chunk.z });
    zox_tst_nal_spot_tunk[s] = zox_valid(tunk);
    zox_tst_nal_spot_region[s] = zox_valid(tunk) && zox_valid(zox_get_link(world, tunk, RegionLink));
    zox_tst_nal_spot_chunks[s] = zox_tst_nal_spot_expected[s] = zox_tst_nal_spot_homed[s] = 0;
    if (zox_valid(tunk)) {
        const Chunk3Stack* stack = zox_get(tunk, Chunk3Stack);
        for (int k = 0; k < stack->length; k++) {
            zox_tst_nal_spot_chunks[s] += zox_valid(stack->value[k]) && zox_has(stack->value[k], CharactersSpawned);
        }
    }
    // the columns round it (5x5): their chunks' npcs and rolls
    for (int x = -2; x <= 2; x++) {
        for (int z = -2; z <= 2; z++) {
            const entity column = int2_hashmap_get(zox_get(terrain, TunkLinks)->value, (int2) { chunk.x + x, chunk.z + z });
            zox_tst_nal_column(world, column, &zox_tst_nal_spot_expected[s], &zox_tst_nal_spot_homed[s]);
        }
    }
    zox_tst_nal_spot++;
    zox_tst_nal_arrived = zox_current_time;
    return zox_tst_nal_spot >= zox_tst_nal_total;
}

void zox_tst_npcs_after_load_check(ecs* world) {
    (void) world;
    zox_log("[tst] [metric] npcs_after_load [%i] npcs, [%i] chunks in the spawn zone, [%i] spawned theirs",
        zox_tst_nal_npcs, zox_tst_nal_zones, zox_tst_nal_spawned_chunks);
    zox_log("[tst] [metric] npcs_after_load [%i] npcs within 32 blocks, the population there [%i] of 255", zox_tst_nal_near, zox_tst_nal_population);
    for (int s = 0; s < zox_tst_nal_total; s++) {
        zox_log("[tst] [metric] npcs_after_load spot [%i]: [%i] npcs within 48 blocks, population [%i] of 255, in a town [%i], tunk [%i] region [%i] chunks spawned [%i], the chunks round it have [%i] npcs of [%i] rolled",
            s, zox_tst_nal_spot_near[s], zox_tst_nal_spot_population[s], zox_tst_nal_spot_town[s], zox_tst_nal_spot_tunk[s], zox_tst_nal_spot_region[s], zox_tst_nal_spot_chunks[s],
            zox_tst_nal_spot_homed[s], zox_tst_nal_spot_expected[s]);
    }
    zox_tst_check(zox_tst_nal_zones > 0, "no chunks in the npc spawn zone after loading");
    zox_tst_check(zox_tst_nal_npcs > 0, "no npcs after loading");
    // each spot's chunks have the npcs their population rolled (none buried); out of towns some were rolled (the wild rounded
    //  its rolls down to 0 once)
    int wild_expected = 0;
    for (int s = 0; s < zox_tst_nal_total; s++) {
        zox_tst_check(zox_tst_nal_spot_homed[s] == zox_tst_nal_spot_expected[s], "spot [%i]: the chunks round it have [%i] npcs, they rolled [%i]",
            s, zox_tst_nal_spot_homed[s], zox_tst_nal_spot_expected[s]);
        wild_expected += zox_tst_nal_spot_town[s] ? 0 : zox_tst_nal_spot_expected[s];
    }
    zox_tst_check(wild_expected > 0, "no npcs rolled out of towns, the spawn count check was vacuous");
}

void zox_tst_npcs_after_load_setup() {
    zox_tst_load_games_setup();
    zox_tst_nal_total = 1;
}

void zox_tst_npcs_after_load_world_setup() {
    zox_tst_load_games_setup();
    zox_tst_nal_total = zox_tst_nal_spots;
}

void zox_tsts_npcs_after_load(ecs* world) {
    zox_tst_add("npcs_after_load", zox_tst_npcs_after_load_ready, zox_tst_npcs_after_load_check, 120);
    zox_tst_set_setup("npcs_after_load", zox_tst_npcs_after_load_setup, 1);
    zox_tst_set_game("npcs_after_load");
    zox_tst_add("npcs_after_load_world", zox_tst_npcs_after_load_ready, zox_tst_npcs_after_load_check, 240);
    zox_tst_set_setup("npcs_after_load_world", zox_tst_npcs_after_load_world_setup, 1);
    zox_tst_set_game("npcs_after_load_world");
}

#endif
