entity prefab_skill_portal;
entity prefab_portal_ball;

entity spawn_prefab_skill_portal(ecs* world, entity prefab) {
    zox_prefab_child(prefab);
    zox_prefab_name("skill_portal");
    zox_add(e, PortalCast);
    zox_setv(e, PortalSlot, 0);
    zox_setv(e, SkillCost, 0);
    return e;
}

// flies straight, so it lands where it's aimed
entity spawn_prefab_portal_ball(ecs* world, entity prefab) {
    zox_prefab_child(prefab);
    zox_prefab_name("portal_ball");
    zox_add(e, PortalBall);
    zox_add(e, ProjectileOwnHit);
    zox_setv(e, PortalSlot, 0);
    zox_setv(e, Gravity3D, float3_zero);
    return e;
}

void zox_prefabs_portal_skills(ecs* world) {
    prefab_skill_portal = spawn_prefab_skill_portal(world, prefab_skill);
    prefab_portal_ball = spawn_prefab_portal_ball(world, prefab_projectile);
}
