// what's played by touch, over the pause button every game has: its menus, speaking, jumping and attacking
static void zoxel_touch_buttons(ecs* world) {
    add_touch_button(world, (TouchButton) { .click = { &button_event_game_menus }, .corner = float2_top_left, .place = 1, .picture = "taskbar_items" });
    add_touch_button(world, (TouchButton) { .click = { &button_event_speak }, .corner = float2_bottom_left, .picture = "touch_speak" });
    add_touch_button(world, (TouchButton) { .click = { &button_event_jump }, .corner = float2_bottom_right, .picture = "touch_jump" });
    add_touch_button(world, (TouchButton) { .click = { &button_event_attack }, .corner = float2_bottom_right, .place = 1, .picture = "touch_attack" });
}
