// A context menu (a right click's): a menu titled with what it's for, at the mouse, its items under it (spawn_menu_item,
//  each click's Target the menu's), opened at once, deleted once it closes (an item clicked, a click elsewhere)

// the player's mouse in canvas pixels (bottom left origin), as an element's position from a bottom left anchor
int2 canvas_mouse_point(ecs* world, entity canvas, entity player) {
    const entity mouse = zox_valid(player) ? zox_get_child_by_id(world, player, zox_id(Mouse)) : 0;
    const entity pointer = mouse ? zox_get_child_by_id(world, mouse, zox_id(ZevicePointer)) : 0;
    CanvasViewport viewport;
    if (!pointer || !get_canvas_viewport(world, canvas, &viewport) || !viewport.size.x || !viewport.size.y) {
        return int2_zero;
    }
    const int2 at = zox_getv(pointer, ZevicePointerPosition);
    const int2 size = zox_getv(canvas, LayoutSize);
    return (int2) { (at.x - viewport.position.x) * size.x / viewport.size.x,
        (at.y - viewport.position.y) * size.y / viewport.size.y };
}

// opened once its items are laid out (its popup sized)
static void context_menu_open_delayed(ecs* world, entity menu) {
    if (zox_valid(menu) && !item_list_is_open(world, menu)) {
        item_list_open(world, menu);
    }
}

// target: what it's for (its items' clicks read it: context_menu_target); items: how many it'll have, so it's moved up
//  or left to fit in the canvas
entity spawn_context_menu(ecs* world, entity canvas, entity player, const char* title, entity target, int items) {
    const int2 canvas_size = zox_getv(canvas, LayoutSize);
    const int2 size = { int_max(48, 12 * (int) strlen(title) + 12), 24 };
    int2 at = canvas_mouse_point(world, canvas, player);   // its top left
    at.x = int_min(at.x, canvas_size.x - int_max(size.x, 120));
    at.y = int_max(at.y, size.y * (1 + items));
    const entity menu = spawn_menu(world, canvas, canvas, title, (int2) { at.x + size.x / 2, at.y - size.y / 2 }, size,
        float2_zero);
    zox_add(menu, ContextMenu);
    zox_setv(menu, Target, target);
    delay_event(world, &context_menu_open_delayed, menu, 0);
    return menu;
}

// what a context menu's item is for
entity context_menu_target(ecs* world, entity item) {
    const entity menu = zox_get_parent(world, zox_get_parent(world, item));
    return zox_valid(menu) && zox_has(menu, ContextMenu) ? zox_getv(menu, Target) : 0;
}
