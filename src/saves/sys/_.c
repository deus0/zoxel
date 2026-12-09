// Maybe a DebugSaveSystem and DebugLoadSystem just to log the actions
#include "save_begin.c"
#include "files_ready.c"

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
    );
}
