entity prefab_raycaster;

entity spawn_prefab_raycaster(ecs* world) {
    zox_prefab();
    zox_prefab_name("raycaster");
    zox_setv(e, Position3D, float3_zero);
    zox_setv(e, Rotation3D, quaternion_identity);
    zox_setv(e, LocalPosition3D, float3_zero);
    zox_setv(e, LocalRotation3D, quaternion_identity);
    zox_set(e, RaycastVoxelData, { 0 });
    zox_setv(e, RaycastType, zox_raycast_type_select);
    zox_setv(e, RaycastRange, 1.5f);
    return e;
}
