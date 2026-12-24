#include "chunk3_raycast.c"
#include "raycast_gizmo.c"

void zox_systems_vrays(ecs* world) {
    // after the hierarchy places the casters: next frame's systems read their rays through links, merges between
    zox_system(
        chunk3_raycast_system,
        zoxp_billboards,
        [in] vrays.RaycastRange,
        [out] vrays.RaycastVoxelData,
        [none] !raycasts.RaycastHanded
    );
    zox_system_1(
        raycast_gizmo_system,
        zoxp_spawn,
        [none] vrays.GizmoOwner
    );
}
