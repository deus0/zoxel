
byte is_log_shaders = 0;
#define directory_shaders "shaders"
int files_count_shaders = 0;
// NOTE: For some reason it  breaks on lower precision than high
byte shader_precision = 2;
entity *files_shaders;
string_hashmap *files_hashmap_shaders;
zox_tag(ShaderFile);
zoxc_int(ShaderUboLimit);
zoxc_fixed_string(ShaderVertexFile, 64);
zoxc_fixed_string(ShaderFragmentFile, 64);
zoxc_arrayd(ShaderSource, char);
#include "set/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "ins/files.c"
#include "fun/io.c"
#include "sys/load.c"
#include "sys/requests.c"

void dispose_shaders(ecs *world, void *ctx) {
    dispose_files_shaders();
}

void import_shaders(ecs* world) {
    zox_module(shaders);
    zoxd_tag(ShaderFile);
    zoxd_int(ShaderUboLimit);
    zoxd_fixed_string(ShaderVertexFile);
    zoxd_fixed_string(ShaderFragmentFile);
    zoxd_arrayd(ShaderSource);
    // zoxd_tag(Shader)
    zox_module_dispose(dispose_shaders);
    spawn_prefabs_shaders(world);
    spawn_file_types_shaders(world);
    zox_on_add(shader_file_manager_event, [none] saves.FileManager, [none] core.Initialize);
    zox_on_add(shader_file_register_event, [none] shaders.ShaderFile, [none] saves.Loaded);
    zox_system(
        shader_file_load_system,
        zoxp_files,
        [in] saves.FolderPath,
        [none] shaders.ShaderFile,
        [none] saves.Loading,
    );
    zox_system_immediate(
        shader_requests_system,
        zoxp_gpu_upload,
        [none] saves.FileManager,
        [none] saves.FilesReady,
    );
    zox_on_add(render_resource_request_event, [none] rendering.ShaderRequest);
    zox_on_add(render_resource_request_event, [none] rendering.MaterialRequest);
    zox_system(
        shaders_ready_system,
        zoxp_octree_write,
        [none] rendering.ShadersCompiled,
        [none] !rendering.ShadersReady,
    );
}
