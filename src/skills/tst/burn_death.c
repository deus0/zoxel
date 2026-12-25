// manual test: burn_death, a dead or gone character's uis go with it (on_ui_owner_died)
//  - burnt to death (Dot, dots_system), killed by a later hit, and deleted in its fight: each had its bar, faded out after;
//    another ui it holds (as its name label) goes too
//  - killed by its first hit: no bar comes over its body
//  - run: bash bsh/tst.sh burn_death
enum { zox_tst_bd_burnt, zox_tst_bd_hit, zox_tst_bd_gone, zox_tst_bd_once, zox_tst_bd_cases };
static const char* zox_tst_bd_names[zox_tst_bd_cases] = { "burnt", "hit", "deleted", "first hit" };
static entity zox_tst_bd_targets[zox_tst_bd_cases], zox_tst_bd_bars[zox_tst_bd_cases], zox_tst_bd_labels[zox_tst_bd_cases];
static entity zox_tst_bd_user = 0;
static int zox_tst_bd_frame = 0;
static int zox_tst_bd_bar_at[zox_tst_bd_cases], zox_tst_bd_dead_at[zox_tst_bd_cases];

byte zox_tst_burn_death_ready(ecs* world) {
    if (!zox_tst_bd_user) {
        const entity realm = zox_new();
        zox_tst_bd_user = zox_tst_combat_character(world, (float3) { 0, 0, -3 }, 10);
        for (int i = 0; i < zox_tst_bd_cases; i++) {
            const entity e = zox_tst_bd_targets[i] = zox_tst_combat_character(world, (float3) { i * 3, 0, 0 }, 10);
            zox_set_link(world, e, RealmLink, realm);
            zox_tst_bd_labels[i] = spawn_canvas3(world, prefab_canvas3, float3_zero, 1, int2_single(16));
            canvas3_follow(world, zox_tst_bd_labels[i], e, overhead_marker);
        }
        const entity burn = spawn_realm_debuff(world, realm, prefab_burn, "tst_burn", 10, 1, 8, color_white);
        spawn_debuff(world, burn, zox_tst_bd_targets[zox_tst_bd_burnt], zox_tst_bd_user, 0);
        combat_on_hit(world, zox_tst_bd_targets[zox_tst_bd_hit], zox_tst_bd_user);
        combat_on_hit(world, zox_tst_bd_targets[zox_tst_bd_gone], zox_tst_bd_user);
        combat_on_hit(world, zox_tst_bd_targets[zox_tst_bd_once], zox_tst_bd_user);
        change_stat_state(world, zox_get_child_by_id(world, zox_tst_bd_targets[zox_tst_bd_once], zox_id(StatHealth)), -100);
        return 0;
    }
    zox_tst_bd_frame++;
    zox_delta_time_override = 1 / 60.0;     // its fades' too
    zox_delta_time_override_count = 2;
    zox_tst_progress(zox_tst_bd_frame);
    for (int i = 0; i < zox_tst_bd_cases; i++) {
        const entity e = zox_tst_bd_targets[i];
        if (!zox_valid(e)) {
            continue;
        }
        const entity bar = zox_get_link(world, e, HealthbarLink);
        if (zox_valid(bar) && !zox_tst_bd_bars[i]) {
            zox_tst_bd_bars[i] = bar;
            zox_tst_bd_bar_at[i] = zox_tst_bd_frame;
        }
        if (zox_has(e, Dead) && !zox_tst_bd_dead_at[i]) {
            zox_tst_bd_dead_at[i] = zox_tst_bd_frame;
        }
    }
    if (zox_tst_bd_frame == 10) {
        // it trails its owner, not scaled or turned with it
        const entity e = zox_tst_bd_targets[zox_tst_bd_hit], label = zox_tst_bd_labels[zox_tst_bd_hit];
        const float3 over = float3_sub(zox_getv(label, Position3D), zox_getv(e, Position3D));
        zox_tst_check(zox_get_parent(world, label) == e, "its ui isn't its child");
        zox_tst_check(fabsf(over.x) < 0.1f && fabsf(over.z) < 0.1f && over.y > zox_getv(e, Bounds3D).y && zox_getv(label, Scale1) == 1,
            "its ui is at [%.2f %.2f %.2f] from it, not over its head", over.x, over.y, over.z);
    }
    if (zox_tst_bd_frame == 20) {
        change_stat_state(world, zox_get_child_by_id(world, zox_tst_bd_targets[zox_tst_bd_hit], zox_id(StatHealth)), -100);
        zox_delete(zox_tst_bd_targets[zox_tst_bd_gone]);
        zox_tst_bd_dead_at[zox_tst_bd_gone] = 20;
    }
    // a while after the last died
    for (int i = 0; i < zox_tst_bd_cases; i++) {
        if (!zox_tst_bd_dead_at[i] || zox_tst_bd_frame < zox_tst_bd_dead_at[i] + 90) {
            return 0;
        }
    }
    return 1;
}

void zox_tst_burn_death_check(ecs* world) {
    for (int i = 0; i < zox_tst_bd_cases; i++) {
        zox_log("[tst] [metric] burn_death: %s, its bar at frame [%i], dead at [%i]", zox_tst_bd_names[i], zox_tst_bd_bar_at[i],
            zox_tst_bd_dead_at[i]);
        zox_tst_check(zox_tst_bd_dead_at[i] > 0, "%s: it never died", zox_tst_bd_names[i]);
        zox_tst_check(i == zox_tst_bd_once || (zox_tst_bd_bar_at[i] && zox_tst_bd_bar_at[i] < zox_tst_bd_dead_at[i]), "%s: it had no health bar alive", zox_tst_bd_names[i]);
        zox_tst_check(!zox_valid(zox_tst_bd_bars[i]), "%s: its health bar still hangs there", zox_tst_bd_names[i]);
        zox_tst_check(!zox_valid(zox_tst_bd_labels[i]), "%s: another ui of its still hangs there", zox_tst_bd_names[i]);
    }
}
