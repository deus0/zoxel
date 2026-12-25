// the bar over a character in combat (its health), red whatever the theme
static void zox_styles_stats_ui(ecs* world) {
    const entity back = spawn_element_style(world, zox_id(Healthbar), (color) { 0, 0, 0, 88 }, (color) { 22, 22, 22, 88 });
    set_style_fonts(world, back, (color) { 120, 255, 255, 255 }, (color) { 77, 122, 122, 255 });
    spawn_element_style(world, zox_id(HealthbarFront), (color) { 166, 5, 5, 195 }, (color) { 33, 33, 33, 155 });
}

void healthbar_spawner_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    float ui_scale = zox_ui_scale3 * 1.8f;
    byte font_size = 16;
    byte2 padding = (byte2) { 10, 8 };
    int2 bar_size = (int2) {
        font_size * 14 + padding.x * 2,
        font_size + padding.y * 2
    };
    const color fill = style_fill(world, zox_id(Healthbar)), outline = style_outline(world, zox_id(Healthbar));
    const color fill2 = style_fill(world, zox_id(HealthbarFront)), outline2 = style_outline(world, zox_id(HealthbarFront));
    const color font_fill = style_font(world, zox_id(Healthbar)), font_outline = style_font_outline(world, zox_id(Healthbar));
    zox_sys_begin();
    zox_sys_in(CombatState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(CombatState, combat);
        // dead, its bar fades out (on_ui_owner_died) and none comes, its fight's state still running out
        if (zox_has(e, Dead)) {
            continue;
        }
        // remove old
        if (combat->value == zox_combat_leaving) {
            // destroy healthbar here
            entity healthbar = zox_get_link(world, e, HealthbarLink);
            // find_array_element_with_tag(elementLinks, Healthbar, healthbar)
            if (zox_valid(healthbar)) {
                // remove_from_ElementLinks(elementLinks, healthbar);
                zox_delete(healthbar);
            } else {
                zox_logw("[%s] had no healthbar in combat",
                    zox_get_name(e));
            }
            continue;
        }
        // when entering, spawn healthbar
        if (combat->value != zox_combat_enter_battle) {
            continue;
        }
        entity health = zox_get_child_by_id(
            world,
            e,
            zox_id(StatHealth));
        if (!zox_valid(health)) {
            continue;
        }
        float3 spawn_position = float3_zero;
        entity3 spawns = spawn_bar3(
            world,
            spawn_position,
            ui_scale,
            bar_size,
            font_size,
            fill,
            outline,
            fill2,
            outline2,
            font_fill,
            font_outline,
            e,
            overhead_health);
        entity healthbar = spawns.x;
        entity bar = spawns.y;
        entity text = spawns.z;
        // Healthbar
        zox_add(healthbar, Healthbar);
        zox_link(world, e, HealthbarLink, healthbar);
        // Statbar
        zox_add(bar, Statbar);
        zox_link(world, bar, StatLink, health);
        // Text
        zox_add(text, StatsLabel);
        zox_link(world, text, StatLink, health);
    }
    zox_sys_on_end();
} zoxd_system(healthbar_spawner_system);
