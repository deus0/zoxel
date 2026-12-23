// An npc met somewhere dangerous is above its kind's level (LevelsRaise): its own stats, copied from its prefab's as it
//  spawned, raised by that many as its kind's are made by level (npc_stat_start), once
void levels_raise_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(LevelsRaise);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(LevelsRaise, raise);
        const float levels = raise->value;
        iter children = zox_children(world, e);
        while (zox_children_next(children)) {
            for (int j = 0; j < children.count; j++) {
                const entity stat = children.entities[j];
                if (!zox_has(stat, Stat) || !zox_has(stat, StatValue)) {
                    continue;
                }
                StatValue* value = zox_getm(stat, StatValue);
                if (zox_has(stat, StatState)) {     // health, energy, mana: still full
                    const float more = levels * (zox_has(stat, StatHealth) ? health_level_increase : energy_level_increase);
                    zox_getm(stat, StatValueMax)->value += more;
                    value->value += more;
                } else if (zox_has(stat, StatLevel)) {
                    value->value += levels;
                } else if (zox_has(stat, StatSpeed)) {
                    const float scale = zox_has(stat, StatScaleAmount) ? zox_getv(stat, StatScaleAmount) : 0;
                    value->value = float_max(value->value, float_min(npc_speed_max, value->value + npc_attribute_at(levels) * scale));
                } else if (zox_has(stat, StatIntelligence) || zox_has(stat, StatAgility)) {
                    value->value += npc_attribute_at(levels);
                } else if (zox_has(stat, StatDamage)) {
                    value->value += levels * npc_damage_level_increase;
                }
            }
        }
        zox_remove(e, LevelsRaise);
    }
    zox_sys_on_end();
} zoxd_system(levels_raise_system);
