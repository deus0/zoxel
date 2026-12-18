// The player character's journal: <realm>/player.journal (players: get_player_journal_file), its save tree
//  - load (a continued game), bind (a new character) and unload (the game ends, a respawn) need a writable
//    world, so each is a tag its immediate system acts on at the save phase
//  - a journal that fails to load stays on disk: the player plays a new character, unsaved (CharacterJournalFailed)
//  - its home (a bed) is the player's (HomePosition), the character carries it in its journal

// the realm folder's journal for a player (freed by the caller), none for a realm without a folder (a joined room's)
char* character_journal_path(ecs* world, entity player) {
    const entity game = zox_get_parent(world, player);
    const entity realm = zox_get_link(world, game, RealmLink);
    if (!zox_valid(realm) || !zox_has(realm, FolderPath)) {
        return NULL;
    }
    const FolderPath* folder = zox_get(realm, FolderPath);
    if (!folder->value[0]) {
        return NULL;
    }
    char name[32];
    return join_path(folder->value, get_player_journal_file(player, name, sizeof(name)));
}

// a journal's size on disk, for its load and save logs (bytes, 0 when it's missing)
long character_journal_bytes(const char* path) {
    struct stat info;
    return path && !stat(path, &info) ? (long) info.st_size : 0;
}

// a continued game: its character comes back disabled (player_begin_system enables it once its chunk is in),
//  the camera moves to it so its terrain streams in there
void character_journal_load_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    entity players[max_players];
    const int count = zox_each_collect(world, zox_id(CharacterJournalLoad), players, max_players);
    for (int i = 0; i < count; i++) {
        const entity player = players[i];
        zox_remove(player, CharacterJournalLoad);
        char* path = character_journal_path(world, player);
        const double start = get_time_ms();
        const entity character = path ? save_journal_load(world, path) : 0;
        zox_log("[saves] the player's journal [%s] loaded in [%.2f ms], [%ld] bytes", path ? path : "none",
            get_time_ms() - start, character_journal_bytes(path));
        if (!zox_valid(character)) {
            zox_loge("the player's journal [%s] didn't load, it's kept: a new character plays unsaved",
                path ? path : "none");
            zox_add(player, CharacterJournalFailed);
            free(path);
            // its new character spawns as a new game's does, its terrain streams in there
            const entity failed_camera = zox_get_link(world, player, CameraLink);
            const entity failed_terrain = zox_get_link(world, zox_get_link(world, zox_get_parent(world, player),
                RealmLink), TerrainLink);
            if (zox_valid(failed_camera) && zox_valid(failed_terrain)) {
                game_start_camera_at(world, failed_camera, failed_terrain, (float3) { 8, 8.5f, 8 }, float3_zero,
                    quaternion_identity);
            }
            continue;
        }
        free(path);
        zox_disable(character);
        zox_link(world, player, CharacterLink, character);
        if (zox_has(character, HomePosition)) {
            zox_setv(player, HomePosition, zox_getv(character, HomePosition));
        } else if (zox_has(player, HomePosition)) {
            zox_remove(player, HomePosition);
        }
        const entity camera = zox_get_link(world, player, CameraLink);
        const entity realm = zox_get_link(world, zox_get_parent(world, player), RealmLink);
        // its realm from the start: quit before its chunk came, a failed save still holds the realm (games state)
        if (zox_valid(realm)) {
            zox_link(world, character, RealmLink, realm);
        }
        const entity terrain = zox_get_link(world, realm, TerrainLink);
        if (zox_valid(camera) && zox_valid(terrain)) {
            const float4 rotation = zox_getv(character, Rotation3D);
            const float3 euler = { 0, quaternion_to_euler_y2(rotation), 0 };
            game_start_camera_at(world, camera, terrain, zox_getv(character, Position3D), euler, rotation);
        }
    }
    zox_sys_on_end();
} zoxd_system(character_journal_load_system);

// saves and removes a character: the game ended, or a respawn replaces it (its new one takes the journal)
//  - a failed save keeps it alive (logged), its journal keeps its last good state
void character_journal_unload_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    entity characters[max_players * 2];
    const int count = zox_each_collect(world, zox_id(CharacterJournalUnload), characters, max_players * 2);
    for (int i = 0; i < count; i++) {
        const entity e = characters[i];
        const entity player = zox_get_link(world, e, PlayerLink);
        if (!zox_has(e, CharacterJournalFailed)) {      // its last state, once (a failed save retries)
            if (zox_valid(player) && zox_has(player, HomePosition)) {
                zox_setv(e, HomePosition, zox_getv(player, HomePosition));
            } else if (zox_has(e, HomePosition)) {
                zox_remove(e, HomePosition);
            }
            // physics moves it without telling: its last place is saved now
            zox_modified(e, Position3D);
            zox_modified(e, Rotation3D);
        }
        if (!zox_has(e, SaveJournal)) {
            zox_delete(e);      // unsaved: a joined room's realm, or a journal that failed to load
            continue;
        }
        const double start = get_time_ms();
        if (!save_journal_unload(world, e)) {
            // kept, it tries again each save phase (logged once)
            if (!zox_has(e, CharacterJournalFailed)) {
                zox_loge("the character [%s] failed to save, it's kept and tried again", zox_get_name(e));
                zox_add(e, CharacterJournalFailed);
            }
            continue;
        }
        zox_log("[saves] a player's character saved and unloaded in [%.2f ms]", get_time_ms() - start);
    }
    zox_sys_on_end();
} zoxd_system(character_journal_unload_system);

// a new character (a new game, an older realm's player.dat, a respawn) starts the player's journal
//  - after its persistent ID (saves/sys/identify.c, earlier in the same phase)
//  - it replaces the file: the older character was unloaded first (a respawn) or never had one
void character_journal_bind_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    entity characters[max_players * 2];
    const int count = zox_each_collect(world, zox_id(CharacterJournalBind), characters, max_players * 2);
    for (int i = 0; i < count; i++) {
        const entity e = characters[i];
        const ID* id = zox_get(e, ID);
        if (!id || !id->value) {
            continue;   // its ID comes first
        }
        zox_remove(e, CharacterJournalBind);
        const entity player = zox_get_link(world, e, PlayerLink);
        char* path = character_journal_path(world, player);
        if (!path) {
            continue;
        }
        remove(path);
        if (!save_journal_bind(world, e, path)) {
            zox_loge("the character [%s] couldn't start its journal [%s]: it plays unsaved", zox_get_name(e), path);
        }
        free(path);
    }
    zox_sys_on_end();
} zoxd_system(character_journal_bind_system);
