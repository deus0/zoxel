#define directory_textures "textures"
int files_count_textures = 0;
entity *files_textures;
string_hashmap *files_hashmap_textures;

zox_tag(SaveTexture);
zox_tag(TextureFile);

#include "fun/_.c"
#include "pre/texture.c"
#include "ins/files.c"
#include "sys/save.c"
#include "fun/assets.c"
#include "sys/load.c"

void import_textures_io(ecs* world) {
    zox_module(textures_io);
    zox_module_dispose(dispose_textures_files);
    zoxd_tag(SaveTexture);
    zoxd_tag(TextureFile);
    zox_system(
        texture_file_load_system,
        zoxp_files,
        [in] saves.FolderPath,
        [none] textures_io.TextureFile,
        [none] saves.Loading,
    );
}
