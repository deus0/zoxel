// a realm's debuffs (burn, poison): prefabs (variants of prefab_burn, prefab_poison) its children, with their own
//  Damage, Rate (a second), DamageTime (0 lasts) and Color; skills link the ones they put on who they hit (OnHitLinks:
//  shoot's burn) or touch (an aura's poison)
entity spawn_realm_debuff(ecs* world, entity realm, entity prefab, const char* name, float damage, float rate, double time, color c) {
    const entity e = zox_prefab_variant(world, prefab);
    zox_set_unique_name(e, name);
    zox_setv(e, Damage, damage);
    zox_setv(e, Rate, rate);
    zox_setv(e, DamageTime, time);
    zox_setv(e, Color, c);
    zox_set_parent(world, e, realm);
    return e;
}

// an instance of a debuff on who it's put, from a skill's user, for its DamageTime
entity spawn_debuff(ecs* world, entity prefab, entity target, entity user, entity skill) {
    zox_instance(prefab);
    zox_name("debuff");
    zox_setv(e, DestroyInTime, zox_getv(prefab, DamageTime));
    zox_set_parent(world, e, target);
    zox_link(world, e, Spawner, user);
    zox_link(world, e, Skill, skill);
    return e;
}

// a skill's hit puts its debuffs on who it hit; hit again, the same one starts over
void skill_on_hit(ecs* world, entity skill, entity user, entity target) {
    if (!zox_valid(skill) || !zox_valid(target) || zox_has(target, Dead) || combat_allies(world, user, target)) {
        return;
    }
    zox_each_link(world, skill, OnHitLinks, prefab) {
        entity active = 0;
        iter children = zox_children(world, target);
        while (zox_children_next(children)) {
            for (int i = 0; i < children.count; i++) {
                const entity child = children.entities[i];
                if (zox_has(child, Dot) && zox_is_instance_of(child, prefab) &&
                    zox_get_link(world, child, Skill) == skill) {
                    active = child;
                    break;
                }
            }
            if (active) {
                zox_children_end(children);
                break;
            }
        }
        if (active) {
            zox_setv(active, DestroyInTime, zox_getv(prefab, DamageTime));
        } else {
            spawn_debuff(world, prefab, target, user, skill);
        }
    }
}
