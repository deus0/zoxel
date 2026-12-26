/*
 * +------------------------------------------------------------------+
 * | Zox Module: Saves                                                |
 * |                                                                  |
 * |  Serialization - Profiles - Persistence - Slots - Save State     |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 * TODO:
 *
 *  - TransformDirty state for saving character transform
 *  - When Saving, open file when SaveDirty is active
 *      - SaveDirty -> Saving + Open File
 *      Then for each module, implement Saving + Tag
 *      For Loading, do same thing
 *          - except Loading is just triggered from the game systems
 *      For Example, when spawning Chunk is Initialized
 *          -just check if file exists
 *          - if it does, spawn and set Loading State and Filepath
 *          - Otherwise we set Generate flag
 *
 */
#include "io/_.c"
#include "pathing/_.c"
#include "com/_.c"
#include "settings/file.c"
#include "settings/sys/_.c"
#include "tst/files.c"
#include "ins/files.c"
#ifdef zox_tests
#include "tst/file_names.c"
#include "tst/binary_size.c"
#endif
#include "fun/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/roundtrip.c"
#include "tst/component.c"
#include "tst/many_dirs.c"
#include "tst/journal.c"
#include "tst/eligibility.c"
#include "tst/tree.c"
#include "tst/delta.c"
#include "tst/compact.c"
#include "tst/pipeline.c"
#include "tst/concurrent.c"
#include "tst/reopen.c"
#include "tst/stress.c"
#include "tst/structure.c"
#include "tst/multi_journal.c"
#include "tst/unload.c"
#include "tst/schema.c"
#include "tst/prefab_remove.c"
#include "tst/prefab_stress.c"
#include "tst/former_name.c"
#include "tst/identify_batch.c"
#include "tst/identify_frame.c"
#include "tst/journal_waits.c"
#endif

static void process_launch_saves(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "saves"), argv)) {
            process_arguments_saves(world, argv, 3);
        }
    }
}

void import_saves(ecs* world) {
    zox_module(saves);
    zox_launch_help("Game",
        "        --nosaves           saves go to a temp folder, real saves untouched\n");
    zox_systems_settings(world);
#ifdef zox_tests
    zox_tst_add("file_names", zox_tst_file_names_ready, zox_tst_file_names_check, 30);
    zox_tst_add("binary_size", zox_tst_binary_size_ready, zox_tst_binary_size_check, 30);
    zox_tst_add("save_journal_unload", zox_tst_save_roundtrip_ready, zox_tst_save_journal_unload_check, 30);
    zox_tst_add("save_journal_waits", zox_tst_save_roundtrip_ready, zox_tst_journal_waits_check, 10);
    zox_tst_add("save_tree_schema", zox_tst_save_roundtrip_ready, zox_tst_save_tree_schema_check, 30);
    zox_tst_add("save_prefab_removals", zox_tst_save_roundtrip_ready, zox_tst_save_prefab_removals_check, 30);
    zox_tst_add("save_identify_batch", zox_tst_save_identify_batch_ready, zox_tst_save_identify_batch_check, 30);
    zox_tst_add("save_tree_former_name", zox_tst_save_roundtrip_ready, zox_tst_save_tree_former_name_check, 30);
    zox_tst_add("save_roundtrip", zox_tst_save_roundtrip_ready, zox_tst_save_roundtrip_check, 30);
    zox_tst_add("save_journal", zox_tst_save_roundtrip_ready, zox_tst_save_journal_check, 30);
    zox_tst_add("save_eligibility", zox_tst_save_roundtrip_ready, zox_tst_save_eligibility_check, 30);
    zox_tst_add("save_tree", zox_tst_save_roundtrip_ready, zox_tst_save_tree_check, 30);
    zox_tst_add("save_tree_missing_link", zox_tst_save_roundtrip_ready, zox_tst_save_tree_missing_link_check, 30);
    zox_tst_add("save_tree_delta", zox_tst_save_roundtrip_ready, zox_tst_save_tree_delta_check, 30);
    zox_tst_add("save_tree_compact", zox_tst_save_roundtrip_ready, zox_tst_save_tree_compact_check, 30);
    zox_tst_add("save_journal_auto_compact", zox_tst_save_roundtrip_ready, zox_tst_save_journal_auto_compact_check, 30);
    zox_tst_add("save_journal_pipeline", zox_tst_save_journal_pipeline_ready, zox_tst_save_journal_pipeline_check, 30);
    zox_tst_add("save_journal_concurrent", zox_tst_save_journal_concurrent_ready, zox_tst_save_journal_concurrent_check, 30);
    zox_tst_add("save_journal_reopen", zox_tst_save_roundtrip_ready, zox_tst_save_journal_reopen_check, 30);
    zox_tst_add("save_journal_structure", zox_tst_save_roundtrip_ready, zox_tst_save_journal_structure_check, 30);
    zox_tst_add("save_journal_transfer", zox_tst_save_roundtrip_ready, zox_tst_save_journal_transfer_check, 30);
    zox_tst_add("save_journal_group", zox_tst_save_roundtrip_ready, zox_tst_save_journal_group_check, 30);
    zox_tst_add("save_journal_stress", zox_tst_save_journal_stress_ready, zox_tst_save_journal_stress_check, 180);
    zox_tst_set_stress("save_journal_stress");
    zox_tst_add("save_prefab_stress", zox_tst_save_roundtrip_ready, zox_tst_save_prefab_stress_check, 30);
    zox_tst_set_stress("save_prefab_stress");
#endif
    zox_components_saves(world);
#ifdef zox_tests
    zox_tst_save_components_register(world);
    zox_tst_many_dirs_register();
    zox_tst_save_tree_register(world);
    zox_tst_save_prefab_removals_register(world);
#endif
    zox_systems_saves(world);
#ifdef zox_tests
    zox_tsts_identify_frame(world);
#endif
    spawn_launch_arg(world, zox_lookup(world, "saves"), "--nosaves");
    zox_on_add(process_launch_saves, [none] args.ArgInvoke);
}
