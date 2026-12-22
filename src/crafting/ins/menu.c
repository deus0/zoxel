entity spawn_player_menu_crafting(ecs* world, entity player) {
    const entity canvas = zox_get_link(world, player, CanvasLink);
    const entity character = zox_get_link(world, player, CharacterLink);
    if (!zox_valid(canvas) || !zox_valid(character)) {
        return 0;
    }
    const entity craftspace = zox_get_child_by_id(world, character, zox_id(Craftspace));
    if (!zox_valid(craftspace)) {
        return 0;
    }
    byte2 cells_size = byte2_single(3);
    byte label_font_size = 5 * ui_scale;
    float2 position_anchor = float2_half;
    int2 position = int2_zero;
    entity frame_id = zox_id(ItemFrame);
    const entity e = spawn_datagrid_slots(
        world,
        prefab_menu_crafting,
        prefab_frame,
        prefab_icon,
        prefab_label2,
        label_font_size,
        canvas,
        character,
        craftspace,
        cells_size,
        "Craft",
        color_white,
        color_white,
        position_anchor,
        position,
        frame_id,
        0,
        0,
        (ClickEvent) { 0 });
    if (zox_valid(e)) {
        zox_add(e, MenuCrafting);
    }
    return e;
}
