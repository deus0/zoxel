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

void import_imports(ecs* world) {
    zox_module(imports);
    zox_on_add(gpu_dispose_imports, [none] apps.GpuDispose);
    zox_on_add(gpu_restore_imports, [none] apps.GpuRestore);
}
