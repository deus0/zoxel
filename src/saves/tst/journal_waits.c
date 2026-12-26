// tst: save_journal_waits, a journal isn't written while a member of its tree has no ID yet, and is once it has
//  - one given an item is dirty the frame before the item's ID (sys/identify.c): written then, its link to it failed
//  - run: bash bsh/tst.sh save_journal_waits
static void zox_tst_journal_waits_check(ecs* world) {
    const char* path = zox_tst_path("waits.zox");
    remove(path);
    const entity root = zox_new();
    zox_add(root, Saver);
    assign_entity_id(world, root);
    if (!save_journal_bind(world, root, path)) {
        zox_tst_check(0, "could not bind the journal");
        zox_delete(root);
        return;
    }
    const save_journal_state* state = zox_getv(root, SaveJournal);
    const entity item = zox_new();
    zox_set_parent(world, item, root);
    zox_add(item, SaveIdentify);
    zox_add(root, Saving);
    zox_run(world, zox_id(save_journal_system));
    zox_tst_check(!state->committed && !state->failed, "written with an item that has no ID, [%li] bytes", state->committed);
    zox_tst_check(zox_has(root, SaveDirty) && !zox_has(root, Saving), "it isn't tried again");
    assign_entity_id(world, item);
    zox_remove(item, SaveIdentify);
    zox_add(root, Saving);
    zox_run(world, zox_id(save_journal_system));
    zox_tst_check(state->committed > 0 && !zox_has(root, SaveDirty), "its item has an ID, it isn't written");
    zox_delete(root);
    remove(path);
}
