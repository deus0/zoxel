// tst: npc_home, an npc wandering far from home heads back towards it (wander_system)
//  - bare npcs, no bodies: one past its leash (its home 30 along x), one inside it (its home 5 along x), both heading the
//    other way (-x)
//  - walking there over land is manual, tst npc_leash
//  - the far one's target is on the line home, the close one's still ahead of it: it wanders on
static entity zox_tst_leashed, zox_tst_unleashed;

static entity zox_tst_home_npc(ecs* world, float home) {
    const entity e = zox_new();
    zox_add(e, Npc);
    zox_setv(e, Behaviour, zox_behaviour_wander);
    zox_setv(e, Position3D, float3_zero);
    zox_setv(e, TargetPosition, ((float3) { -5, 0, 0 }));
    zox_setv(e, HomePosition, ((float3) { home, 0, 0 }));
    zox_setv(e, ClockDelta, 1 / 60.0);
    return e;
}

static byte zox_tst_npc_home_ready(ecs* world) {
    if (!zox_tst_leashed) {
        zox_tst_leashed = zox_tst_home_npc(world, 30);
        zox_tst_unleashed = zox_tst_home_npc(world, 5);
        return 0;
    }
    return 1;
}

static void zox_tst_npc_home_check(ecs* world) {
    const float3 home = zox_getv(zox_tst_leashed, TargetPosition);
    zox_tst_check(home.x > 1 && fabsf(home.z) < 0.01f, "past its leash its target is [%.2f %.2f], not towards home", home.x, home.z);
    const float3 on = zox_getv(zox_tst_unleashed, TargetPosition);
    zox_tst_check(on.x < -1, "inside its leash its target is [%.2f %.2f], it turned home", on.x, on.z);
}
