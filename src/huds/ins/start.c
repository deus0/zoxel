// Spawn a games Start / Title Menu
entity spawn_menu_start(
    ecs* world,
    entity player,
    entity canvas)
{
    if (!zox_valid(player)) {
        zox_loge("Player invalid in [spawn_menu_start]");
        return 0;
    }
    char* text = "Cube is End";
    byte font_size = 18 * ui_scale;
    byte2 padding = (byte2) {
        8 * ui_scale,
        4 * ui_scale
    };
    color fill = style_fill(world, zox_id(Button));
    fill.a = 177;
    color outline = style_outline(world, zox_id(Button));
    color font_fill = style_font(world, zox_id(Button));
    color font_outline = style_font_outline(world, zox_id(Button));
    // 3D huds: the same label on a root ahead of the head (huds3_spawn_root), its 3D twin, a canvas3 its size
    entity parent = canvas;
    if (zox_huds3D) {
        const int2 size = { (int) strlen(text) * font_size + padding.x * 2, font_size + padding.y * 2 };
        parent = huds3_spawn_root(world, player, canvas, size, huds3_label_height);
    }
    // a button: any input starts (device_mode_ui_system), a click on it too (a mouse, an XR hand's ray with no
    //  controllers: no A, no device mode change)
    const entity2 spawned = spawn_button(world, prefab_button, parent, text, int2_zero, int2_zero, float2_half,
        zox_alignment_centre, font_size, padding, fill, outline, font_fill, font_outline);
    const entity label = spawned.x;
    zox_setv(label, ClickEvent, &button_event_menu_start);
    link_element_style(world, label, zox_id(Button));
    const entity e = zox_huds3D ? parent : label;
    zox_set_unique_name(e, "menu_start_label");
    zox_add(e, MenuStart);
    if (!zox_huds3D) {
        zox_link(world, e, PlayerLink, player);     // a 3D root's linked already
        // over the game's picture (spawn_game_render_texture, layer 0), spawned after it if post processing is switched on
        zox_setv(e, Layer, 1);
        zox_setv(spawned.y, Layer, 2);
    }
    zox_link(world, player, MenuStart, e);
    {
        // entity e2 = spawn_test_vox(world, player);
        // model_graph_run(world, dbg_noise_graph(world, 1), e2);
        // zox_set_parent(world, e2, e);
    }
    return e;
}
