// tst: data_mouse_shared_canvas, a held-item icon is found on a player's own or shared pause canvas
static byte zox_tst_data_mouse_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_data_mouse_check(ecs* world) {
    const entity player = zox_new();
    const entity own_canvas = zox_new();
    const entity shared_canvas = zox_new();
    const entity mouse = zox_new();
    zox_add(mouse, DataMouse);
    zox_link(world, player, CanvasLink, own_canvas);
    zox_link(world, player, CanvasLink, shared_canvas);
    zox_set_parent(world, mouse, shared_canvas);
    zox_tst_check(get_player_data_mouse(world, player) == mouse,
        "the shared pause canvas's held-item icon wasn't found");
    zox_set_parent(world, mouse, own_canvas);
    zox_tst_check(get_player_data_mouse(world, player) == mouse,
        "the player's own held-item icon wasn't found after the pause canvas closed");
    zox_tst_check(!get_player_data_mouse(world, zox_new()), "a player without a canvas returned a held-item icon");
}

void zox_tsts_ui_containers() {
    zox_tst_add("data_mouse_shared_canvas", zox_tst_data_mouse_ready, zox_tst_data_mouse_check, 10);
    zox_tsts_ui_transfer();
}
