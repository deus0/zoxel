// The pals' journals (fun/save.c), one immediate system at the save phase, after their owner's character's own
//  - a player whose character's there gets their pals back, once a game (PalsLoaded), before its chunks spawn their npcs
//  - a new one's journal begins; one put away is written as it is then (disabled, the journals' own system passes it by)
//  - which slot of the bar and of the box each is in is kept on it as it changes, and one that's nowhere put in the box
//  - one dressed for its portrait goes back in (dress.c)
//  - the game ending (PalsUnload, eve/_.c), each saved and removed; one that fails stays and is tried again, its realm
//    waits for it, till pal_save_give_up seconds have gone
#define pal_save_give_up 30.0

static void pals_journal_load(ecs* world) {
    entity_array_d* players = zox_each_collect(world, zox_id(Player));
    for (size_t i = 0; i < players->size; i++) {
        const entity player = players->data[i];
        if (zox_has(player, PalsLoaded) || zox_has(player, PalsUnload)) {
            continue;
        }
        const entity character = zox_get_link(world, player, CharacterLink);
        const entity game = zox_get_parent(world, player);
        const entity realm = zox_valid(game) ? zox_get_link(world, game, RealmLink) : 0;
        const entity terrain = zox_valid(realm) ? zox_get_link(world, realm, TerrainLink) : 0;
        if (!zox_valid(character) || !zox_valid(terrain) || zox_has(character, CharacterJournalUnload)) {
            continue;
        }
        zox_add(player, PalsLoaded);
        const uint count = pals_load(world, player, realm, terrain);
        pal_box_fill(world, player);
        if (count) {
            zox_log("[pals] [%u] back from their journals", count);
        }
    }
    dispose_entity_array_d(players);
}

static void pals_journal_begin(ecs* world) {
    entity_array_d* pals = zox_each_collect(world, zox_id(PalJournalBind));
    for (size_t i = 0; i < pals->size; i++) {
        const entity pal = pals->data[i];
        zox_remove(pal, PalJournalBind);
        if (!zox_has(pal, SaveJournal) && !pal_journal_begin(world, pal)) {
            zox_loge("the pal [%s] couldn't start its journal, it plays unsaved", zox_get_name(pal));
        }
        zox_add(pal, PalStored);
    }
    dispose_entity_array_d(pals);
}

// out since before the save: called once its owner's in the world
static void pals_journal_call(ecs* world) {
    entity_array_d* pals = zox_each_collect(world, zox_id(PalCalled));
    for (size_t i = 0; i < pals->size; i++) {
        const entity owner = zox_get_link(world, pals->data[i], PalOwner);
        const entity character = pal_owner_character(world, owner);
        if (!zox_valid(owner)) {
            zox_remove(pals->data[i], PalCalled);
        } else if (character && !zox_has(character, DisableMovement) && zox_valid(zox_get_link(world, character, ChunkLink))) {
            zox_remove(pals->data[i], PalCalled);
            pal_summon(world, owner, pals->data[i]);
        }
    }
    dispose_entity_array_d(pals);
}

// the action bar's slots and the box's, a few times a second: kept only as the game was left, a window closed lost them
#define pals_slots_frames 15
static void pals_journal_slots(ecs* world) {
    entity_array_d* players = zox_each_collect(world, zox_id(PalsLoaded));
    for (size_t i = 0; i < players->size; i++) {
        if (!zox_has(players->data[i], PalsUnload) && zox_sys_turn(players->data[i], pals_slots_frames)) {
            pals_slots_return(world, players->data[i]);
            pals_slots_keep(world, players->data[i]);
            pal_box_fill(world, players->data[i]);
        }
    }
    dispose_entity_array_d(players);
}

static void pals_journal_stored(ecs* world) {
    entity_array_d* pals = zox_each_collect(world, zox_id(PalStored));
    for (size_t i = 0; i < pals->size; i++) {
        const entity pal = pals->data[i];
        zox_remove(pal, PalStored);
        if (zox_is_disabled(pal) && zox_has(pal, SaveJournal) && !save_journal_flush_now(world, pal)) {
            zox_logw("the pal [%s] didn't save as it was put away, it's saved later", zox_get_name(pal));
        }
    }
    dispose_entity_array_d(pals);
}

// an icon for each put away or loaded, asked for till it has one: its body may be on its way still. One in the bar with
//  none at all (loaded, not out since) is dressed for it, the others when they're looked at in the window
#define pal_icon_frames 15
static void pals_journal_icons(ecs* world) {
    entity_array_d* pals = zox_each_collect(world, zox_id(PalIconWanted));
    for (size_t i = 0; i < pals->size; i++) {
        const entity pal = pals->data[i];
        if (!zox_sys_turn(pal, pal_icon_frames)) {
            continue;
        }
        if (!zox_is_linked_any(world, pal, PalOwner) || pal_icon(world, pal) || zox_has(pal, PalUndressable)) {
            zox_remove(pal, PalIconWanted);
        } else if (zox_has(pal, PalSlot) && zox_getv(pal, PalSlot)) {
            pal_dress(world, pal);
        }
    }
    dispose_entity_array_d(pals);
}

static void pals_journal_unload(ecs* world) {
    entity_array_d* players = zox_each_collect(world, zox_id(PalsUnload));
    for (size_t i = 0; i < players->size; i++) {
        const entity player = players->data[i];
        entity_array_d* pals = zox_linked_collect(world, PalOwner, player);
        const byte given_up = zox_current_time - zox_getv(player, PalsUnload) > pal_save_give_up;
        byte left = 0;
        for (size_t j = 0; j < pals->size; j++) {
            const entity pal = pals->data[j];
            // physics moves it without telling
            zox_modified(pal, Position3D);
            if (zox_has(pal, PalCalled)) {
                zox_add(pal, PalSummoned);      // it was out, it is again next time
            }
            if (!zox_has(pal, SaveJournal)) {
                zox_delete(pal);
            } else if (!save_journal_unload(world, pal)) {
                if (given_up) {
                    zox_loge("the pal [%s] couldn't save, its last save is kept", zox_get_name(pal));
                    zox_delete(pal);
                } else {
                    left = 1;
                }
            }
        }
        dispose_entity_array_d(pals);
        if (!left) {
            const entity box = pal_box(world, player);
            if (box) {
                zox_delete(box);
            }
            zox_remove(player, PalsUnload);
            zox_remove(player, PalsLoaded);
        }
    }
    dispose_entity_array_d(players);
}

void pals_journal_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    pals_journal_unload(world);
    pals_journal_load(world);
    pals_journal_begin(world);
    pals_dress_end(world);
    pals_journal_call(world);
    pals_journal_slots(world);
    pals_journal_stored(world);
    pals_journal_icons(world);
    zox_sys_on_end();
} zoxd_system(pals_journal_system);
