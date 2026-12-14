#include "load.c"

void zox_systems_zigels(ecs* world) {
    zox_system(
        font_file_load_system,
        zoxp_files,
        [in] saves.FolderPath,
        [none] glyphs.FontFile,
        [none] saves.Loading,
    );
}
