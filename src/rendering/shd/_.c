
byte is_log_shaders = 0;
#define directory_shaders "shaders"
int files_count_shaders = 0;
// NOTE: For some reason it  breaks on lower precision than high
byte shader_precision = 2;
entity *files_shaders;
string_hashmap *files_hashmap_shaders;
zox_tag(ShaderFile);
zoxc_int(ShaderUboLimit);
zoxc_arrayd(ShaderSource, char);
#include "set/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "ins/files.c"
#include "fun/io.c"
#include "sys/load.c"

void dispose_shaders(ecs *world, void *ctx) {
    dispose_files_shaders();
}

void import_shaders(ecs* world) {
    zox_module(shaders);
    zoxd_tag(ShaderFile);
    zoxd_int(ShaderUboLimit);
    zoxd_arrayd(ShaderSource);
    // zoxd_tag(Shader)
    zox_module_dispose(dispose_shaders);
    spawn_prefabs_shaders(world);
    zox_system(
        shader_file_load_system,
        zoxp_files,
        [in] saves.FolderPath,
        [none] shaders.ShaderFile,
        [none] saves.Loading,
    );
}
