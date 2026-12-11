// tst: player_spawn_gate, the real character-spawn system waits for terrain, then spawns on one fixture ground chunk
static entity zox_tst_psg_terrain;
static entity zox_tst_psg_chunk;

static void zox_tst_player_spawn_gate_ground(ecs* world, entity realm) {
    zox_tst_blocks_add(world, realm, zox_block_material_solid, (color) { 120, 80, 48, 255 });
    const entity tilemap = zox_tst_blocks_tilemap(world, realm);
    const entity terrain = zox_tst_psg_terrain;
    zox_setv(terrain, BlockScale, 0.5f);
    zox_setv(terrain, NodeDepth, 2);
    ChunkLinks links = { .value = create_int3_hashmap(1) };
    zox_set_ptr(terrain, ChunkLinks, links);
    zox_set_link(world, realm, TerrainLink, terrain);
    zox_tst_psg_chunk = spawn_chunk3_textured(world, prefab_chunk_textured, realm, terrain, tilemap, 666,
        int3_zero, 2, 0.5f, 0, 2);
    VoxelNode* voxels = zox_getm(zox_tst_psg_chunk, VoxelNode);
    set_VoxelNode(voxels, 2, byte3_zero, 1);
    int3_hashmap_add(zox_getm(terrain, ChunkLinks)->value, int3_zero, zox_tst_psg_chunk);
}

static byte zox_tst_player_spawn_gate_ready(ecs* world) {
    static int stage;
    static entity realm;
    static entity game;
    static entity player;
    static entity camera;
    zox_tst_progress(stage);
    if (stage == 0) {
        realm = zox_tst_blocks_manager(world);
        set_FolderPath(world, realm, "");
        zox_tst_psg_terrain = zox_new();
        zox_add(zox_tst_psg_terrain, Terrain);
        zox_add(zox_tst_psg_terrain, Loading);
        zox_set_parent(world, zox_tst_psg_terrain, realm);
        game = zox_new();
        zox_set_link(world, game, RealmLink, realm);
        player = zox_new();
        zox_add(player, Player);
        zox_add(player, Player3);
        zox_set_parent(world, player, game);
        zox_setv(player, PlayerState, zox_player_state_starting);
        zox_setv(player, PlayerStateDirty, zox_dirty_end);
        zox_setv(player, DeviceMode, zox_device_mode_none);
        camera = zox_new();
        zox_setv(camera, Position3D, float3_zero);
        zox_setv(camera, Rotation3D, quaternion_identity);
        zox_set_link(world, player, CameraLink, camera);
        zox_run(world, zox_id(player_begin_system));
        zox_tst_check(!zox_valid(zox_get_link(world, player, CharacterLink)), "the player character spawned while near chunks were still loading");
        zox_tst_check(zox_getv(player, PlayerState) == zox_player_state_starting, "the player left its starting state before near chunks were visible");
        stage++;
        return 0;
    }
    if (stage == 1) {
        zox_tst_player_spawn_gate_ground(world, realm);
        zox_remove(zox_tst_psg_terrain, Loading);
        zox_run(world, zox_id(player_begin_system));
        stage++;
        return 0;
    }
    if (stage == 2) {
        const entity character = zox_get_link(world, player, CharacterLink);
        if (!zox_valid(character)) {
            zox_log("[tst] fixture spawn blocked [%s], player state [%i]", zox_player_spawn_blocked, zox_getv(player, PlayerState));
        }
        zox_tst_check(zox_valid(character), "the real spawn system didn't create a character on the fixture ground");
        zox_tst_check(zox_getv(player, PlayerState) == zox_player_state_play_trigger, "the spawned player didn't advance to play trigger");
        if (zox_valid(character)) {
            const float3 at = zox_getv(character, Position3D);
            zox_tst_check(isfinite(at.x) && isfinite(at.y) && isfinite(at.z), "the fixture spawn position isn't finite");
            const int3 block = real_position_to_block_position(at, 0.5f);
            zox_tst_check(terrain_voxel_at(world, zox_tst_psg_terrain, block) == 0, "the fixture character spawned inside its floor");
            zox_tst_check(terrain_voxel_at(world, zox_tst_psg_terrain, int3_add(block, int3_down)) > 0,
                "the fixture character has no ground under it");
        }
        zox_delete(game);
        zox_delete(camera);
        zox_delete(realm);
        return 1;
    }
    return 1;
}

static void zox_tst_player_spawn_gate_check(ecs* world) {
    (void) world;
}

void zox_tsts_player_spawn_gate(ecs* world) {
    (void) world;
    zox_tst_add("player_spawn_gate", zox_tst_player_spawn_gate_ready, zox_tst_player_spawn_gate_check, 10);
    zox_tst_set_setup("player_spawn_gate", NULL, 1);
}
