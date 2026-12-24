// tst: player_game_saves, a character played, left to the main menu and continued keeps itself (its journal)
//  - continue the newest of load_games' saves (none has a character: a new one binds player.journal)
//  - moved 10 blocks, its currency stat set to 7, its bed (HomePosition) set, 5 of a realm item in its inventory, then the game ends, back to the main menu, continued again
//  - the same character comes back (its persistent ID): its place, its currency, its bed, the same stats (none
//    twice), its inventory's stack and its actionbar's skill (their slots link them)
//  - the gear it wears (hat, shirt, shorts, shoes) worn again; its second leave adds a spare hat (one with stats) marked
//    worn, its bonus counted (a bigger body's journal): restored, it's taken off, its stats as without it
//  - its first save fails: kept, it saves when it can
//  - left and continued twice, checked each time: the second catches what piles up on a load (stats, gear twice)
//  - then, its regenerating stats filled, standing still: its journal writes nothing more (an unchanged state), without
//    npcs about only
//  - without its journal a new character spawns where the first did, its currency 0, another ID
//  - run: bash bsh/tst.sh player_game_saves (player_game_saves_npcs: npcs about)
int zox_tst_pgs_stage = 0;
ulong zox_tst_pgs_id = 0;
float3 zox_tst_pgs_left = { 0 };
float3 zox_tst_pgs_restored = { 0 };   // where it came back as it's enabled (an npc may push it later)
int zox_tst_pgs_stats = 0;
double zox_tst_pgs_time = 0;
entity zox_tst_pgs_character = 0;
const float3 zox_tst_pgs_home = { 3, 21, 4 };
entity zox_tst_pgs_item = 0;       // the realm item given
int zox_tst_pgs_inventory = 0, zox_tst_pgs_quantity = 0, zox_tst_pgs_actionbar = 0;     // as it left
int zox_tst_pgs_worn = 0;
float zox_tst_pgs_maxes = 0;

// its stats summed, a regenerating one's max, an attribute's value: gear and attribute bonuses counted once
static inline float zox_tst_pgs_max_sum(ecs* world, entity character) {
    float sum = 0;
    iter it = zox_children(world, character);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity stat = it.entities[i];
            if (zox_has(stat, Stat) && zox_has(stat, StatValueMax)) {
                sum += zox_getv(stat, StatValueMax);
            } else if (zox_has(stat, Stat) && zox_has(stat, StatValue)) {
                sum += zox_getv(stat, StatValue);
            }
        }
    }
    return sum;
}

// a realm's gear with stats of its own (a top hat's strength): its bonus shows when it's worn twice
static inline entity zox_tst_pgs_gear_with_stats(ecs* world, entity realm) {
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity item = it.entities[i];
            if (zox_has(item, Item) && zox_has(item, SlotType) && zox_get_child_by_id(world, item, zox_id(Stat))) {
                zox_children_end(it);
                return item;
            }
        }
    }
    return 0;
}

// a realm's first stackable item
static inline entity zox_tst_pgs_realm_item(ecs* world, entity realm) {
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (zox_has(it.entities[i], Item) && zox_has(it.entities[i], Quantity)) {
                const entity found = it.entities[i];
                zox_children_end(it);
                return found;
            }
        }
    }
    return 0;
}

// a slot manager's filled slots, and the quantity of its stack of a base item
// the gear a character wears: its body's equip slots holding an item
static inline int zox_tst_pgs_worn_count(ecs* world, entity character) {
    const entity body = zox_get_child_by_id(world, character, zox_id(Body));
    if (!zox_valid(body)) {
        return 0;
    }
    entity_array_d* slots = get_equip_slots_in_children(world, body, zox_id(EquipSlot));
    int worn = 0;
    for (size_t i = 0; i < slots->size; i++) {
        worn += zox_valid(zox_get_link(world, slots->data[i], DataLink));
    }
    dispose_entity_array_d(slots);
    return worn;
}

// its items marked worn (Equipped, saved): each in a gear slot, none left over
static inline int zox_tst_pgs_equipped(ecs* world, entity character) {
    int equipped = 0;
    iter it = zox_children(world, character);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            equipped += zox_has(it.entities[i], Equipped);
        }
    }
    return equipped;
}

static inline int zox_tst_pgs_slots(ecs* world, entity character, entity tag, entity base, int* quantity) {
    const entity manager = zox_get_child_by_id(world, character, tag);
    entity slots[64];
    const uint count = zox_valid(manager) ? zox_get_children(world, manager, slots, 64) : 0;
    int filled = 0;
    *quantity = 0;
    for (uint i = 0; i < count; i++) {
        const entity data = zox_get_link(world, slots[i], DataLink);
        if (!zox_valid(data)) {
            continue;
        }
        filled++;
        if (base && ecs_has_pair(world, data, EcsIsA, base) && zox_has(data, Quantity)) {
            *quantity += zox_getv(data, Quantity);
        }
    }
    return filled;
}

long zox_tst_pgs_idle_bytes = 0;
float3 zox_tst_pgs_still;
int zox_tst_pgs_idle_quantities = 0;

// all its items' counts (a pickup changes them)
static inline int zox_tst_pgs_quantity_sum(ecs* world, entity character) {
    int sum = 0;
    iter it = zox_children(world, character);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (zox_has(it.entities[i], Quantity)) {
                sum += zox_getv(it.entities[i], Quantity);
            }
        }
    }
    return sum;
}
float4 zox_tst_pgs_still_rotation;
static float4 zox_tst_pgs_idle_saved_place;
static byte zox_tst_pgs_npcs = 0;     // npcs about: they hit it and push it, so no standing still (a hit is saved)
ulong zox_tst_pgs_first_id = 0;
int zox_tst_pgs_cycle = 0;
byte zox_tst_pgs_failed_kept = 0;
FILE* zox_tst_pgs_stream = NULL;
int zox_tst_pgs_cycles = 2;    // left and continued, each checked (the first's save fails, the second wears a spare hat)

void zox_tst_player_game_saves_check(ecs* world);

// a realm's item definitions keep their names between sessions: none named with its handle (zox_set_unique_name),
//  or a saved inventory naming it misses it next time
static inline void zox_tst_pgs_realm_names(ecs* world, entity realm) {
    int checked = 0;
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (!zox_has(e, Item)) {
                continue;
            }
            char handle[24];
            snprintf(handle, sizeof(handle), "%lu", (ulong) e);
            const char* name = ecs_get_name(world, e);
            checked++;
            zox_tst_check(name && !strstr(name, handle), "realm item [%s] is named with its handle, a save misses it",
                name ? name : "unnamed");
        }
    }
    zox_tst_check(checked > 0, "the realm has no items to check names of");
}

// the first player's journal size
static inline long zox_tst_pgs_journal_bytes(ecs* world) {
    char* path = character_journal_path(world, zox_players[0]);
    const long bytes = character_journal_bytes(path);
    free(path);
    return bytes;
}

// its regenerating stats (with a max) set to their max: they stop changing
static inline void zox_tst_pgs_fill_stats(ecs* world, entity character) {
    iter it = zox_children(world, character);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity stat = it.entities[i];
            if (zox_has(stat, Stat) && zox_has(stat, StatValueMax)) {
                zox_setv(stat, StatValue, zox_getv(stat, StatValueMax));
            }
        }
    }
}

// a character's stats (its children with a Stat), and its first currency one
static inline int zox_tst_pgs_count_stats(ecs* world, entity character, entity* currency) {
    int count = 0;
    *currency = 0;
    iter it = zox_children(world, character);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity child = it.entities[i];
            if (!zox_has(child, Stat)) {
                continue;
            }
            count++;
            if (!*currency && zox_has(child, StatCurrency)) {
                *currency = child;
            }
        }
    }
    return count;
}

static inline ulong zox_tst_pgs_get_id(ecs* world, entity e) {
    const ID* id = zox_get(e, ID);
    return id ? id->value : 0;
}

// load_games' saves, no npcs: a monster pushing or killing it mid check isn't what it tests
void zox_tst_player_game_saves_setup() {
    zox_tst_load_games_setup();
    disable_npcs = 1;
}

// player_save_lost: its first save never recovers (its disk gone): after its give up time the realm goes, the
//  player's told, its journal as it last saved (its bytes unchanged), the menu reached
byte zox_tst_pgs_lost = 0, zox_tst_pgs_lost_told = 0;
long zox_tst_pgs_lost_bytes = 0;

void zox_tst_player_save_lost_setup() {
    zox_tst_player_game_saves_setup();
    zox_tst_pgs_lost = 1;
    character_journal_give_up_time = 3;
}

// player_game_saves_npcs: the same with the realm's npcs about (they spawn, walk, fight): its continue's the same
void zox_tst_player_game_saves_npcs_setup() {
    zox_tst_load_games_setup();
    zox_tst_pgs_npcs = 1;
}

byte zox_tst_player_game_saves_ready(ecs* world) {
    const entity player = zox_players[0];
    const entity character = zox_get_link(world, player, CharacterLink);
    // each step's a progress (the stall timer's reset): the menus, then its character back, then enabled
    zox_tst_progress(zox_tst_pgs_cycle * 1000 + zox_tst_pgs_stage * 100 + zox_tst_continue_loaded * 10 +
        zox_tst_continue_confirmed * 20 + zox_valid(character) + (zox_valid(character) && !zox_is_disabled(character)));
    switch (zox_tst_pgs_stage) {
        case 0:
            if (!zox_tst_continue_game_ready(world)) {
                return 0;
            }
            zox_tst_waiting = "the new character's journal";
            if (!zox_valid(character) || !zox_has(character, SaveJournal)) {
                return 0;
            }
            zox_tst_pgs_first_id = zox_tst_pgs_get_id(world, character);
            if (zox_valid(player_spawn_town)) {
                const int2 town = zox_getv(player_spawn_town, BlockPosition2);
                zox_log("[tst] the new player's town at [%ix%i]", town.x, town.y);  // the realm's pick: the same each run
            }
            zox_tst_pgs_stage = 6;
            return 0;
        case 6: {
            // moved, it lands
            float3 position = zox_getv(character, Position3D);
            position.x += 10;
            position.y += 2;
            zox_setv(character, Position3D, position);
            zox_setv(character, LastPosition3D, position);
            zox_tst_pgs_time = zox_current_time;
            zox_tst_pgs_stage = 1;
            return 0;
        }
        case 1: {
            zox_tst_waiting = "the character to land, its currency set";
            if (!zox_tst_pgs_npcs && zox_current_time - zox_tst_pgs_time < 2) {
                return 0;
            }
            entity currency;
            zox_tst_pgs_stats = zox_tst_pgs_count_stats(world, character, &currency);
            zox_tst_check(zox_valid(currency), "the character has no currency stat to save");
            if (zox_valid(currency)) {
                zox_getm(currency, StatValue)->value = 7;   // in place, as gameplay writes it: its DataDirty tells
                zox_add(currency, DataDirty);
            }
            zox_tst_pgs_id = zox_tst_pgs_get_id(world, character);
            zox_tst_pgs_left = zox_getv(character, Position3D);
            zox_tst_pgs_character = character;
            zox_setv(player, HomePosition, zox_tst_pgs_home);
            if (!zox_tst_pgs_cycle) {
                zox_tst_pgs_realm_names(world, local_realm);
            }
            zox_tst_pgs_item = zox_tst_pgs_realm_item(world, local_realm);
            int had = 0;
            zox_tst_pgs_slots(world, character, zox_id(Inventory), zox_tst_pgs_item, &had);    // a starting one
            zox_tst_check(add_item_to_slot_manager(world, zox_get_child_by_id(world, character, zox_id(Inventory)),
                character, zox_tst_pgs_item, 5), "couldn't put 5 [%s] in the inventory", zox_get_name(zox_tst_pgs_item));
            int unused = 0;
            zox_tst_pgs_inventory = zox_tst_pgs_slots(world, character, zox_id(Inventory), zox_tst_pgs_item,
                &zox_tst_pgs_quantity);
            zox_tst_pgs_actionbar = zox_tst_pgs_slots(world, character, zox_id(Actionbar), 0, &unused);
            zox_tst_pgs_worn = zox_tst_pgs_worn_count(world, character);
            zox_tst_pgs_maxes = zox_tst_pgs_max_sum(world, character);
            if (zox_tst_pgs_cycle == 1) {
                // a journal from a body with more gear slots: a second hat worn (one with stats), its bonus counted;
                //  the body regenerates with one hat slot, the spare's taken off, its bonus with it
                const entity gear = zox_tst_pgs_gear_with_stats(world, zox_get_link(world, character, RealmLink));
                zox_tst_check(zox_valid(gear), "the realm has no gear with stats to wear twice");
                if (zox_valid(gear)) {
                    const entity spare = spawn_user_item(world, character, gear);
                    zox_add(spare, Equipped);
                    add_source_stats(world, character, gear, 1);
                }
            }
            zox_tst_check(zox_tst_pgs_worn > 0, "it wears nothing to leave with");
            zox_tst_check(zox_tst_pgs_quantity == had + 5 && zox_tst_pgs_actionbar > 0,
                "left with [%i] of the item, [%i] actionbar slots filled: wants [%i] and its punch",
                zox_tst_pgs_quantity, zox_tst_pgs_actionbar, had + 5);
            zox_log("[tst] leaving character [%lu] at [%.1fx%.1fx%.1f] with [%i] stats", zox_tst_pgs_id,
                zox_tst_pgs_left.x, zox_tst_pgs_left.y, zox_tst_pgs_left.z, zox_tst_pgs_stats);
            if (!zox_tst_pgs_cycle) {
                // the first leave's save fails: its journal's stream is read only for a while (a full disk)
                char* path = character_journal_path(world, player);
                FileLink* file = zox_getm(character, FileLink);
                zox_tst_pgs_stream = file->value;
                fflush(zox_tst_pgs_stream);
                zox_tst_pgs_lost_bytes = zox_tst_pgs_journal_bytes(world);
                file->value = fopen(path, "rb");
                free(path);
            }
            zox_tst_load_time = zox_getv(local_realm, ClockTime);     // the continue checks the realm's clock again
            zox_setv(local_game, GameStateTarget, zox_game_state_the_end);
            zox_tst_pgs_stage = 2;
            return 0;
        }
        case 2:
            zox_tst_waiting = "the main menu, the character saved and gone";
            if (zox_alive(zox_tst_pgs_character) && zox_has(zox_tst_pgs_character, CharacterJournalFailed) &&
                !zox_tst_pgs_failed_kept)
            {
                // its save failed and it's kept: it can save now, the player's told
                zox_tst_pgs_failed_kept = 1;
                zox_tst_pgs_time = zox_current_time;
                zox_tst_check(zox_valid(zox_get_child_by_id(world, zox_get_link(world, player, CanvasLink),
                    zox_id(Toast))), "the player wasn't told its character didn't save (a toast)");
            }
            if (zox_tst_pgs_lost && zox_tst_pgs_failed_kept == 1) {
                // it never recovers: given up, its realm goes, the player's told (a toast as it's let go)
                if (!zox_alive(zox_tst_pgs_character) && !zox_tst_pgs_lost_told) {
                    zox_tst_pgs_lost_told = 1 + zox_valid(zox_get_child_by_id(world,
                        zox_get_link(world, player, CanvasLink), zox_id(Toast)));
                }
                if (zox_alive(zox_tst_pgs_character) || zox_getv(player, PlayerState) != zox_player_state_main_menu) {
                    zox_tst_waiting = "its save given up, the main menu";
                    return 0;
                }
                if (zox_tst_pgs_stream) {
                    fclose(zox_tst_pgs_stream);
                    zox_tst_pgs_stream = NULL;
                }
                return 1;
            }
            if (zox_tst_pgs_failed_kept == 1 && zox_current_time - zox_tst_pgs_time >= 1) {
                // a second of retries, its realm waiting: the fault clears
                zox_tst_check(zox_alive(zox_tst_pgs_character), "its failed save wasn't kept while retrying");
                zox_tst_pgs_failed_kept = 2;
                FileLink* file = zox_getm(zox_tst_pgs_character, FileLink);
                fclose(file->value);
                file->value = zox_tst_pgs_stream;      // the disk has room again
            }
            if (zox_getv(player, PlayerState) != zox_player_state_main_menu || zox_alive(zox_tst_pgs_character)) {
                return 0;
            }
            if (!zox_tst_pgs_cycle) {
                zox_tst_check(zox_tst_pgs_failed_kept, "its failed save wasn't kept to try again");
            }
            // continue again, through the menus
            zox_tst_load_stage = 0;
            zox_tst_continue_loaded = 0;
            zox_tst_continue_confirmed = 0;
            zox_tst_pgs_stage = 3;
            return 0;
        case 3:
            zox_tst_waiting = "the continued character";
            if (!zox_tst_continue_game_ready(world) || !zox_valid(character) || zox_is_disabled(character)) {
                return 0;   // a restored character waits disabled for its chunk
            }
            zox_tst_pgs_restored = zox_getv(character, Position3D);
            zox_tst_pgs_fill_stats(world, character);
            zox_tst_pgs_time = zox_current_time;
            zox_tst_pgs_stage = 4;
            return 0;
        case 4:
            zox_tst_waiting = "its body made, it settled for 2 seconds (landed, turned, a few mm of jitter), its filled stats saved";
            {
                const float3 position = zox_getv(character, Position3D);
                const float4 rotation = zox_getv(character, Rotation3D);
                const float3 moved = float3_sub(position, zox_tst_pgs_still);
                if (zox_getv(character, GenerateCharacter) || (!zox_tst_pgs_npcs && (float3_dot(moved, moved) > 0.03f * 0.03f ||
                    fabsf(quaternion_to_euler_y2(rotation) - quaternion_to_euler_y2(zox_tst_pgs_still_rotation)) > 0.01f)))
                {
                    zox_tst_pgs_still = position;
                    zox_tst_pgs_still_rotation = rotation;
                    zox_tst_pgs_time = zox_current_time;
                    return 0;
                }
                if (zox_current_time - zox_tst_pgs_time < 2) {
                    return 0;
                }
                // fields queued before it stood still, not yet written: they'd land in the idle window
                const entity root = save_tree_owner(world, character);
                const SaveJournal* journal = root ? zox_get(root, SaveJournal) : NULL;
                const save_journal_state* state = journal ? journal->value : NULL;
                if (!zox_tst_pgs_npcs && state && state->count) {
                    return 0;
                }
            }
            zox_tst_pgs_idle_bytes = zox_tst_pgs_journal_bytes(world);
            zox_tst_pgs_idle_quantities = zox_tst_pgs_quantity_sum(world, character);
            zox_tst_pgs_idle_saved_place = zox_getv(character, SavedPlace);
            zox_tst_pgs_time = zox_current_time;
            zox_tst_pgs_stage = 5;
            save_journal_trace = 1;     // what it writes standing still, logged: a grown journal names its cause
            return 0;
        case 5:
            zox_tst_waiting = "it standing still for 3 seconds";
            if (!zox_tst_pgs_npcs && zox_current_time - zox_tst_pgs_time < 3) {
                return 0;
            }
            save_journal_trace = 0;
            if (!zox_tst_pgs_npcs) {
                // The save system compares to its last reported pose. Even a small slide during
                // this window can cross that threshold and legitimately queue a transform.
                const float3 moved = float3_sub(zox_getv(character, Position3D), zox_tst_pgs_still);
                if (float3_dot(moved, moved) > 0.03f * 0.03f || fabsf(quaternion_to_euler_y2(zox_getv(character,
                    Rotation3D)) - quaternion_to_euler_y2(zox_tst_pgs_still_rotation)) > 0.01f ||
                    !float4_equals(zox_getv(character, SavedPlace), zox_tst_pgs_idle_saved_place) ||
                    zox_tst_pgs_quantity_sum(world, character) != zox_tst_pgs_idle_quantities)
                {
                    zox_log("[tst] it moved or changed while idle, measured again");
                    zox_tst_pgs_still = zox_getv(character, Position3D);
                    zox_tst_pgs_still_rotation = zox_getv(character, Rotation3D);
                    zox_tst_pgs_time = zox_current_time;
                    zox_tst_pgs_stage = 4;
                    return 0;
                }
            }
            if (++zox_tst_pgs_cycle >= zox_tst_pgs_cycles) {
                return 1;
            }
            zox_tst_player_game_saves_check(world);   // each continue, then again
            zox_tst_pgs_stage = 6;
            return 0;
    }
    return 1;
}

void zox_tst_player_game_saves_check(ecs* world) {
    if (zox_tst_pgs_lost) {
        const long bytes = zox_tst_pgs_journal_bytes(world);
        zox_tst_check(zox_tst_pgs_failed_kept, "its save didn't fail");
        zox_tst_check(!zox_alive(zox_tst_pgs_character), "its save never gave up: its realm can't go");
        zox_tst_check(bytes == zox_tst_pgs_lost_bytes, "its journal is [%li] bytes, it last saved [%li]", bytes,
            zox_tst_pgs_lost_bytes);
        zox_tst_check(zox_tst_pgs_lost_told == 2, "the player wasn't told its save was given up (a toast)");
        return;
    }
    const entity character = zox_get_link(world, zox_players[0], CharacterLink);
    zox_tst_check(zox_valid(character), "no continued character");
    if (!zox_valid(character)) {
        return;
    }
    const ulong id = zox_tst_pgs_get_id(world, character);
    zox_tst_check(id && id == zox_tst_pgs_id && id == zox_tst_pgs_first_id,
        "continue [%i]: the character is [%lu], it left as [%lu], first [%lu]", zox_tst_pgs_cycle, id,
        zox_tst_pgs_id, zox_tst_pgs_first_id);
    zox_tst_check(zox_has(character, Loaded), "the continued character wasn't loaded from its journal");
    zox_tst_check(zox_has(character, SaveJournal), "the continued character isn't saving");
    const float3 at = zox_tst_pgs_restored;
    const float dx = at.x - zox_tst_pgs_left.x, dz = at.z - zox_tst_pgs_left.z;
    zox_tst_check(sqrtf(dx * dx + dz * dz) < 1, "continued at [%.1fx%.1f], left at [%.1fx%.1f]",
        at.x, at.z, zox_tst_pgs_left.x, zox_tst_pgs_left.z);
    const entity player = zox_players[0];
    zox_tst_pgs_item = zox_tst_pgs_realm_item(world, local_realm);    // the continued realm's (same path)
    int quantity = 0;
    const int inventory = zox_tst_pgs_slots(world, character, zox_id(Inventory), zox_tst_pgs_item, &quantity);
    zox_tst_check(inventory == zox_tst_pgs_inventory && quantity == zox_tst_pgs_quantity,
        "its inventory has [%i] filled slots, [%i] of [%s]: it left with [%i], [%i]", inventory, quantity,
        zox_get_name(zox_tst_pgs_item), zox_tst_pgs_inventory, zox_tst_pgs_quantity);
    int unused = 0;
    const int actionbar = zox_tst_pgs_slots(world, character, zox_id(Actionbar), 0, &unused);
    const float maxes = zox_tst_pgs_max_sum(world, character);
    zox_tst_check(maxes == zox_tst_pgs_maxes, "its stats (maxes, attributes) sum to [%.1f], it left with [%.1f] (a spare's bonus kept?)", maxes,
        zox_tst_pgs_maxes);
    const int worn = zox_tst_pgs_worn_count(world, character);
    zox_tst_check(worn == zox_tst_pgs_worn, "it wears [%i] pieces of gear, it left wearing [%i]", worn, zox_tst_pgs_worn);
    const int equipped = zox_tst_pgs_equipped(world, character);
    zox_tst_check(equipped == worn, "[%i] items marked worn, [%i] in its gear slots (a spare without a slot kept on)",
        equipped, worn);
    zox_tst_check(actionbar == zox_tst_pgs_actionbar, "its actionbar has [%i] filled slots, it left with [%i]",
        actionbar, zox_tst_pgs_actionbar);
    zox_tst_check(zox_has(player, HomePosition) && float3_equals(zox_getv(player, HomePosition), zox_tst_pgs_home),
        "the continued player's bed isn't the one it left with");
    entity currency;
    const int stats = zox_tst_pgs_count_stats(world, character, &currency);
    zox_tst_check(stats == zox_tst_pgs_stats, "[%i] stats continued, it left with [%i]", stats, zox_tst_pgs_stats);
    const float value = zox_valid(currency) ? zox_getv(currency, StatValue) : -1;
    zox_tst_check(value == 7, "its currency is [%.1f], it left with 7", value);
    const long idle = zox_tst_pgs_journal_bytes(world);
    zox_log("[tst] [metric] journal [%ld] bytes, [%ld] written in 3 idle seconds", idle, idle - zox_tst_pgs_idle_bytes);
    zox_tst_check(zox_tst_pgs_npcs || idle == zox_tst_pgs_idle_bytes, "standing still, its journal grew [%ld] bytes",
        idle - zox_tst_pgs_idle_bytes);
}
