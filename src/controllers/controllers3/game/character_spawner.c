// why the players character has not spawned yet, for tests/debugging
const char* zox_player_spawn_blocked = "";

byte find_position_in_terrain(
    ecs* world,
    entity terrain,
    int3 block_position,
    TerrainPlace* output)
{
    float block_scale = zox_getv(terrain, BlockScale);
    byte terrain_depth = zox_getv(terrain, NodeDepth);
    int3 chunk_position = block_position_to_chunk_position(block_position, terrain_depth);
    const ChunkLinks* chunks = zox_get(terrain, ChunkLinks);
    entity chunk;
    const VoxelNode *voxel_node_above = NULL;
    byte node_depth = 0;
    byte found_position = 0;
    byte3 in_chunk_position = byte3_zero;
    // its own column first (a home's door), then anywhere in its chunk
    const byte length = octree_size(terrain_depth);
    const byte2 column = (byte2) { ((block_position.x % length) + length) % length, ((block_position.z % length) + length) % length };
    for (byte pass = 0; pass < 2 && !found_position; pass++) {
        const byte exact = !pass;
        voxel_node_above = NULL;
        for (sbyte y = render_distance_y; y >= -render_distance_y; y--) {
            chunk_position.y = y;
            chunk = int3_hashmap_get(chunks->value, chunk_position);
            // NOTE: a missing chunk may still be streaming in, search lower ones
            //  - this retries every frame, so missing chunks only report every few seconds (it spammed 7 lines a frame)
            if (!zox_valid(chunk)) {
                static double last_missing_log = 0;
                if (zox_current_time - last_missing_log > 5.0) {
                    last_missing_log = zox_current_time;
                    zox_logw("Spawn finder: missing Chunk at [%ix%ix%i], Chunks [%i]",
                        chunk_position.x, chunk_position.y, chunk_position.z,
                        count_int3_hashmap(chunks->value));
                }
                continue;
            }
            // If generating, we wait until done
            if (zox_has(chunk, Generating)) {
                static char reason[96];
                snprintf(reason, sizeof(reason), "chunk [%ix%ix%i] generating, work left [%i]", chunk_position.x, chunk_position.y, chunk_position.z, zox_getv(chunk, GenerateCounter));
                zox_player_spawn_blocked = reason;
                return 0;
            }
            // a chunk being deleted (streamed away) has lost its voxels: wait, like a missing one
            if (!zox_has(chunk, VoxelNode) || !zox_has(chunk, NodeDepth)) {
                zox_player_spawn_blocked = "a chunk in the column is being deleted";
                return 0;
            }
            const VoxelNode* chunkd = zox_get(chunk, VoxelNode);
            node_depth = zox_getv(chunk, NodeDepth);
            const byte ground = exact && node_depth == terrain_depth ?
                find_position_on_ground(chunkd, voxel_node_above, node_depth, column) : 255;
            if (ground != 255) {
                in_chunk_position = (byte3) { column.x, ground, column.y };
                found_position = 1;
                break;
            }
            if (!exact && find_random_position_on_ground(
                chunkd,
                voxel_node_above,
                node_depth,
                200,
                &in_chunk_position))
            {
                found_position = 1;
                break;
            }
            voxel_node_above = chunkd;
        }
    }
    if (!found_position) {
        zox_player_spawn_blocked = "no ground found in column";
        static double last_failed_log = 0;
        if (zox_current_time - last_failed_log > 5.0) {
            last_failed_log = zox_current_time;
            int count = count_int3_hashmap(chunks->value);
            zox_loge("Failed finding spawn position for player in column [%ix%i]; Chunks [%i]",
                chunk_position.x, chunk_position.z, count);
        }
        return 0;
    }
    float3 positionf = byte3_to_float3(in_chunk_position);
    float3_scale_p(&positionf, block_scale);
    if (zox_valid(chunk)) {
        float3 chunk_positionf = zox_getv(chunk, Position3D);
        float3_add_float3_p(&positionf, chunk_positionf); // chunk
    }
    float3_add_float3_p(&positionf, float3_single(block_scale * 0.5f));
    float4 rotation = quaternion_from_euler(
        (float3) {
            0,
            (zox_rand() % 361) * degreesToRadians,
            0 });
    output->chunk = chunk;
    output->chunk_position = chunk_position;
    output->position = positionf;
    output->rotation = rotation;
    return 1;
}

// whether the terrain has streamed in where a character will stand (its chunk made, not generating)
byte game_start_place_ready(
    ecs* world,
    entity terrain,
    float3 position,
    byte dbg_log)
{
    float terrain_scale = zox_getv(terrain, BlockScale);
    const ChunkLinks* chunks = zox_get(terrain, ChunkLinks);
    byte depth = terrain_depth;
    int3 chunk_position = real_position_to_chunk_position(position, powers_of_two[depth], terrain_scale);
    if (chunk_position.y < -render_distance_y) {
        zox_log("Load Position Y out of Bounds [%i] of [%i]", chunk_position.y, render_distance_y);
        chunk_position.y = render_distance_y - 1;
    }
    if (chunk_position.y > render_distance_y) {
        zox_log("Load Position Y out of Bounds [%i] of [%i]", chunk_position.y, render_distance_y);
        chunk_position.y = render_distance_y - 1;
    }
    const entity chunk = int3_hashmap_get(chunks->value, chunk_position);
    // Still loading
    if (!zox_valid(chunk)) {
        zox_player_spawn_blocked = "load: save position chunk missing";
        if (dbg_log) {
            zox_log("   - Chunk Invalid at [%ix%ix%i]", chunk_position.x, chunk_position.y, chunk_position.z);
        }
        return 0;
    }
    if (zox_has(chunk, Generating)) {
        zox_player_spawn_blocked = "load: save position chunk generating";
        if (dbg_log) {
            zox_log("   - Chunk is Generating at [%ix%ix%i]", chunk_position.x, chunk_position.y, chunk_position.z);
        }
        return 0;
    }
    return 1;
}

// a new character (a new game, a respawn): at its player's bed (HomePosition) once its chunk is in, else on the ground
//  by the camera
entity game_start_player_new(
    ecs *world,
    entity player,
    entity realm,
    entity terrain,
    float3* spawned_position,
    byte dbg_log)
{
    TerrainPlace placer;
    if (zox_has(player, HomePosition)) {
        placer.position = zox_getv(player, HomePosition);
        if (!game_start_place_ready(world, terrain, placer.position, dbg_log)) {
            return 0;
        }
    } else {
        const float3 camera_position = zox_getv(zox_get_link(world, player, CameraLink), Position3D);
        const int3 camera_block = real_position_to_block_position(camera_position, zox_getv(terrain, BlockScale));
        if (!find_position_in_terrain(world, terrain, camera_block, &placer)) {
            return 0;
        }
    }
    // a player in a room has its own seed (networking/peers), others' bodies are made from it too
    lint character_seed = zox_has(player, Seed) ? zox_getv(player, Seed) : seed_rand(zox_getv(realm, Seed));
    // named from its seed (a loaded character keeps its seed, so its name)
    char name[64];
    generate_name(character_seed, name);
    *spawned_position = placer.position;
    entity e = spawn_character3_player(
        world,
        prefab_character3_player,
        player,
        realm,
        terrain,
        character_seed,
        placer.position,
        quaternion_identity,
        name);
    return e;
}

// an older realm's character (player.dat): a new one spawns at its saved place, then binds a journal
entity game_start_player_load(
    ecs *world,
    entity player,
    entity realm,
    entity terrain,
    float3* spawned_position,
    byte dbg_log)
{
    lint realm_seed = zox_getv(realm, Seed);
    lint character_seed = seed_rand(realm_seed);
    TerrainPlace placer;
    placer.chunk = 0;
    // load position for spawning
    load_character_player(world, realm, player, &placer.position, &placer.euler, &placer.rotation);
    if (!game_start_place_ready(world, terrain, placer.position, dbg_log)) {
        return 0;
    }
    char name[64];
    generate_name(character_seed, name);
    *spawned_position = placer.position;
    entity e = spawn_character3_player(
        world,
        prefab_character3_player,
        player,
        realm,
        terrain, character_seed,
        placer.position,
        quaternion_identity,
        name);
    return e;
}

// a character its journal restored (disabled until here): it joins its player, realm and camera once its
//  chunk is in, its runtime parts (model, links) set up as a new one's are
byte game_start_player_restored(
    ecs* world,
    entity player,
    entity character,
    entity realm,
    entity terrain,
    byte dbg_log)
{
    const float3 position = zox_getv(character, Position3D);
    if (!game_start_place_ready(world, terrain, position, dbg_log)) {
        return 0;
    }
    const lint seed = zox_getv(character, Seed);
    char name[64];
    generate_name(seed, name);
    zox_enable(character);
    attach_character3_player(
        world,
        character,
        prefab_character3_player,
        player,
        realm,
        terrain,
        seed,
        position,
        zox_getv(character, Rotation3D),
        name);
    return 1;
}

// the player's character once its land is in, 0 until then: its journal's (restored, disabled), an older realm's
//  player.dat, or a new one
static entity player_begin_character(
    ecs* world,
    entity player,
    entity realm,
    entity terrain,
    byte dbg_log)
{
    const entity restored = zox_get_link(world, player, CharacterLink);
    if (zox_valid(restored)) {
        return game_start_player_restored(world, player, restored, realm, terrain, dbg_log) ? restored : 0;
    }
    const byte respawning = zox_has(player, Respawning);
    const FolderPath* path = zox_get(realm, FolderPath);
    char name[32];
    entity character;
    float3 position;
    // a respawn is never the old save's again
    if (!respawning && has_save_game_file(path->value, get_player_save_file(player, name, sizeof(name)))) {
        // it restores its own bed
        if (zox_has(player, HomePosition)) {
            zox_remove(player, HomePosition);
        }
        character = game_start_player_load(world, player, realm, terrain, &position, dbg_log);
    } else {
        character = game_start_player_new(world, player, realm, terrain, &position, dbg_log);
    }
    if (!character) {
        return 0;
    }
    zox_link(world, player, CharacterLink, character);
    zox_add(character, CharacterJournalBind);    // its journal starts
    if (respawning) {
        zox_remove(player, Respawning);
        spawn_arrow3D(world, position, float3_up, 0.2f, 6, 8);
    }
    // NOTE: Removed spawn arrow from first spawn position
    /*spawn_arrow3D(
        world,
        spawn_position,
        (float3) { 0, 1, 0}, 0.2f, 6, 30);
    // particles up the arrow, as long as it lives: to see them on a new device at a glance (their size, their
    //  colour, see through), a colour each
    const color arrow_colors[4] = { { 255, 60, 60, 255 }, { 60, 255, 60, 255 }, { 60, 120, 255, 255 }, { 255, 255, 255, 255 } };
    for (byte j = 0; j < 4; j++) {
        const float3 at = float3_add(spawn_position, (float3) { 0, 0.25f + j * 0.25f, 0 });
        const entity emitter = spawn_particle3D_emitter_at(world, at, 30, (float3) { 0.15f, 0.05f, 0.15f }, arrow_colors[j]);
        zox_set(emitter, DestroyInTime, { 30 });
    }*/
    if (dbg_log) {
        zox_log("[%s] Player Character Spawned at [%fx%fx%f]", zox_getn(player), position.x, position.y, position.z);
    }
    return character;
}

// NOTE: Player Spawns Player Character
// TODO: Remove terrain load checks out this, and just change player from game when terrain is loaded
void player_begin_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(PlayerState);
    zox_sys_out(PlayerStateDirty);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(PlayerState, state);
        zox_sys_o(PlayerStateDirty, dirty);
        // Now Spawning Character
        if (state->value != zox_player_state_starting) {
            continue;
        }
        entity game = zox_get_parent(world, e);
        entity realm = zox_get_link(world, game, RealmLink);
#ifdef zox_safety_checks
        if (!zox_valid(realm)) {
            zox_loge("Player has Invalid Realm");
            continue;
        }
#endif
        entity terrain = zox_get_child_by_id(
            world,
            realm,
            zox_id(Terrain));
#ifdef zox_safety_checks
        if (!zox_valid(terrain)) {
            zox_loge("Player has Invalid Terrain");
            continue;
        }
#endif
        // Wait for Terrain to load
        if (zox_has(terrain, Loading)) {
            zox_player_spawn_blocked = "terrain Loading";
            if (dbg_log) {
                zox_log("Terrain is still Loading [%s]",
                    zox_getn(terrain));
            }
            continue;   // checked each frame while starting, no dirty: that re-ran every player state observer
        }
        // a continued game's journal loads at the save phase
        if (zox_has(e, CharacterJournalLoad) || zox_has(e, CharacterJournalFailed)) {
            zox_player_spawn_blocked = "load: character journal";
            continue;
        }
        const entity old_character = zox_get_link(world, e, CharacterLink);
        const byte respawning = zox_has(e, Respawning);
        if (zox_valid(old_character) && !zox_is_disabled(old_character)) {
            zox_loge("Trying to load character twice [zox_player_state_starting]");
        } else if (!player_begin_character(world, e, realm, terrain, dbg_log)) {
            continue;
        } else {
            // a respawn's is playing already, its town's or the overworld's
            if (!respawning) {
                play_realm_music(world, realm);
            }
            const entity mouse = zox_get_child_by_id(world, e, zox_id(Mouse));
            if (mouse) {
                zox_setv(mouse, MouseLock, 1);
            }
        }
        state->value = zox_player_state_play_trigger;
        dirty->value = zox_dirty_trigger;
        zox_add(e, Dirty);
    }
    zox_sys_on_end();
} zoxd_system(player_begin_system);
