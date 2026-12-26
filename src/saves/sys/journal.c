void save_journal_prepare_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) zox_add(it->entities[i], Saving);
    zox_sys_on_end();
} zoxd_system(save_journal_prepare_system);

void save_journal_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(FileLink);
    zox_sys_in(SaveJournal);
    zox_sys_budget(journal, zox_disable_process_skips ? 1000000 : 8);
    for (int i = 0; i < it->count; i++) {
        if (zox_sys_budget_spent(journal)) break;
        zox_sys_e();
        zox_sys_i(FileLink, file);
        zox_sys_i(SaveJournal, journal);
#ifdef zox_tests
        if (journal->value) journal->value->worker = zox_stage_index(world);
#endif
        // a member given to it this frame has its ID by the frame's end (sys/identify.c), a link to it can't be written before
        if (save_journal_identifying(world, e)) {
            zox_remove(e, Saving);
            continue;
        }
        zox_sys_budget_start(journal);
        const byte written = save_journal_flush(world, e, file->value, journal->value);
        zox_sys_budget_end(journal);
        if (written) {
            zox_remove(e, SaveDirty);
        }
        zox_remove(e, Saving);
    }
    zox_sys_on_end();
} zoxd_system(save_journal_system);
