// tst: start_label, the start menu's label is over the game's picture (layer 0), its letters over it
//  - run: bash bsh/tst.sh start_label
static byte zox_tst_start_label_ready(ecs* world) {
    zox_tst_waiting = "the player's canvas";
    const entity player = zox_players[0];
    return zox_valid(player) && zox_valid(zox_get_link(world, player, CanvasLink));
}

static void zox_tst_start_label_check(ecs* world) {
    const entity player = zox_players[0];
    const entity label = spawn_menu_start(world, player, zox_get_link(world, player, CanvasLink));
    const entity text = zox_get_child_by_id(world, label, zox_id(Text));
    zox_tst_check(zox_getv(label, Layer) > 0, "the label's layer [%i], the picture's 0", zox_getv(label, Layer));
    zox_tst_check(zox_valid(text) && zox_getv(text, Layer) > zox_getv(label, Layer), "its letters aren't over it");
}
