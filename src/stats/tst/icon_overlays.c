#ifndef zox_module_universe
// Status icons keep their overlays inactive when the window and its grid are shown again.
static byte zox_tst_stat_icon_overlays_ready(ecs* world) {
    static entity menu;
    static byte captured;
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    if (!menu) {
        nohud = 0;
        menu = spawn_player_menu_stats(world, dbg_player);
        return 0;
    }
    if (captured) {
        return !zox_screenshot_request[0];
    }
    const entity grid = get_window_grid(world, menu);
    if (!zox_valid(grid) || zox_getv(menu, LocalScale1) != 1) {
        return 0;
    }
    set_children_render_disabled(world, menu, 1);
    set_children_render_disabled(world, menu, 0);
    int count = 0;
    iter frames = zox_children(world, grid);
    while (zox_children_next(frames)) {
        for (int i = 0; i < frames.count; i++) {
            const entity icon = zox_get_child_by_id(world, frames.entities[i], zox_id(Icon));
            const entity overlay = zox_valid(icon) ? zox_get_child_by_id(world, icon, zox_id(IconOverlay)) : 0;
            if (zox_valid(overlay)) {
                count++;
                zox_tst_check(zox_getv(overlay, Alpha) == 0, "a stat icon showed its inactive overlay");
            }
        }
    }
    zox_tst_check(count > 0, "the Status window has no stat icons");
    zox_tst_ui_capture("stat_icons.bmp");
    captured = 1;
    return 0;
}

static void zox_tsts_stat_icon_overlays() {
    zox_tst_add("stat_icon_overlays", zox_tst_stat_icon_overlays_ready, zox_tst_ui_fixture_check, 30);
    zox_tst_set_setup("stat_icon_overlays", zox_tst_void_setup, 1);
    zox_tst_set_app("stat_icon_overlays");
}
#endif
