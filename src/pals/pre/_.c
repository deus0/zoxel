entity prefab_item_zoxball;
entity prefab_zoxball;

entity spawn_prefab_item_zoxball(ecs* world, entity prefab) {
    zox_prefab_child(prefab);
    zox_prefab_name("item_zoxball");
    zox_add(e, ItemZoxball);
    zox_setv(e, Color, zoxball_kind_color);
    zox_setv(e, ZoxballPower, 1);
    zox_setv(e, RaycastRange, block_place_range);
    zox_setv(e, RaycastType, zox_raycast_type_none);    // thrown, nothing's aimed at to place
    zox_setv(e, WarmupTime, 0);
    zox_setv(e, CooldownTime, 1);
    zox_setv(e, SwingTime, zoxball_swing);
    zox_setv(e, ItemHeldSize, zoxball_held);
    return e;
}

// a projectile that hits its own way (sys/flight.c) and a tumbling body as a dropped item's (pickups/fun/body.c), its
//  two halves its children (ins/ball.c); held still till it's thrown
entity spawn_prefab_zoxball(ecs* world, entity prefab) {
    zox_prefab_child(prefab);
    zox_prefab_name("zoxball");
    zox_add(e, Projectile);
    zox_add(e, ProjectileOwnHit);
    zox_add(e, Zoxball);
    zox_add(e, Moveable);
    zox_setv(e, Scale1, 1);
    zox_setv(e, Damage, 0);
    zox_setv(e, ClockTime, 0);
    zox_setv(e, ClockDelta, 0);
    zox_setv(e, Color, color_white);
    zox_setv(e, Bounds3D, float3_single(zoxball_radius));
    zox_setv(e, Velocity3D, float3_zero);
    zox_setv(e, Acceleration3D, float3_zero);
    zox_setv(e, Gravity3D, ((float3) { 0, -zoxball_gravity, 0 }));
    zox_setv(e, Omega3D, float3_zero);
    zox_setv(e, Alpha3D, float3_zero);
    zox_setv(e, Grounded, 0);
    zox_setv(e, Bounce, zoxball_bounce);
    zox_add(e, Frictioned);
    zox_add(e, DisableGravity);
    zox_add(e, NoClip);
    zox_setv(e, ZoxballPower, 1);
    zox_setv(e, ZoxballTime, 0);
    zox_setv(e, ZoxballFrom, float3_zero);
    zox_setv(e, ZoxballTo, float3_zero);
    zox_setv(e, ZoxballOpen, 0);
    zox_setv(e, ZoxballTilt, float2_zero);
    zox_setv(e, ZoxballGlow, 0);
    zox_setv(e, ZoxballBeats, 0);
    zox_setv(e, ZoxballHolds, 0);
    return e;
}

void zox_prefabs_pals(ecs* world) {
    prefab_item_zoxball = spawn_prefab_item_zoxball(world, prefab_item_active);
    prefab_zoxball = spawn_prefab_zoxball(world, prefab_position3_rotation);
}
