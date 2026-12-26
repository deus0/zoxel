// Maybe a DebugSaveSystem and DebugLoadSystem just to log the actions
#include "save_begin.c"
#include "files_ready.c"
#include "journal.c"
#include "identify.c"

void zox_systems_saves(ecs* world) {
    zox_system(
        files_ready_system,
        zoxp_files,
        [none] saves.FileManager,
        [none] !saves.FilesReady,
    );
    zox_system(
        save_begin_system,
        zoxp_update,
        [in] saves.SaveGamePath,
        [out] saves.FileLink,
        [out] saves.Saving,
        [none] saves.SaveDirty,
        [none] saves.Saver,
        [none] !saves.SaveJournal,
    );
    // writable world work at the frame's end, beside its other immediate systems (a merge there already)
    zox_system_immediate(
        save_identify_system,
        zoxp_writable,
        0
    );
    zox_disable(zox_id(save_identify_system));
    zox_observe_disabled(save_identify_asked, EcsOnAdd, [none] saves.SaveIdentify);     // a disabled one asks too
    zox_system_1(
        save_journal_prepare_system,
        zoxp_spawn,
        [none] saves.SaveJournal,
        [none] saves.SaveDirty,
        [out] !saves.Saving,
    );
    zox_system(
        save_journal_system,
        zoxp_save,
        [in] saves.FileLink,
        [in] saves.SaveJournal,
        [none] saves.Saver,
        [none] saves.SaveDirty,
        [out] saves.Saving,
    );
    zox_observe_disabled(save_journal_detail_changed, EcsOnSet, [in] saves.SaveLod, [in] saves.SaveJournal);
    zox_observe_disabled(save_journal_detail_changed, EcsOnRemove, [in] saves.SaveLod, [in] saves.SaveJournal);
    zox_observe_id_changes(world, zox_id(ID), EcsOnSet, save_journal_structure_changed);
    zox_observe_id_changes(world, zox_relationship_pattern(EcsChildOf), EcsOnAdd, save_journal_structure_changed);
    zox_observe_disabled(save_journal_parent_replaced, zox_id(ParentChanged), [none] flecs.core.Parent);
    zox_observe_disabled(save_journal_structure_changed, EcsOnRemove, [none] flecs.core.Parent);
}
