// manual test: chest_taken, a chest's item taken is saved with its character (fun/open.c chest_items_owned)
//  - a saved character's slot, and an item its chest's linked there, as a click moves one: owned, it's identified, its
//    journal's written and read back with the slot linking it (without its ID every save after failed, 2026-12-25)
//  - an item never identified: the save fails while it plays, its last one is written without that link
//  - run: bash bsh/tst.sh chest_taken
static byte zox_tst_chest_taken_ready(ecs* world) {
    (void) world;
    return 1;
}

static entity zox_tst_chest_taken_child(ecs* world, entity parent, entity tag, byte identified) {
    const entity e = zox_new();
    if (tag) {
        zox_add_id(e, tag);
    }
    zox_set_parent_non_fragment(world, e, parent);
    if (identified) {
        assign_entity_id(world, e);
    }
    return e;
}

static void zox_tst_chest_taken_check(ecs* world) {
    const char* path = zox_tst_path("taken.zox");
    for (byte owned = 0; owned < 2; owned++) {
        const entity character = zox_new();
        zox_add(character, Saver);
        assign_entity_id(world, character);
        const entity slots = zox_tst_chest_taken_child(world, character, zox_id(SlotManager), 1);
        const entity slot = zox_tst_chest_taken_child(world, slots, zox_id(Slot), 1);
        const ulong slot_id = zox_getv(slot, ID);
        const entity contents = zox_new();
        const entity item = zox_tst_chest_taken_child(world, contents, 0, 0);
        zox_setv(item, Quantity, 3);
        remove(path);
        zox_tst_check(save_journal_bind(world, character, path), "couldn't start the journal");
        zox_tst_check(save_journal_flush_now(world, character), "couldn't write the character");
        zox_set_link(world, slot, DataLink, item);
        if (owned) {
            chest_items_owned(world, character, contents);
            zox_tst_check(zox_get_parent(world, item) == character, "the taken item isn't its character's");
            zox_tst_check(zox_has(item, SaveIdentify), "the taken item isn't saved");
            zox_run(world, zox_id(save_identify_system));
        }
        zox_tst_check(save_journal_flush_now(world, character) == owned, "%s", owned ? "taken, the character can't save" :
            "a link to an item without an ID was written");
        zox_tst_check(save_journal_unload(world, character), "its last save failed");
        zox_delete(contents);
        FILE* file = fopen(path, "rb");
        const entity loaded = file ? save_tree_read(world, file) : 0;
        const entity again = loaded ? resolve_entity_id(world, slot_id) : 0;
        zox_tst_check(zox_valid(again), "its slot didn't come back");
        const entity had = zox_valid(again) ? zox_get_link(world, again, DataLink) : 0;
        zox_tst_check(zox_valid(had) == owned && (!owned || zox_getv(had, Quantity) == 3), "its slot came back %s", had ? "with an item" : "empty");
        if (file) {
            fclose(file);
        }
        if (loaded) {
            zox_delete(loaded);
        }
    }
    remove(path);
}
