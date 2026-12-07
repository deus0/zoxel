// tst: network_host_game, a hosting player's room opens as its game plays, a client's body walks in it, its pause
//  menu says so
//  - a minimal playing game, realm and host: NetHosting opens its room on a host port, in its realm, named as it
//  - a test net player finds it (discover), joins it, is sent the realm's seed and its transform reaches the room
//  - the real pause menu is spawned directly: its label says [Hosting ...] with two players
//  - two-process character spawning and body following stay in network_pair
//  - run: bash bsh/tst.sh network_host_game
static byte zox_tst_netui_host_stage = 0;
static entity zox_tst_netui_host_player = 0;
static entity zox_tst_netui_host_realm = 0;
static entity zox_tst_netui_host_room = 0;
static entity zox_tst_netui_host_client = 0;
static entity zox_tst_netui_host_canvas = 0;
static entity zox_tst_netui_host_label = 0;
static float3 zox_tst_netui_host_at;

// the pause menu's room label, 0 if none
static entity zox_tst_netui_room_label(ecs* world, entity e) {
    if (zox_has(e, NetRoomLabel)) {
        return e;
    }
    entity found = 0;
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (!found) {
                found = zox_tst_netui_room_label(world, it.entities[i]);
            }
        }
    }
    return found;
}

byte zox_tst_network_host_game_ready(ecs* world) {
    if (zox_tst_netui_host_stage == 0) {
        zox_tst_network_begin();
        zox_tst_netui_host_realm = zox_new();
        zox_add(zox_tst_netui_host_realm, Realm);
        set_FolderPath(world, zox_tst_netui_host_realm, "");
        zox_setv(zox_tst_netui_host_realm, Seed, 4321);
        zox_setv(zox_tst_netui_host_realm, ClockScale, 1);
        const entity game = zox_new();
        zox_add(game, Game);
        zox_setv(game, GameState, zox_game_state_playing);
        zox_setv(game, GameStateTarget, zox_game_state_playing);
        zox_setv(game, LastGameState, zox_game_none);
        zox_setv(game, GameStateWait, 0);
        zox_setv(game, GameStateTime, zox_current_time);
        zox_set_link(world, game, RealmLink, zox_tst_netui_host_realm);
        zox_tst_netui_host_player = zox_new();
        zox_set_parent(world, zox_tst_netui_host_player, game);
        zox_set_link(world, zox_tst_netui_host_player, GameLink, game);
        zox_add(zox_tst_netui_host_player, NetHosting);
        const entity character = zox_new();
        zox_setv(character, Position3D, ((float3) { 4, 2, 4 }));
        zox_set_link(world, zox_tst_netui_host_player, CharacterLink, character);
        zox_add(game, Dirty);
        zox_tst_netui_host_stage = 1;
        return 0;
    }
    const entity player = zox_tst_netui_host_player;
    if (zox_tst_netui_host_stage == 1) {
        zox_tst_waiting = "the hosting player's room";
        const entity link = zox_get_link(world, player, NetLink);
        if (!zox_valid(link) || !zox_has(link, NetRoom)) {
            return 0;
        }
        zox_tst_netui_host_room = link;
        zox_tst_netui_host_client = spawn_net_player(world, 0, (byte4) { 0, 0, 0, 0 }, 0);
        zox_tst_netui_host_stage = 2;
        return 0;
    }
    if (zox_tst_netui_host_stage == 2) {
        zox_tst_waiting = "the test client to find the room";
        const NetRoomsFound* found = zox_get(zox_tst_netui_host_client, NetRoomsFound);
        const uint id = zox_getv(zox_tst_netui_host_room, NetRoomId);
        for (int i = 0; i < found->length; i++) {
            if (found->value[i].id == id) {
                // as net_join_room does, for a client without a player of its own
                const entity host = net_host_connection(world, zox_tst_netui_host_client);
                zox_setv(host, TargetNetAddress, found->value[i].ip);
                zox_setv(host, TargetNetPort, found->value[i].port);
                zox_setv(host, NetLastSeen, zox_net_clock());
                net_send_join(world, zox_tst_netui_host_client, found->value[i].ip, found->value[i].port, 2024);
                zox_tst_netui_host_stage = 3;
            }
        }
        return 0;
    }
    if (zox_tst_netui_host_stage == 3) {
        zox_tst_waiting = "the test client to be welcomed";
        if (!zox_has(zox_tst_netui_host_client, NetJoined)) {
            return 0;
        }
        const entity character = zox_get_link(world, player, CharacterLink);
        zox_tst_netui_host_at = float3_add(zox_getv(character, Position3D), (float3) { 1.5f, 0, 0 });
        zox_tst_netui_host_stage = 4;
    }
    if (zox_tst_netui_host_stage == 4) {
        // its transform, every frame (unreliable, as a client's would come)
        static uint tick = 0;
        PacketWriter w = net_transform_packet(zox_getv(zox_tst_netui_host_client, NetPeerId), ++tick,
            zox_tst_netui_host_at, float4_identity);
        const entity host = net_host_connection(world, zox_tst_netui_host_client);
        net_send_packet(zox_tst_network_socket(world, zox_tst_netui_host_client), zox_getv(host, TargetNetAddress),
            zox_getv(host, TargetNetPort), &w);
        zox_tst_waiting = "the client's transform in the host's room";
        entity peers[4];
        const uint count = net_peers(world, zox_tst_netui_host_room, peers, 4);
        const entity peer = count ? peers[0] : 0;
        if (!zox_valid(peer) || float3_distance(zox_getv(peer, NetPosition), zox_tst_netui_host_at) > 0.01f) {
            return 0;
        }
        zox_tst_progress(zox_tst_netui_host_stage + 1);
        zox_tst_netui_host_canvas = zox_get_link(world, dbg_player, CanvasLink);
        if (!zox_valid(zox_tst_netui_host_canvas)) {
            return 0;
        }
        zox_players[0] = player;
        players_playing = 1;
        spawn_menu_paused(world, zox_tst_netui_host_canvas);
        zox_tst_netui_host_stage = 5;
        return 0;
    }
    zox_tst_waiting = "the pause menu's room label";
    zox_tst_netui_host_label = zox_tst_netui_room_label(world, zox_tst_netui_host_canvas);
    zox_tst_progress(zox_tst_netui_host_stage);
    return zox_tst_netui_host_label != 0;
}

void zox_tst_network_host_game_check(ecs* world) {
    const entity player = zox_tst_netui_host_player;
    const entity realm = zox_tst_netui_host_realm;
    const entity room = zox_tst_netui_host_room;
    // its realm's seed sent to the client joining (games/net, reliable)
    const entity client = zox_tst_netui_host_client;
    zox_tst_check(zox_has(client, Seed) && zox_getv(client, Seed) == zox_getv(realm, Seed),
        "the client was sent realm seed [%lld], the realm's [%lld]",
        zox_has(client, Seed) ? (long long) zox_getv(client, Seed) : 0ll, (long long) zox_getv(realm, Seed));
    zox_tst_check(zox_get_parent(world, room) == realm, "the room isn't in its realm");
    const int port = zox_getv(room, NetPort);
    zox_tst_check(port >= zox_net_host_port && port < zox_net_host_port + zox_net_host_ports, "the room is on port [%i]", port);
    zox_tst_check(zox_get(room, ZoxName)->value[0], "the room has no name");
    entity peers[4];
    const uint count = net_peers(world, room, peers, 4);
    zox_tst_check(count == 1 && float3_distance(zox_getv(peers[0], NetPosition), zox_tst_netui_host_at) <= 0.01f,
        "the room has [%u] peers, or its transform isn't beside the host", count);
    zox_tst_check(zox_tst_netui_text_starts(world, zox_tst_netui_host_label, "Hosting "), "the pause label doesn't say Hosting");
    char expected[96];
    snprintf(expected, sizeof(expected), "Hosting %s :%i [2]", zox_get(room, ZoxName)->value, port);
    zox_tst_check(zox_tst_netui_text_is(world, zox_tst_netui_host_label, expected), "the pause label isn't [%s]", expected);
}
