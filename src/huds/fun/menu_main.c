extern entity spawn_menu_options(ecs*, entity, entity, int2, float2);

// the button the main menu was left by (its ChildIndex): its navigation begins there when it's back (B from the
//  window that button opened)
byte main_menu_left_by = 0;

// one of the main menu's buttons (event.clicked) leaves it: it closes, remembering the button
void main_menu_leave(ecs* world, ClickEventData event) {
    const entity canvas = zox_get_link(world, event.clicker, CanvasLink);
    const entity menu = zox_valid(canvas) ? zox_get_child_by_id(world, canvas, zox_id(MenuMain)) : 0;
    if (zox_valid(event.clicked) && zox_has(event.clicked, ChildIndex)) {
        main_menu_left_by = zox_getv(event.clicked, ChildIndex);
    }
    if (zox_valid(menu)) {
        close_ui_related_tooltip(world, menu);
        zox_delete(menu);
    }
}

void button_event_menu_options(ecs *world, ClickEventData event) {
    entity player = event.clicker;
    entity canvas = zox_get_link(world, player, CanvasLink);
    if (!zox_valid(canvas)) {
        return;
    }
    main_menu_leave(world, event);
    spawn_menu_options(world, event.clicker, canvas, int2_zero, float2_half);
}

void engine_end_delayed(ecs* world, entity e) {
    engine_end();
}

void button_event_exit_app(ecs *world, ClickEventData event) {
    // close on all players
    entity player = event.clicker;
    entity game = zox_get_link(world, player, GameLink);
    zox_each_link(world, game, PlayerLinks, e) {
        entity canvas = zox_get_link(world, e, CanvasLink);
        if (!zox_valid(canvas)) {
            continue;
        }
        entity main_menu = zox_get_child_by_id(world, canvas, zox_id(MenuMain));
        if (main_menu) {
            close_ui_related_tooltip(world, main_menu);
            zox_delete(main_menu);
        }
        trigger_canvas_fade_in(world, canvas, 0, 0.4f);
    }
    delay_event(world, &engine_end_delayed, 0, 2.0f);
}
