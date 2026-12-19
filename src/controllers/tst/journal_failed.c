// tst: journal_failed, a character whose journal won't load isn't replaced: the game ends back to the menu, which
//  says so, its journal untouched; once the journal reads again, Continue brings the same character back
//  - a character played, moved 10 blocks, left to the menu: its journal saved
//  - a byte of the journal's first frame flipped (a bad disk): Continue, the load fails, back at the menu, a toast,
//    no character, the journal's bytes as they were
//  - the journal mended: Continue, the same character (its persistent ID) where it left, linked to its realm
//    while it still waits for its chunk (a failed save then holds the realm)
//  - antithesis: a new character in its place (the old way) never reaches the menu, it fails
//  - run: bash bsh/tst.sh journal_failed
int zox_tst_jfail_stage = 0;
entity zox_tst_jfail_character = 0;
ulong zox_tst_jfail_id = 0;
float3 zox_tst_jfail_left = { 0 };
byte* zox_tst_jfail_good = NULL;        // the journal's bytes as it was saved
byte* zox_tst_jfail_bad = NULL;         // with one flipped
long zox_tst_jfail_size = 0;
byte zox_tst_jfail_failed = 0, zox_tst_jfail_toast = 0, zox_tst_jfail_waiting_linked = 0;
char* zox_tst_jfail_path = NULL;       // its journal, kept from the game (the menu has no realm)

static inline long zox_tst_jfail_file(const char* path, byte* data, long size, byte write) {
    FILE* file = fopen(path, write ? "wb" : "rb");
    if (!file) {
        return 0;
    }
    const long done = write ? (long) fwrite(data, 1, size, file) : (long) fread(data, 1, size, file);
    fclose(file);
    return done;
}

void zox_tst_journal_failed_setup() {
    zox_tst_load_games_setup();
    disable_npcs = 1;
}

byte zox_tst_journal_failed_ready(ecs* world) {
    const entity player = zox_players[0];
    const entity character = zox_get_link(world, player, CharacterLink);
    zox_tst_progress(zox_tst_jfail_stage);
    if (zox_tst_jfail_stage == 0) {
        if (!zox_tst_continue_game_ready(world)) {
            return 0;
        }
        zox_tst_waiting = "the new character's journal";
        if (!zox_valid(character) || !zox_has(character, SaveJournal)) {
            return 0;
        }
        const ID* id = zox_get(character, ID);
        zox_tst_jfail_id = id ? id->value : 0;
        float3 position = zox_getv(character, Position3D);
        position.x += 10;
        zox_setv(character, Position3D, position);
        zox_setv(character, LastPosition3D, position);
        zox_tst_jfail_left = position;
        zox_tst_jfail_character = character;
        zox_tst_jfail_path = character_journal_path(world, player);
        zox_tst_load_time = zox_getv(local_realm, ClockTime);     // its continues check the realm's clock again
        zox_setv(local_game, GameStateTarget, zox_game_state_the_end);
        zox_tst_jfail_stage = 1;
        return 0;
    }
    if (zox_tst_jfail_stage == 1) {
        zox_tst_waiting = "the main menu, the character saved and gone";
        if (zox_getv(player, PlayerState) != zox_player_state_main_menu || zox_alive(zox_tst_jfail_character)) {
            return 0;
        }
        const char* path = zox_tst_jfail_path;
        zox_tst_jfail_size = character_journal_bytes(path);
        zox_tst_check(zox_tst_jfail_size > 16, "the left character's journal is [%ld] bytes", zox_tst_jfail_size);
        if (zox_tst_jfail_size <= 16) {
            return 1;
        }
        zox_tst_jfail_good = malloc(zox_tst_jfail_size);
        zox_tst_jfail_bad = malloc(zox_tst_jfail_size);
        zox_tst_jfail_file(path, zox_tst_jfail_good, zox_tst_jfail_size, 0);
        memcpy(zox_tst_jfail_bad, zox_tst_jfail_good, zox_tst_jfail_size);
        zox_tst_jfail_bad[12] ^= 0xff;      // its first frame no longer checks
        zox_tst_jfail_file(path, zox_tst_jfail_bad, zox_tst_jfail_size, 1);
        zox_tst_load_stage = 0;
        zox_tst_continue_loaded = 0;
        zox_tst_continue_confirmed = 0;
        zox_tst_jfail_stage = 2;
        return 0;
    }
    if (zox_tst_jfail_stage == 2) {
        zox_tst_waiting = "the failed load, back at the menu with a toast";
        if (!zox_tst_continue_confirmed) {
            zox_tst_continue_game_ready(world);    // Continue, through the menus
            return 0;
        }
        // its load fails (CharacterJournalFailed), then back at the menu its toast
        zox_tst_jfail_failed |= zox_has(player, CharacterJournalFailed);
        const entity canvas = zox_get_link(world, player, CanvasLink);
        zox_tst_jfail_toast |= zox_tst_jfail_failed && !zox_has(player, CharacterJournalFailed) &&
            zox_valid(zox_get_child_by_id(world, canvas, zox_id(Toast)));
        if (!zox_tst_jfail_toast || zox_getv(player, PlayerState) != zox_player_state_main_menu) {
            return 0;
        }
        zox_tst_check(!zox_valid(zox_get_link(world, player, CharacterLink)), "a character took the failed one's place");
        const char* path = zox_tst_jfail_path;
        byte* now = malloc(zox_tst_jfail_size + 1);
        const long read = zox_tst_jfail_file(path, now, zox_tst_jfail_size + 1, 0);
        zox_tst_check(read == zox_tst_jfail_size && !memcmp(now, zox_tst_jfail_bad, zox_tst_jfail_size),
            "the failed journal changed: [%ld] bytes, it had [%ld]", read, zox_tst_jfail_size);
        free(now);
        zox_tst_jfail_file(path, zox_tst_jfail_good, zox_tst_jfail_size, 1);     // mended
        zox_tst_load_stage = 0;
        zox_tst_continue_loaded = 0;
        zox_tst_continue_confirmed = 0;
        zox_tst_jfail_stage = 3;
        return 0;
    }
    zox_tst_waiting = "the mended journal's character";
    // waiting for its chunk (disabled), its realm's already: quit now, a failed save still holds the realm
    if (zox_valid(character) && zox_is_disabled(character) && !zox_tst_jfail_waiting_linked) {
        zox_tst_jfail_waiting_linked = 1 + (zox_get_link(world, character, RealmLink) == local_realm);
    }
    return zox_tst_continue_game_ready(world) && zox_valid(character) && !zox_is_disabled(character);
}

void zox_tst_journal_failed_check(ecs* world) {
    free(zox_tst_jfail_good);
    free(zox_tst_jfail_bad);
    free(zox_tst_jfail_path);
    const entity character = zox_get_link(world, zox_players[0], CharacterLink);
    zox_tst_check(zox_valid(character) && zox_has(character, Loaded), "the mended journal's character didn't load");
    if (!zox_valid(character)) {
        return;
    }
    zox_tst_check(zox_tst_jfail_waiting_linked == 2, "the restored character, waiting for its chunk, had no realm [%i]",
        zox_tst_jfail_waiting_linked);
    const ID* id = zox_get(character, ID);
    zox_tst_check(id && id->value == zox_tst_jfail_id, "continued as [%lu], it left as [%lu]", id ? id->value : 0,
        zox_tst_jfail_id);
    const float3 at = zox_getv(character, Position3D);
    const float dx = at.x - zox_tst_jfail_left.x, dz = at.z - zox_tst_jfail_left.z;
    zox_tst_check(sqrtf(dx * dx + dz * dz) < 1, "continued at [%.1fx%.1f], left at [%.1fx%.1f]",
        at.x, at.z, zox_tst_jfail_left.x, zox_tst_jfail_left.z);
}
