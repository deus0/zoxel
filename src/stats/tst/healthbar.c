// tst: healthbar_style, a character entering combat gets a health bar in its styles' colours (healthbar_spawner_system)
//  - run: bash bsh/tst.sh healthbar_style
static entity zox_tst_hb_character = 0;

static byte zox_tst_healthbar_ready(ecs* world) {
    if (!zox_tst_hb_character) {
        const entity e = zox_tst_hb_character = zox_new();
        zox_add(e, Character);
        zox_setv(e, Position3D, float3_zero);
        zox_setv(e, Bounds3D, float3_single(0.5f));
        zox_set_link(world, e, RealmLink, zox_new());
        const entity health = zox_new();
        zox_add(health, StatHealth);
        zox_setv(health, StatValue, 5);
        zox_setv(health, StatValueMax, 10);
        zox_set_parent(world, health, e);
        zox_setv(e, CombatState, zox_combat_enter_battle);
        zox_run(world, zox_id(healthbar_spawner_system));
        zox_setv(e, CombatState, zox_combat_battle);
        return 0;
    }
    return 1;
}

static void zox_tst_healthbar_check(ecs* world) {
    const entity healthbar = zox_get_link(world, zox_tst_hb_character, HealthbarLink);
    const entity bar = zox_valid(healthbar) ? zox_get_child_by_id(world, healthbar, zox_id(Elementbar)) : 0;
    const entity front = zox_valid(bar) ? zox_get_child_by_id(world, bar, zox_id(BarFront)) : 0;
    zox_tst_check(zox_valid(bar) && zox_valid(front), "a character in combat has no health bar");
    if (!zox_valid(bar) || !zox_valid(front)) {
        return;
    }
    zox_tst_check(color_equal(zox_getv(bar, FillColor), style_fill(world, zox_id(Healthbar))), "its back isn't its style's");
    zox_tst_check(color_equal(zox_getv(front, FillColor), style_fill(world, zox_id(HealthbarFront))), "its front isn't its style's");
}
