void save_journal_prepare_system(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) zox_add(it->entities[i], Saving);
} zoxd_system(save_journal_prepare_system);

void save_journal_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(FileLink);
    zox_sys_in(SaveJournal);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(FileLink, file);
        zox_sys_i(SaveJournal, journal);
#ifdef zox_tests
        if (journal->value) journal->value->worker = zox_stage_index(world);
#endif
        if (save_journal_flush(world, e, file->value, journal->value)) {
            zox_remove(e, SaveDirty);
        }
        zox_remove(e, Saving);
    }
    zox_sys_on_end();
} zoxd_system(save_journal_system);
