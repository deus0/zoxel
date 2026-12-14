// tst: context_menu, a right click's menu (ins/context_menu.c)
//  - spawned near the canvas's bottom right: moved to fit, its title and two items inside the canvas, opened by itself
//  - an item clicked: its action reads the menu's target, the menu closes and is deleted
static int zox_tst_context_menu_calls;
static entity zox_tst_context_menu_target;

static void zox_tst_context_menu_action(ecs* world, ClickEventData event) {
    zox_tst_context_menu_calls++;
    zox_tst_context_menu_target = context_menu_target(world, event.clicked);
}

static byte zox_tst_context_menu_ready(ecs* world) {
    static int step;
    static entity menu, item;
    zox_tst_progress(step);
    const entity canvas = zox_tst_ui_fixture_canvas(world);
    if (!canvas) {
        return 0;
    }
    if (!step) {
        zox_defer_begin();
        menu = spawn_context_menu(world, canvas, dbg_player, "a target", canvas, 2);
        item = spawn_menu_item(world, menu, "act", (ClickEvent) { zox_tst_context_menu_action });
        spawn_menu_item(world, menu, "other", (ClickEvent) { 0 });
        zox_defer_end();
    } else if (step == 1) {
        if (!item_list_is_open(world, menu)) {
            zox_tst_waiting = "the context menu to open itself";
            return 0;
        }
        const int2 canvas_size = zox_getv(canvas, LayoutSize);
        const int2 at = zox_getv(menu, LayoutPosition);
        const int2 size = zox_getv(menu, LayoutSize);
        const int2 popup = zox_getv(item_list_popup(world, menu), LayoutSize);
        zox_tst_check(at.y - size.y / 2 - popup.y >= 0 && at.x - size.x / 2 >= 0 &&
            at.x - size.x / 2 + popup.x <= canvas_size.x, "the context menu at [%ix%i] (popup [%ix%i]) left the canvas",
            at.x, at.y, popup.x, popup.y);
        zox_defer_begin();
        on_element_clicked(world, dbg_player, item);
        zox_defer_end();
    } else {
        if (zox_valid(menu) || !zox_tst_context_menu_calls) {
            zox_tst_waiting = "the item's action, then the menu deleted";
            return 0;
        }
        zox_tst_check(zox_tst_context_menu_calls == 1 && zox_tst_context_menu_target == canvas,
            "the item's action ran [%i] times, its target wasn't the menu's", zox_tst_context_menu_calls);
        return 1;
    }
    step++;
    return 0;
}
