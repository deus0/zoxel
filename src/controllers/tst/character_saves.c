// tst: a player's character through its journal (controllers3/game/character_journal.c), as a game's start and end do it
//  - bare: a game, a realm's folder, a player and the character's own prefab, no world or menus (the whole flow is manual,
//    tst player_game_saves)
//  - character_saves: moved, a stat changed, a stack in its inventory, a hat worn, a skill's slot and a bed: saved and
//    loaded twice (left the second time while it waits for its chunk, its bed was lost there), each as it left and
//    nothing twice; nothing changed, its journal doesn't grow
//  - character_save_fails: a journal that can't be written keeps its character, once it can it saves; given up, the
//    character goes and its journal stays as it last saved
//  - character_journal_broken: a damaged journal loads no character, ends the game and stays as it was; mended it loads
typedef struct {
    entity game, realm, player, character;
    entity hat, stone, coins;       // its realm's
    char* path;
} zox_tst_csave;
static const float3 zox_tst_csave_bed = { 3, 21, 4 };

static byte zox_tst_csave_ready(ecs* world) {
    (void) world;
    return 1;
}

// the frame's end: new members get their IDs, then the journal's load, unload and bind
static void zox_tst_csave_step(ecs* world) {
    zox_run(world, zox_id(save_identify_system));
    zox_run(world, zox_id(character_journal_system));
}

static entity zox_tst_csave_item(ecs* world, const char* name, byte stacks) {
    const entity e = zox_ins_named(world, prefab_item);
    zox_make_prefab(e);
    zox_set_persistent_name(world, e, name);
    if (stacks) {
        zox_setv(e, Quantity, 1);
    }
    return e;
}

static entity zox_tst_csave_slot(ecs* world, entity character, entity tag, byte index) {
    const entity manager = zox_get_child_by_id(world, character, tag);
    entity slots[32];
    const uint count = zox_valid(manager) ? zox_get_children(world, manager, slots, 32) : 0;
    return index < count ? slots[index] : 0;
}

// a slot manager's one item, how many slots are filled
static entity zox_tst_csave_held(ecs* world, entity character, entity tag, int* filled) {
    entity held = 0;
    *filled = 0;
    for (byte i = 0; i < 32; i++) {
        const entity slot = zox_tst_csave_slot(world, character, tag, i);
        const entity item = slot ? zox_get_link(world, slot, DataLink) : 0;
        if (zox_valid(item)) {
            held = item;
            (*filled)++;
        }
    }
    return held;
}

static entity zox_tst_csave_stat(ecs* world, entity character, int* count) {
    entity stat = 0;
    *count = 0;
    iter it = zox_children(world, character);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (zox_has(it.entities[i], Stat)) {
                stat = it.entities[i];
                (*count)++;
            }
        }
    }
    return stat;
}

static zox_tst_csave zox_tst_csave_begin(ecs* world, const char* name) {
    zox_tst_csave t = { 0 };
    t.realm = zox_new();
    char* folder = join_paths(zox_tst_dir(), name);
    create_new_directory(folder);
    set_FolderPath(world, t.realm, folder);
    free(folder);
    t.game = zox_new();
    zox_link(world, t.game, RealmLink, t.realm);
    zox_setv(t.game, GameStateTarget, zox_game_state_playing);
    t.player = zox_new();
    zox_set_parent(world, t.player, t.game);
    t.hat = zox_tst_csave_item(world, "csave_hat", 0);
    t.stone = zox_tst_csave_item(world, "csave_stone", 1);
    t.coins = zox_new();
    zox_make_prefab(t.coins);
    zox_set_persistent_name(world, t.coins, "csave_coins");
    zox_add(t.coins, Stat);
    zox_setv(t.coins, StatValue, 0);
    t.path = character_journal_path(world, t.player);
    remove(t.path);
    const entity e = zox_ins(world, prefab_character3_player);
    zox_link(world, e, PlayerLink, t.player);
    zox_link(world, t.player, CharacterLink, e);
    spawn_stat_attribute(world, e, t.coins, 1);
    zox_add(e, CharacterJournalBind);
    zox_tst_csave_step(world);
    zox_tst_check(zox_has(e, SaveJournal), "a new character has no journal");
    t.character = e;
    return t;
}

static void zox_tst_csave_end(ecs* world, zox_tst_csave* t) {
    if (zox_alive(t->character)) {
        zox_delete(t->character);
    }
    zox_delete(t->player);
    zox_delete(t->game);
    zox_delete(t->realm);
    zox_delete(t->hat);
    zox_delete(t->stone);
    zox_delete(t->coins);
    remove(t->path);
    free(t->path);
}

static void zox_tst_csave_leave(ecs* world, zox_tst_csave* t) {
    zox_add(t->character, CharacterJournalUnload);
    zox_tst_csave_step(world);
}

static void zox_tst_csave_continue(ecs* world, zox_tst_csave* t) {
    zox_add(t->player, CharacterJournalLoad);
    zox_tst_csave_step(world);
    t->character = zox_get_link(world, t->player, CharacterLink);
}

static void zox_tst_character_saves_check(ecs* world) {
    zox_tst_csave t = zox_tst_csave_begin(world, "character_saves");
    const ulong id = zox_getv(t.character, ID);
    int count = 0;
    zox_setv(zox_tst_csave_stat(world, t.character, &count), StatValue, 7);
    zox_tst_check(add_item_to_slot_manager(world, zox_get_child_by_id(world, t.character, zox_id(Inventory)),
        t.character, t.stone, 5), "couldn't put 5 stones in its inventory");
    const entity hat = spawn_user_item(world, t.character, t.hat);
    zox_add(hat, Equipped);
    zox_set_link(world, zox_tst_csave_slot(world, t.character, zox_id(Actionbar), 2), DataLink, hat);
    zox_setv(t.player, HomePosition, zox_tst_csave_bed);
    for (byte round = 1; round <= 2; round++) {
        const float3 left = { 10 * round, 5, -3 };
        const float4 turned = quaternion_from_euler((float3) { 0, round, 0 });
        zox_setv(t.character, Position3D, left);
        zox_setv(t.character, Rotation3D, turned);
        zox_tst_csave_leave(world, &t);
        zox_tst_check(!zox_alive(t.character), "round [%i]: saved, the character didn't go", round);
        zox_remove(t.player, HomePosition);
        zox_tst_csave_continue(world, &t);
        const entity e = t.character;
        zox_tst_check(zox_valid(e), "round [%i]: no character came back", round);
        if (!zox_valid(e)) {
            break;
        }
        zox_tst_check(zox_getv(e, ID) == id && zox_has(e, Loaded), "round [%i]: another character came back", round);
        zox_tst_check(zox_is_disabled(e) && zox_get_link(world, e, RealmLink) == t.realm,
            "round [%i]: it doesn't wait for its chunk with its realm", round);
        zox_tst_check(float3_equals(zox_getv(e, Position3D), left) && float4_equals(zox_getv(e, Rotation3D), turned),
            "round [%i]: it isn't where it left", round);
        zox_tst_check(zox_has(t.player, HomePosition) && float3_equals(zox_getv(t.player, HomePosition), zox_tst_csave_bed),
            "round [%i]: its bed is lost", round);
        const entity stat = zox_tst_csave_stat(world, e, &count);
        zox_tst_check(count == 1 && zox_getv(stat, StatValue) == 7, "round [%i]: [%i] stats came back, wants its one at 7",
            round, count);
        const entity stones = zox_tst_csave_held(world, e, zox_id(Inventory), &count);
        zox_tst_check(count == 1 && zox_get_prefab(world, stones) == t.stone && zox_getv(stones, Quantity) == 5,
            "round [%i]: its inventory has [%i] filled slots, wants one of 5 stones", round, count);
        const entity worn = zox_tst_csave_held(world, e, zox_id(Actionbar), &count);
        zox_tst_check(count == 1 && zox_get_prefab(world, worn) == t.hat && zox_has(worn, Equipped) &&
            zox_get_link(world, zox_tst_csave_slot(world, e, zox_id(Actionbar), 2), DataLink) == worn,
            "round [%i]: its worn hat isn't in its slot [%i]", round, count);
        // nothing changed, nothing written
        zox_tst_check(save_journal_flush_now(world, e), "round [%i]: it can't save", round);
        const long bytes = character_journal_bytes(t.path);
        zox_tst_check(bytes > 0 && save_journal_flush_now(world, e) && character_journal_bytes(t.path) == bytes,
            "round [%i]: unchanged, its journal grew", round);
    }
    zox_tst_csave_end(world, &t);
}

// its journal opened read only, as a full disk; gives back the one it had
static FILE* zox_tst_csave_full_disk(ecs* world, zox_tst_csave* t) {
    zox_tst_check(save_journal_flush_now(world, t->character), "it can't save before its disk fills");
    FileLink* file = zox_getm(t->character, FileLink);
    FILE* stream = file->value;
    fflush(stream);
    file->value = fopen(t->path, "rb");
    return stream;
}

static void zox_tst_character_save_fails_check(ecs* world) {
    zox_tst_csave t = zox_tst_csave_begin(world, "character_save_fails");
    FILE* stream = zox_tst_csave_full_disk(world, &t);
    zox_setv(t.character, Position3D, ((float3) { 9, 5, 9 }));
    zox_tst_csave_leave(world, &t);
    zox_tst_csave_step(world);      // tried again
    zox_tst_check(zox_alive(t.character) && zox_has(t.character, CharacterJournalFailed), "a failed save lost its character");
    if (zox_alive(t.character)) {
        FileLink* file = zox_getm(t.character, FileLink);
        fclose(file->value);
        file->value = stream;       // room again
        zox_tst_csave_step(world);
    }
    zox_tst_check(!zox_alive(t.character), "its disk has room again, it didn't save");
    zox_tst_csave_continue(world, &t);
    zox_tst_check(zox_valid(t.character) && zox_getv(t.character, Position3D).x == 9, "the save tried again was lost");
    if (zox_valid(t.character)) {
        // never again: given up
        stream = zox_tst_csave_full_disk(world, &t);
        const long bytes = character_journal_bytes(t.path);
        zox_setv(t.character, Position3D, ((float3) { 20, 5, 9 }));
        zox_tst_csave_leave(world, &t);
        character_journal_give_up(world, t.character);
        zox_tst_check(!zox_alive(t.character), "given up, its character stays: its realm can't go");
        zox_tst_check(character_journal_bytes(t.path) == bytes, "given up, its journal changed");
        fclose(stream);
        zox_tst_csave_continue(world, &t);
        zox_tst_check(zox_valid(t.character) && zox_getv(t.character, Position3D).x == 9, "its last good save is lost");
    }
    zox_tst_csave_end(world, &t);
}

// flips a byte of the journal's first frame, again puts it back
static void zox_tst_csave_flip(const char* path) {
    FILE* file = fopen(path, "r+b");
    if (!file) {
        zox_tst_check(0, "no journal to damage");
        return;
    }
    fseek(file, 12, SEEK_SET);
    const int value = fgetc(file);
    fseek(file, 12, SEEK_SET);
    fputc(value ^ 0xff, file);
    fclose(file);
}

static void zox_tst_character_journal_broken_check(ecs* world) {
    zox_tst_csave t = zox_tst_csave_begin(world, "character_journal_broken");
    const ulong id = zox_getv(t.character, ID);
    zox_tst_csave_leave(world, &t);
    const long bytes = character_journal_bytes(t.path);
    zox_tst_csave_flip(t.path);
    zox_tst_csave_continue(world, &t);
    zox_tst_check(!zox_valid(t.character), "a damaged journal made a character");
    zox_tst_check(zox_has(t.player, CharacterJournalFailed), "nothing says its journal is damaged");
    zox_tst_check(zox_getv(t.game, GameStateTarget) == zox_game_state_the_end, "its game goes on without a character");
    zox_tst_check(character_journal_bytes(t.path) == bytes, "the damaged journal was changed");
    zox_tst_csave_flip(t.path);
    zox_remove(t.player, CharacterJournalFailed);
    zox_tst_csave_continue(world, &t);
    zox_tst_check(zox_valid(t.character) && zox_getv(t.character, ID) == id, "mended, its character didn't come back");
    zox_tst_csave_end(world, &t);
}

static void zox_tsts_character_saves(ecs* world) {
    (void) world;
    zox_tst_add("character_saves", zox_tst_csave_ready, zox_tst_character_saves_check, 30);
    zox_tst_add("character_save_fails", zox_tst_csave_ready, zox_tst_character_save_fails_check, 30);
    zox_tst_add("character_journal_broken", zox_tst_csave_ready, zox_tst_character_journal_broken_check, 30);
}
