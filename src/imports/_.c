/*
 * Import Modules
 *
 *      - Vox Files from Magica Voxel
 *      - LMMS Files for Music
 *      - PNGs
 *      - WAVs
 *
*/
#include "ins/load.c"
#include "ins/shaders.c"
#include "eve/gpu.c"
#include "sys/files.c"

void import_imports(ecs* world) {
    zox_module(imports);
    zox_system_immediate(
        imports_files_ready_system,
        zoxp_gpu_upload,
        [none] saves.FileManager,
        [none] saves.FilesReady,
        [none] !rendering.ShadersCompiled,
    );
    zox_system(
        imports_shaders_ready_system,
        zoxp_octree_write,
        [none] rendering.ShadersCompiled,
        [none] !rendering.ShadersReady,
    );
    zox_on_add(gpu_dispose_imports, [none] apps.GpuDispose);
    zox_on_add(gpu_restore_imports, [none] apps.GpuRestore);
}
