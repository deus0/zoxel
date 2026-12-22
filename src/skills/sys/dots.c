// DotsSystem - skill applies damage to a users health
void dots_system(iter* it) {
    init_delta_time();
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Damage);
    zox_sys_in(Rate);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Damage, damage);
        zox_sys_i(Rate, rate);
        entity defender = zox_get_parent(world, e);
        if (!zox_valid(defender) ||
            zox_has(defender, Dead) ||
            !damage->value) {
            continue;
        }
        // its harm a second (below 0 it heals)
        float apply_damage = damage->value * rate->value;
        entity attacker = zox_get_link(world, e, Spawner);
        if (zox_valid(attacker) &&
            !zox_has(attacker, Dead))
        {
            // Keep the existing third-attribute rule until realm effects name a boost explicitly.
            entity boost_stat = 0;
            int k = 0;
            iter it2 = zox_children(world, attacker);
            while (zox_children_next(it2)) {
                for (int j = 0; j < it2.count; j++) {
                    entity stat = it2.entities[j];
                    if (!zox_has(stat, StatAttribute)) {
                        continue;
                    }
                    k++;
                    if (k == 3) {
                        boost_stat = stat;
                        break;
                    }
                }
                if (boost_stat) {
                    zox_children_end(it2);
                    break;
                }
            }
            // Positive rates damage and negative rates heal. The attribute strengthens either effect.
            if (boost_stat) {
                apply_damage += (apply_damage < 0 ? -1 : 1) * zox_getv(boost_stat, StatValue);
            }
        }
        // the character being damaged by debuff
        entity health_stat = zox_get_child_by_id(world, defender, zox_id(StatHealth));
        if (!health_stat) {
            zox_logw("debuff target had no health");
            continue;
        }
        if (change_stat_state(world, health_stat, -delta_time * apply_damage)) {
            zox_add(health_stat, DataDirty);    // its bar and journal, a whole number at a time
        }
        // its spawner may be gone (killed, a burn outlives its shooter)
        if (zox_valid(attacker)) {
            combat_on_hit(world, defender, attacker);
        }
    }
    zox_sys_on_end();
} zoxd_system(dots_system);
