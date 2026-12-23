// tst: levels_raise, an npc above its kind's level has all of its stats raised, once (sys/levels_raise.c)
//  - a character with a level, health and damage and a stat of its own, raised by 3
//  - run: bash bsh/tst.sh levels_raise
static byte zox_tst_levels_raise_ready(ecs* world) {
    const entity e = zox_new();
    zox_add(e, Character);
    zox_setv(e, LevelsRaise, 3);
    entity stats[4];
    const entity tags[] = { zox_id(StatLevel), zox_id(StatHealth), zox_id(StatDamage), zox_id(StatBase) };
    for (byte i = 0; i < 4; i++) {
        stats[i] = zox_new();
        zox_set_parent(world, stats[i], e);
        zox_add(stats[i], Stat);
        zox_add_id(stats[i], tags[i]);
        zox_setv(stats[i], StatValue, 2);
    }
    zox_add(stats[1], StatState);
    zox_setv(stats[1], StatValueMax, 2);
    zox_run(world, zox_id(levels_raise_system));
    zox_run(world, zox_id(levels_raise_system));
    const float health = 2 + 3 * health_level_increase;
    zox_tst_check(zox_getv(stats[0], StatValue) == 5, "its level is [%.1f], not 5", zox_getv(stats[0], StatValue));
    zox_tst_check(zox_getv(stats[1], StatValue) == health && zox_getv(stats[1], StatValueMax) == health,
        "its health is [%.1f] of [%.1f], not [%.1f]", zox_getv(stats[1], StatValue), zox_getv(stats[1], StatValueMax), health);
    zox_tst_check(float_abs(zox_getv(stats[2], StatValue) - 2 - 3 * npc_damage_level_increase) < 0.001f, "its damage is [%.2f]",
        zox_getv(stats[2], StatValue));
    zox_tst_check(zox_getv(stats[3], StatValue) == 2, "a stat with no level changed to [%.1f]", zox_getv(stats[3], StatValue));
    zox_tst_check(!zox_has(e, LevelsRaise), "it is still to be raised");
    zox_delete(e);
    return 1;
}
