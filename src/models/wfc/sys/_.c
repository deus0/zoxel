#include "shape_mask.c"
#include "measure.c"
#include "worker.c"

static void zox_systems_wfc(ecs* world) {
    zox_system(
        model_wfc_system,
        zoxp_update,
        [in] models.ModelRun,
        [none] models.GenerateWfc,
        [none] ?Prefab,
    );
}
