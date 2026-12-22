// tst: gear_stats, gear's stats on its wearer while it's equipped
//  - bare: realm strength and health (health scaled by strength), a realm hat with +3 strength (a stat child), a
//      character with strength 1 and health 10, an equip slot
//  - equipping its hat (the slot's DataLink): strength 4, health up by its bonus; taking it off: strength 1 again,
//      health back down by 6 (3 strength at 2 a point)
static entity zox_tst_gear_slot, zox_tst_gear_hat, zox_tst_gear_replacement, zox_tst_gear_strength, zox_tst_gear_health;
static float zox_tst_gear_worn[2], zox_tst_gear_swapped[2], zox_tst_gear_off[2];

static entity zox_tst_gear_realm_stat(ecs* world) {
    const entity e = zox_new();
    zox_make_prefab(e);
    zox_add(e, Stat);
    zox_setv(e, StatValue, 0);
    return e;
}

static void zox_tst_gear_spawn(ecs* world) {
    const entity strength = zox_tst_gear_realm_stat(world);
    zox_add(strength, StatAttribute);
    const entity health = zox_tst_gear_realm_stat(world);
    zox_link(world, health, StatScaleLink, strength);
    zox_setv(health, StatScaleAmount, 2);
    const entity hat = zox_ins_named(world, prefab_item);
    zox_make_prefab(hat);
    spawn_stat_attribute(world, hat, strength, 3);
    const entity character = zox_new();
    zox_tst_gear_strength = spawn_stat_attribute(world, character, strength, 1);
    zox_tst_gear_health = spawn_stat_attribute(world, character, health, 10);
    zox_tst_gear_slot = zox_new();
    zox_add(zox_tst_gear_slot, EquipSlot);
    zox_setv(zox_tst_gear_slot, SlotType, zox_slot_hat);
    zox_tst_gear_hat = spawn_user_item(world, character, hat);
    const entity replacement = zox_ins_named(world, prefab_item);
    zox_make_prefab(replacement);
    spawn_stat_attribute(world, replacement, strength, 5);
    zox_tst_gear_replacement = spawn_user_item(world, character, replacement);
}

static void zox_tst_gear_read(ecs* world, float* values) {
    values[0] = zox_getv(zox_tst_gear_strength, StatValue);
    values[1] = zox_getv(zox_tst_gear_health, StatValue);
}

static byte zox_tst_gear_stats_ready(ecs* world) {
    static int step;
    zox_tst_progress(step);
    switch (step) {
        case 0:
            zox_tst_gear_spawn(world);
            break;
        case 1:
            zox_set_link(world, zox_tst_gear_slot, DataLink, zox_tst_gear_hat);
            break;
        case 2:
            zox_tst_gear_read(world, zox_tst_gear_worn);
            zox_set_link(world, zox_tst_gear_slot, DataLink, zox_tst_gear_replacement);
            break;
        case 3:
            zox_tst_gear_read(world, zox_tst_gear_swapped);
            zox_tst_check(!zox_has(zox_tst_gear_hat, Equipped) && zox_has(zox_tst_gear_replacement, Equipped),
                "replacing the item left an incorrect Equipped tag");
            zox_set_link(world, zox_tst_gear_slot, DataLink, 0);
            break;
        case 4:
            zox_tst_gear_read(world, zox_tst_gear_off);
            return 1;
    }
    step++;
    return 0;
}

static void zox_tst_gear_stats_check(ecs* world) {
    zox_tst_check(zox_tst_gear_worn[0] == 4, "wearing a +3 strength hat, strength is [%.1f], not 4", zox_tst_gear_worn[0]);
    zox_tst_check(zox_tst_gear_off[0] == 1, "taking the hat off, strength is [%.1f], not 1", zox_tst_gear_off[0]);
    zox_tst_check(zox_tst_gear_worn[1] - zox_tst_gear_off[1] == 6,
        "the hat's strength raised health by [%.1f], not 6", zox_tst_gear_worn[1] - zox_tst_gear_off[1]);
    zox_tst_check(zox_tst_gear_swapped[0] == 6 && zox_tst_gear_swapped[1] - zox_tst_gear_off[1] == 10,
        "replacement left strength [%.1f] and health bonus [%.1f]",
        zox_tst_gear_swapped[0], zox_tst_gear_swapped[1] - zox_tst_gear_off[1]);
}

void zox_tsts_gear_stats(ecs* world) {
    zox_tst_add("gear_stats", zox_tst_gear_stats_ready, zox_tst_gear_stats_check, 10);
    zox_tst_set_setup("gear_stats", NULL, 1);
}
