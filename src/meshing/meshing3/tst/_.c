#include "vox_mesh_grid.c"
#include "perf_meshing.c"
#include "vox_materials.c"
#include "icon_bake.c"
#include "model_icon.c"
#include "gpu_mesh.c"
#include "gpu_vox_colors.c"
#include "mesh_unique.c"

void zox_tsts_meshing3(ecs* world) {
    zox_tsts_chunks3_mesh_unique();
    zox_tsts_chunks3_vox_mesh_grid();
    zox_tsts_chunks3_perf_meshing();
    zox_tsts_chunks3_vox_materials();
#ifndef zox_module_universe
    zox_tsts_icon_bake(world);  // a realm's items' models (models, above chunks): moves there with a one-model fixture
#endif
    zox_tsts_model_icon();
    zox_tsts_chunks3_gpu_mesh();
    zox_tsts_chunks3_gpu_vox_colors();
}
