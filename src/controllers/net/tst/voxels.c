// tst: network_voxels, block edits through a room: a host's reach its peers, a client's are applied by the host and
//  echoed, a peer joining later is sent them all
//  - a minimal playing game, one explicit chunk and a hosting player; a test client (no game of its own) joins
//  - the host places a fixed block (a player's edit, zox_voxel_origin_player): the client hears it (its NetVoxelLog)
//  - the client sends an edit beside it: the host's terrain has it (from the room, zox_voxel_origin_net), and the
//    client hears it back (the host decides)
//  - a second client joins: it's sent both (the room's log)
//  - run: bash bsh/tst.sh network_voxels
static byte zox_tst_net_voxels_stage = 0;
static entity zox_tst_net_voxels_clients[2] = { 0, 0 };
static entity zox_tst_net_voxels_player, zox_tst_net_voxels_realm, zox_tst_net_voxels_terrain;
static int3 zox_tst_net_voxels_host_block;
static int3 zox_tst_net_voxels_client_block;
static byte zox_tst_net_voxels_value = 0;

// whether a room or net player has kept an edit of this block (to this value)
static byte zox_tst_net_voxels_logged(ecs* world, entity e, int3 block, byte value) {
    const NetVoxelLog* log = zox_get(e, NetVoxelLog);
    for (int i = 0; i < log->length; i++) {
        if (int3_equals(log->value[i].block, block) && log->value[i].value == value) {
            return 1;
        }
    }
    return 0;
}

// a test client joins the host's room on its port
static void zox_tst_net_voxels_join(ecs* world, entity client, entity room) {
    const entity host = net_host_connection(world, client);
    zox_setv(host, TargetNetAddress, ((byte4) { 127, 0, 0, 1 }));
    zox_setv(host, TargetNetPort, zox_getv(room, NetPort));
    zox_setv(host, NetLastSeen, zox_net_clock());
    net_send_join(world, client, (byte4) { 127, 0, 0, 1 }, zox_getv(room, NetPort), 77);
}

byte zox_tst_network_voxels_ready(ecs* world) {
    if (zox_tst_net_voxels_stage == 0) {
        zox_tst_net_voxels_terrain = zox_tst_world_ready(world);
        if (!zox_valid(zox_tst_net_voxels_terrain)) {
            zox_tst_waiting = "the explicit test realm and terrain";
            return 0;
        }
        zox_tst_network_begin();
        zox_tst_net_voxels_realm = zox_get_parent(world, zox_tst_net_voxels_terrain);
        const entity game = zox_new();
        zox_add(game, Game);
        zox_setv(game, GameState, zox_game_state_playing);
        zox_setv(game, GameStateTarget, zox_game_state_playing);
        zox_setv(game, LastGameState, zox_game_none);
        zox_setv(game, GameStateWait, 0);
        zox_setv(game, GameStateTime, zox_current_time);
        zox_set_link(world, game, RealmLink, zox_tst_net_voxels_realm);
        zox_tst_net_voxels_player = zox_new();
        zox_set_parent(world, zox_tst_net_voxels_player, game);
        zox_set_link(world, zox_tst_net_voxels_player, GameLink, game);
        zox_add(zox_tst_net_voxels_player, NetHosting);
        zox_add(game, Dirty);
        const byte depth = zox_getv(zox_tst_net_voxels_terrain, NodeDepth);
        spawn_chunk3_parent_chunk(world, prefab_chunk_lit, zox_tst_net_voxels_terrain, int3_zero, depth);
        const BlockLinks* blocks = zox_get(zox_tst_net_voxels_realm, BlockLinks);
        zox_tst_net_voxels_value = zox_getv(blocks->value[0], BlockIndex);
        zox_tst_net_voxels_host_block = (int3) { 4, 4, 4 };
        zox_tst_net_voxels_client_block = (int3) { 5, 4, 4 };
        zox_tst_net_voxels_stage = 1;
        return 0;
    }
    const entity player = zox_tst_net_voxels_player;
    const entity room = zox_get_link(world, player, NetLink);
    const entity realm = zox_tst_net_voxels_realm;
    const entity terrain = zox_tst_net_voxels_terrain;
    if (zox_tst_net_voxels_stage == 1) {
        zox_tst_waiting = "the host's room";
        zox_tst_progress(zox_tst_game_state(world, player));
        if (!zox_valid(room) || !zox_has(room, NetRoom)) {
            return 0;
        }
        zox_tst_net_voxels_clients[0] = spawn_net_player(world, 0, (byte4) { 0, 0, 0, 0 }, 0);
        zox_tst_net_voxels_stage = 2;
        return 0;
    }
    const entity client = zox_tst_net_voxels_clients[0];
    if (zox_tst_net_voxels_stage == 2) {
        zox_tst_waiting = "the test client's socket";
        if (zox_getv(client, SocketLink) < 0) {
            return 0;
        }
        zox_tst_net_voxels_join(world, client, room);
        zox_tst_net_voxels_stage = 3;
        return 0;
    }
    if (zox_tst_net_voxels_stage == 3) {
        zox_tst_waiting = "the test client welcomed";
        if (!zox_has(client, NetJoined)) {
            return 0;
        }
        byte3 local;
        const entity chunk = terrain_chunk_local(world, terrain, zox_tst_net_voxels_host_block, &local);
        if (!zox_valid(chunk) || !zox_has(chunk, VoxelNodeQueue)) {
            zox_tst_waiting = "the explicit chunk's edit queue";
            return 0;
        }
        VoxelNodeQueue* queue = zox_getm(chunk, VoxelNodeQueue);
        a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .position = local, .value = zox_tst_net_voxels_value,
            .origin = zox_voxel_origin_player });
        zox_tst_net_voxels_stage = 4;
        return 0;
    }
    if (zox_tst_net_voxels_stage == 4) {
        zox_tst_waiting = "the test client to hear the host's edit";
        if (!zox_tst_net_voxels_logged(world, client, zox_tst_net_voxels_host_block, zox_tst_net_voxels_value)) {
            return 0;
        }
        // its own edit, as a client sends one
        const NetVoxelEdit edit = { .block = zox_tst_net_voxels_client_block, .value = zox_tst_net_voxels_value };
        const entity host = net_host_connection(world, client);
        net_send_voxels(zox_getv(client, SocketLink), zox_getm(client, ReliableQueue), zox_getm(client, NetSequence),
            zox_getv(host, TargetNetAddress), zox_getv(host, TargetNetPort), &edit, 1);
        zox_tst_net_voxels_stage = 5;
        return 0;
    }
    if (zox_tst_net_voxels_stage == 5) {
        zox_tst_waiting = "the host to apply the client's edit and echo it";
        if (terrain_voxel_at(world, terrain, zox_tst_net_voxels_client_block) != zox_tst_net_voxels_value ||
            !zox_tst_net_voxels_logged(world, client, zox_tst_net_voxels_client_block, zox_tst_net_voxels_value))
        {
            return 0;
        }
        zox_tst_net_voxels_clients[1] = spawn_net_player(world, 0, (byte4) { 0, 0, 0, 0 }, 0);
        zox_tst_net_voxels_stage = 6;
        return 0;
    }
    const entity late = zox_tst_net_voxels_clients[1];
    if (zox_tst_net_voxels_stage == 6) {
        zox_tst_waiting = "the late client's socket";
        if (zox_getv(late, SocketLink) < 0) {
            return 0;
        }
        zox_tst_net_voxels_join(world, late, room);
        zox_tst_net_voxels_stage = 7;
        return 0;
    }
    zox_tst_waiting = "the late client to be sent the room's edits";
    return zox_tst_net_voxels_logged(world, late, zox_tst_net_voxels_host_block, zox_tst_net_voxels_value) &&
        zox_tst_net_voxels_logged(world, late, zox_tst_net_voxels_client_block, zox_tst_net_voxels_value);
}

void zox_tst_network_voxels_check(ecs* world) {
    const entity room = zox_get_link(world, zox_tst_net_voxels_player, NetLink);
    const entity terrain = zox_tst_net_voxels_terrain;
    if (!zox_valid(room) || !zox_valid(terrain)) {
        zox_tst_check(0, "the host's room or explicit terrain is missing");
        return;
    }
    zox_tst_check(terrain_voxel_at(world, terrain, zox_tst_net_voxels_host_block) == zox_tst_net_voxels_value,
        "the host's own block isn't there");
    zox_tst_check(zox_tst_net_voxels_logged(world, room, zox_tst_net_voxels_host_block, zox_tst_net_voxels_value) &&
        zox_tst_net_voxels_logged(world, room, zox_tst_net_voxels_client_block, zox_tst_net_voxels_value),
        "the room didn't keep both edits");
    zox_tst_check(zox_get(room, NetVoxelLog)->length == 2, "the room kept [%i] edits, expected two (one a block)",
        zox_get(room, NetVoxelLog)->length);
}
