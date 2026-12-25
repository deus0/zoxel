entity spawn_main_menu(ecs*, entity, const char*);
byte pause_options_close(ecs*, entity);

// the options menu closed: back to the menu it was opened from, the pause menu while the game is paused
void button_event_menu_main(ecs *world, ClickEventData event) {
    entity player = event.clicker;
    if (pause_options_close(world, player)) {
        return;
    }
    entity canvas = zox_get_link(world, player, CanvasLink);
    if (!zox_valid(canvas)) {
        return;
    }
    entity options_menu = zox_get_child_by_id(world, canvas, zox_id(MenuOptions));
    if (zox_valid(options_menu)) {
        zox_delete(options_menu);
    }
    spawn_main_menu(world, event.clicker, game_name);
}

void button_event_volume_increase(ecs *world, const ClickEventData event) {
    if (master_volume < 1.0f) {
        master_volume += master_volume_increment;
        zox_log(" > increased the volume to [%f]", master_volume)
    }
}

void button_event_volume_decrease(ecs *world, const ClickEventData event) {
    if (master_volume > 0) {
        master_volume -= master_volume_increment;
        zox_log(" > decreased the volume to [%f]", master_volume)
    }
}
