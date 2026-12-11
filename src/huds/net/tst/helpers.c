// a room hosting on the first free host port, as net_host opens one, without a game: discovers find it
//  - seed: its realm's, for a room whose clients load it (games/net sends its host player's game's realm), 0 for none
//  - its name and id carry its port: tests running at once each host a room and browsing lists them all (rooms are
//    told apart by id: one id was one room, the first heard, and a test joined another test's room)
entity zox_tst_netui_spawn_room(ecs* world, const char* name, uint id, lint seed) {
    zox_tst_network_begin();
    int port = 0;
    const int sock = open_host_socket(&port);
    if (sock < 0) {
        return 0;
    }
    const entity room = spawn_net_room(world, port);
    zox_setv(room, SocketLink, sock);
    zox_setv(room, NetRoomId, id * 100000 + port);
    char named[64];
    snprintf(named, sizeof(named), "%s %i", name, port);
    set_ZoxName(world, room, named);
    if (seed) {
        // a host player of its own: its game, its realm with the seed
        const entity realm = zox_new();
        zox_setv(realm, Seed, seed);
        const entity game = zox_new();
        zox_link(world, game, RealmLink, realm);
        const entity host = zox_new();
        zox_link(world, host, GameLink, game);
        zox_link(world, room, NetLink, host);
    }
    return room;
}

// a multiplayer menu row's text, by its index
entity zox_tst_netui_row_text_in(ecs* world, entity e, int index) {
    if (zox_has(e, NetRoomRow)) {
        const entity row = zox_get_parent(world, e);
        return zox_has(row, ChildIndex) && zox_getv(row, ChildIndex) == index ? e : 0;
    }
    entity found = 0;
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (!found) {
                found = zox_tst_netui_row_text_in(world, it.entities[i], index);
            }
        }
    }
    return found;
}

// whether a text says this
byte zox_tst_netui_text_is(ecs* world, entity text, const char* expected) {
    if (!zox_valid(text) || !zox_has(text, TextData)) {
        return 0;
    }
    char* value = get_zext_text(zox_get(text, TextData));
    const byte same = value && strcmp(value, expected) == 0;
    free(value);
    return same;
}

byte zox_tst_netui_text_starts(ecs* world, entity text, const char* start) {
    if (!zox_valid(text) || !zox_has(text, TextData)) {
        return 0;
    }
    char* value = get_zext_text(zox_get(text, TextData));
    const byte same = value && strncmp(value, start, strlen(start)) == 0;
    free(value);
    return same;
}
// the multiplayer menu's row text listing a room ("Tst Room 12346 [1]": its name, its players), 0 till it's listed
entity zox_tst_netui_room_row(ecs* world, entity window, entity room, int players) {
    char text[80];
    snprintf(text, sizeof(text), "%s [%i]", zox_get(room, ZoxName)->value, players);
    for (int i = 0; zox_valid(window) && i < zox_net_menu_rows; i++) {
        const entity row = zox_tst_netui_row_text_in(world, window, i);
        if (zox_tst_netui_text_is(world, row, text)) {
            return row;
        }
    }
    return 0;
}

