#include "elementbar3.c"
#include "spawn_text.c"
#include "mesh.c"
#include "render.c"
#include "raycast.c"

void zox_systems_elements3D(ecs *world) {
    zox_render3_system(
        2,
        canvas3_render_system,
        [in] rendering.RenderDisabled,
        [none] layouts.Canvas3
    );
    zox_system(
        layout3_mesh_begin_system,
        zoxp_initialize,
        [in] layouts.LayoutSize,
        [in] rendering.MeshAlignment,
        [out] rendering.MeshVertices,
        [none] core.Initialize,
    );
    zox_system(
        layout3_mesh_update_system,
        zoxp_update,
        [in] layouts.LayoutSize,
        [in] rendering.MeshAlignment,
        [out] rendering.MeshVertices,
        [none] layouts.LayoutSizeUpdate,
        [none] !core.Initialize,
    );
    motion_billboards_register(world);
    zox_filter(
        ui3_raycast_elements,
        [in] transforms.TransformMatrix,
        [in] layouts.LayoutSize,
        [none] layouts.Canvas3
    );
    zox_system_ctx(
        ui3_raycast_system,
        zoxp_billboards,
        ui3_raycast_elements,
        [out] inputs.ZevicePointerPosition,
        [none] inputs.ZevicePointer
    );
}
