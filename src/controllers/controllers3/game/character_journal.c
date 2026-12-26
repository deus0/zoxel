// The player character's journal: <realm>/player.journal (players: get_player_journal_file), its save tree
//  - load (a continued game), bind (a new character) and unload (the game ends, a respawn) need a writable
//    world, so each is a tag its immediate system acts on at the save phase
//  - a journal that fails to load stays on disk, untouched: the game ends back to the menu, which says so (a toast),
//    no new character takes its place; Continue tries it again (CharacterJournalFailed)
//  - a save that fails keeps the character, tried again each save phase (its realm waits for it): the player's
//    told (a toast), and told again once it saves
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

const char* character_journal_failed_text = "Your character didn't load, its journal is kept";
const char* character_journal_retry_text = "Your character didn't save, trying again";
const char* character_journal_saved_text = "Your character saved";
const char* character_journal_lost_text = "Your character couldn't save, its last save is kept";
// a save that keeps failing (a disk gone) gives up after this long: its realm can go, its journal keeps its last good
//  state, the player's told (tst player_save_lost shortens it)
double character_journal_give_up_time = 30;

// a character whose save kept failing: its unsaved changes are let go, its journal (on disk) as it last saved
void character_journal_give_up(ecs* world, entity character) {
    if (!zox_alive(character) || !zox_has(character, CharacterJournalFailed)) {
        return;     // it saved
    }
    const entity player = zox_get_link(world, character, PlayerLink);
    zox_loge("the character [%s] couldn't save in [%.0f] seconds, its last save is kept", zox_get_name(character),
        character_journal_give_up_time);
    spawn_toast(world, zox_get_link(world, player, CanvasLink), character_journal_lost_text);
    zox_delete(character);      // its file closed, unflushed: its journal's last frame its last good save
}

// back at the menu (huds/eve/end.c spawns it 2 seconds after the end), it says why
void character_journal_failed_toast(ecs* world, entity player) {
    if (!zox_valid(player) || !zox_has(player, CharacterJournalFailed)) {
        return;
    }
    zox_remove(player, CharacterJournalFailed);
    spawn_toast(world, zox_get_link(world, player, CanvasLink), character_journal_failed_text);
}

// a continued game: its character comes back disabled (player_begin_system enables it once its chunk is in),
//  the camera moves to it so its terrain streams in there
static void character_journal_load(ecs* world) {
    entity_array_d* players = zox_each_collect(world, zox_id(CharacterJournalLoad));
    for (size_t i = 0; i < players->size; i++) {
        const entity player = players->data[i];
        zox_remove(player, CharacterJournalLoad);
        char* path = character_journal_path(world, player);
        const double start = get_time_ms();
        const entity character = path ? save_journal_load(world, path) : 0;
        zox_log("[saves] the player's journal [%s] loaded in [%.2f ms], [%ld] bytes", path ? path : "none",
            get_time_ms() - start, character_journal_bytes(path));
        if (!zox_valid(character)) {
            zox_loge("the player's journal [%s] didn't load, it's kept: back to the menu", path ? path : "none");
            free(path);
            // no character spawns in its place (character_spawner_system waits on the tag), the game ends
            zox_add(player, CharacterJournalFailed);
            zox_setv(zox_get_parent(world, player), GameStateTarget, zox_game_state_the_end);
            delay_event(world, &character_journal_failed_toast, player, 2.5);
            continue;
        }
        free(path);
        zox_disable(character);
        zox_link(world, player, CharacterLink, character);
        zox_link(world, character, PlayerLink, player);     // quit before its chunk came, its unload reads its bed there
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
    dispose_entity_array_d(players);
}

// saves and removes a character: the game ended, or a respawn replaces it (its new one takes the journal)
//  - a failed save keeps it alive (logged), its journal keeps its last good state
//  - gives back whether one is to be tried again next frame
static byte character_journal_unload(ecs* world) {
    byte again = 0;
    entity_array_d* characters = zox_each_collect(world, zox_id(CharacterJournalUnload));
    for (size_t i = 0; i < characters->size; i++) {
        const entity e = characters->data[i];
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
            zox_delete(e);      // unsaved: a joined room's realm
            continue;
        }
        const double start = get_time_ms();
        const byte retried = zox_has(e, CharacterJournalFailed);     // read first: unloaded, it's gone
        if (!save_journal_unload(world, e)) {
            again = 1;
            // kept, it tries again each save phase (its realm waits for it), logged and shown once
            if (!zox_has(e, CharacterJournalFailed)) {
                zox_loge("the character [%s] failed to save, it's kept and tried again", zox_get_name(e));
                zox_add(e, CharacterJournalFailed);
                spawn_toast(world, zox_get_link(world, player, CanvasLink), character_journal_retry_text);
                delay_event(world, &character_journal_give_up, e, character_journal_give_up_time);
            }
            continue;
        }
        if (retried) {
            spawn_toast(world, zox_get_link(world, player, CanvasLink), character_journal_saved_text);
        }
        zox_log("[saves] a player's character saved and unloaded in [%.2f ms]", get_time_ms() - start);
    }
    dispose_entity_array_d(characters);
    return again;
}

// a new character (a new game, an older realm's player.dat, a respawn) starts the player's journal
//  - after its persistent ID (saves/sys/identify.c, earlier in the same phase)
//  - it replaces the file: the older character was unloaded first (a respawn) or never had one
//  - gives back whether one is to be tried again next frame
static byte character_journal_bind(ecs* world) {
    byte again = 0;
    entity_array_d* characters = zox_each_collect(world, zox_id(CharacterJournalBind));
    for (size_t i = 0; i < characters->size; i++) {
        const entity e = characters->data[i];
        const ID* id = zox_get(e, ID);
        if (!id || !id->value) {
            again = 1;      // its ID comes first
            continue;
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
    dispose_entity_array_d(characters);
    return again;
}

// the journal's three steps, one immediate system (each a merge otherwise). Off, with no merge, till one is asked for
//  (character_journal_asked), on while one is to be tried again
void character_journal_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    zox_disable(it->system);    // first: one asking as these are done has it on again
    character_journal_load(world);
    const byte unload = character_journal_unload(world);
    if (character_journal_bind(world) || unload) {
        zox_enable(it->system);
    }
    zox_sys_on_end();
} zoxd_system(character_journal_system);

static void character_journal_asked(iter* it) {
    zox_sys_world();
    zox_enable(zox_id(character_journal_system));
}
