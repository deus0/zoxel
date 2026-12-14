entity spawn_menu_load(ecs*, const entity);

void button_event_continue_game(ecs *world, ClickEventData event) {
    entity player = event.clicker;
    entity canvas = zox_get_link(world, player, CanvasLink);
    if (!zox_valid(canvas)) {
        return;
    }
    main_menu_leave(world, event);
    spawn_menu_load(world, player);
}
