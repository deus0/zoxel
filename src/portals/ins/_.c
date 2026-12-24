// puts a portal on a surface, at a point on it, a little off it. One moved leads where it did
void portal_place(ecs* world, entity e, float3 point, float4 rotation) {
    zox_setv(e, Position3D, float3_add(point, float4_rotate_float3(rotation, (float3) { 0, 0, portal_surface_offset })));
    zox_setv(e, Rotation3D, rotation);
}

// spawns a shut portal on a surface: at a point on it, out along its rotation's +z (quaternion_from_normal_up)
//  - terrain: what it stands on, gone with it; 0 for none
//  - lifetime: seconds, 0 for as long as it isn't destroyed
//  - portals_link opens it
entity spawn_portal(ecs* world, entity prefab, entity terrain, float3 point, float4 rotation, float2 size, color tint, double lifetime) {
    zox_instance(prefab);
    zox_name("portal");
    portal_place(world, e, point, rotation);
    zox_setv(e, Size2, size);
    zox_setv(e, Color, tint);
    if (terrain) {
        zox_set_parent(world, e, terrain);
        zox_link(world, e, TerrainLink, terrain);
    }
    if (lifetime > 0) {
        zox_setv(e, DestroyInTime, lifetime);
    }
    return e;
}
