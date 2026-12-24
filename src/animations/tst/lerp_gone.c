// tst: lerp_gone, an entity drawn to another (lerp_to_entity, a pickup to its picker) stays where it is once that's gone
//  - half way there while it lives; its picker deleted (a game ended mid pickup) it crashed reading its place
static void zox_tst_lerp_gone_check(ecs* world) {
    const double start = 100;
    const entity target = zox_new(), e = zox_new();
    zox_setv(target, Position3D, ((float3) { 4, 0, 0 }));
    zox_setv(e, Position3D, float3_zero);
    lerp_to_entity(world, e, target, 0, 2);
    zox_setv(e, AnimationStart, start);
    zox_tst_animation_run_at(world, zox_id(lerp_to_entity_system), start + 1);
    const float reached = zox_getv(e, Position3D).x;
    zox_tst_check(fabsf(reached - 2) < 0.001f, "half way in time it's at [%.3f], not 2", reached);
    zox_delete(target);
    zox_tst_animation_run_at(world, zox_id(lerp_to_entity_system), start + 1.5);
    zox_tst_check(zox_getv(e, Position3D).x == reached, "its target gone, it moved to [%.3f]", zox_getv(e, Position3D).x);
}
