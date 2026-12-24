// puts a portal on a surface, at a point on it, a little off it. One moved leads where it did
void portal_place(ecs* world, entity e, float3 point, float4 rotation) {
    zox_setv(e, Position3D, float3_add(point, float4_rotate_float3(rotation, (float3) { 0, 0, portal_surface_offset })));
    zox_setv(e, Rotation3D, rotation);
}

// it grows from nothing: a new one, called once it's spawned. Never past its size: it'd cut into the blocks by it
void portal_open_in(ecs* world, entity e) {
    zox_setv(e, PortalOpened, 0);
    const entity tween = zox_lerp_float_ins(e, PortalOpened, 0, 1, portal_open_time);
    zox_setv(tween, AnimationEase, zox_ease_out);
}

// it's no portal from now, nothing saves it: what's left shrinks to nothing and goes
//  - its other's left as it is: linked to the one in its place already (portals_link), a link let go of after that in the
//    same frame would undo it. Without one, portal_close
//  - it spawns (its tween): from the main thread
void portal_shrink(ecs* world, entity e) {
    zox_set_link(world, e, PortalLink, 0);
    zox_remove(e, Portal);
    zox_remove(e, Streamer);
    zox_set_parent(world, e, 0);        // one from a save has its parent this way, one just opened the other
    zox_set_parent_non_fragment(world, e, 0);
    const entity tween = zox_lerp_float_ins(e, PortalOpened, zox_getv(e, PortalOpened), 0, portal_close_time);
    zox_setv(tween, AnimationEase, zox_ease_in_out);
    zox_add(tween, AnimationDeletesTarget);
}

// shuts its other, and shrinks away
void portal_close(ecs* world, entity e) {
    portals_unlink(world, e);
    portal_shrink(world, e);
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
