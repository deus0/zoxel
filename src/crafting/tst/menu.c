static byte zox_tst_crafting_menu_ready(ecs* world) {
    const entity player = zox_new();
    zox_tst_check(!spawn_player_menu_crafting(world, player), "opened crafting without a canvas or character");
    const entity character = zox_new();
    zox_set_link(world, player, CharacterLink, character);
    const entity canvas = zox_new();
    zox_set_link(world, player, CanvasLink, canvas);
    zox_tst_check(!spawn_player_menu_crafting(world, player), "opened crafting without a craftspace");
    const entity craftspace = zox_new();
    zox_add(craftspace, Craftspace);
    zox_set_parent(world, craftspace, character);
    zox_tst_check(!spawn_player_menu_crafting(world, player), "opened crafting with an empty craftspace");
    return 1;
}
