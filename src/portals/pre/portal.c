// a portal: placed by its spawner (never its parent's transform), it lasts until it's destroyed (DestroyInTime for less)
entity spawn_prefab_portal(ecs* world) {
    zox_prefab();
    zox_prefab_name("portal");
    zox_add(e, Portal);
    zox_add(e, DisableParentTransform);
    zox_setv(e, Position3D, float3_zero);
    zox_setv(e, Rotation3D, quaternion_identity);
    zox_setv(e, Size2, ((float2) { 1, 2 }));
    zox_setv(e, Color, color_white);
    return e;
}
