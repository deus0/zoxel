// tst: ui_scale_slider, the UI Scale slider let go: the options menu opens again at its scale, not before
//  - run: bash bsh/tst.sh ui_scale_slider
static entity zox_tst_scale_slider(ecs* world, entity menu) {
    const entity view = zox_get_link(world, menu, ScrollviewLink);
    const entity list = zox_valid(view) ? zox_get_link(world, view, ListUILink) : 0;
    entity rows[64];
    const uint count = zox_valid(list) ? zox_get_children(world, list, rows, 64) : 0;
    for (uint i = 0; i < count; i++) {
        const entity setting = zox_get_link(world, rows[i], SettingLink);
        if (zox_valid(setting) && zox_has(setting, SettingUIScale)) {
            return zox_get_child_by_id(world, rows[i], zox_id(SlideEvent));
        }
    }
    return 0;
}

static byte zox_tst_ui_scale_slider_ready(ecs* world) {
    static int step;
    static entity menu, handle;
    static float before;
    const entity player = dbg_player;
    const entity canvas = zox_valid(player) ? zox_get_link(world, player, CanvasLink) : 0;
    zox_tst_progress(step);
    if (!zox_valid(canvas)) {
        zox_tst_waiting = "the player's canvas";
        return 0;
    }
    const entity options = zox_tst_menu(world, canvas, zox_id(MenuOptions));
    switch (step) {
        case 0:
            zox_tst_waiting = "the main menu";
            if (!zox_tst_main_menu(world, player, canvas)) {
                return 0;
            }
            menu_options_tab = 0;
            before = ui_scale;
            zox_tst_menus_click(world, player, zox_tst_menu(world, canvas, zox_id(MenuMain)), &button_event_menu_options, "options");
            break;
        case 1:
            zox_tst_waiting = "the options menu";
            handle = zox_valid(options) ? zox_tst_scale_slider(world, options) : 0;
            if (!zox_valid(handle)) {
                return 0;
            }
            menu = options;
            // held at its middle, slide_event_system tells the setting
            zox_setv(handle, LayoutPosition, int2_zero);
            zox_setv(handle, DraggableState, 1);
            break;
        case 2:
            zox_tst_waiting = "the slider to set the scale";
            if (ui_scale == before) {
                return 0;
            }
            zox_tst_check(fabsf(ui_scale - before * 0.75f) < 0.05f, "slid from [%f] to its middle, the scale is [%f]", before, ui_scale);
            zox_tst_check(options == menu, "the menu opened again while its slider was dragged");
            zox_setv(handle, DraggableState, 0);
            zox_add(handle, Dirty);
            break;
        default:
            zox_tst_waiting = "the menu opened again";
            if (!zox_valid(options) || options == menu || !zox_valid(zox_tst_scale_slider(world, options))) {
                return 0;
            }
            zox_tst_check(!zox_valid(menu), "the old menu is still there");
            set_app_setting_float(world, main_app, "UI Scale", before);
            return 1;
    }
    step++;
    return 0;
}

static void zox_tst_ui_scale_slider_check(ecs* world) {
    (void) world;
}
