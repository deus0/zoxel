// the placement gizmo, a block item's preview: over the box it would place (a bed's, a door's turned to the holder's
//  facing), only where placing would go in (item_place_fits: item_place's aim and rules); hidden elsewhere
//  - after raycast_gizmo_system, which spawns it on a terrain hit

// a sized block's box from its base cell, turned to direction: its centre's offset from the base cell's centre and
//  its half size, in blocks
void placement_box(int3 size, byte direction, float3* centre_offset, float3* extents) {
    const int3 a = block_direction_offset(direction, (int3) { 0, 0, 0 });
    const int3 b = block_direction_offset(direction, (int3) { size.x - 1, size.y - 1, size.z - 1 });
    const float3 low = { int_min(a.x, b.x), int_min(a.y, b.y), int_min(a.z, b.z) };
    const float3 high = { int_max(a.x, b.x), int_max(a.y, b.y), int_max(a.z, b.z) };
    *centre_offset = float3_scale(float3_add(low, high), 0.5f);
    *extents = float3_scale(float3_add(float3_sub(high, low), float3_single(1)), 0.5f);
}

static inline void placement_gizmo_set(ecs* world, entity gizmo, float3 centre, float3 extents) {
    if (!float3_equals(zox_getv(gizmo, Position3D), centre)) {
        zox_setv(gizmo, Position3D, centre);
    }
    if (!float3_equals(zox_getv(gizmo, Bounds3D), extents)) {
        zox_setv(gizmo, Bounds3D, extents);
    }
}

void placement_gizmo_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ActiveAction);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ActiveAction, action);
        const entity gizmo = zox_get_link(world, e, Gizmo);
        const RaycastType* rtype = zox_get(raycaster_of(world, e), RaycastType);
        if (!zox_valid(gizmo) || !zox_has(gizmo, Bounds3D) || !rtype || rtype->value != zox_raycast_type_place) {
            continue;
        }
        BlockPlace place;
        if (!item_place_fits(world, action->value, e, &place)) {
            placement_gizmo_set(world, gizmo, raycast_gizmo_hidden, zox_getv(gizmo, Bounds3D));
            continue;
        }
        // its box, turned about its base cell as placing turns it
        const float scale = zox_getv(place.terrain, BlockScale);
        float3 offset, half;
        placement_box(place.size, place.direction, &offset, &half);
        const float3 cell = float3_add(int3_to_float3(place.base), float3_single(0.5f));
        placement_gizmo_set(world, gizmo, float3_scale(float3_add(cell, offset), scale), float3_scale(half, scale));
    }
    zox_sys_on_end();
} zoxd_system(placement_gizmo_system);
