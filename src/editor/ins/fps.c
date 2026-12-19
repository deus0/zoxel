// the fps display: a label top right of the player's 2D canvas; on 3D huds the same label on a small root following
//  the head, low on the view's left (fps_display3_offset, fps_display3_height), found and deleted by its FPSDisplay tag
//  as the 2D one is
entity spawn_fps_display(
    ecs* world,
    entity player,
    entity canvas)
{
    if (!zox_valid(canvas) ||
        !zox_has(canvas, Canvas))
    {
        zox_loge("Invalid Canvas");
        return 0;
    }
    const byte font_size = 32;
    const byte2 padding = (byte2) { 12, 8 };
    entity parent = canvas;
    int2 position = (int2) { -16, -16 };
    byte layer = max_layers2D - 10; // editor_overlay_layer + 10;
    if (zox_huds3D) {
        const int2 size = { fps_display3_chars * font_size + padding.x * 2, font_size + padding.y * 2 };
        parent = huds3_spawn_root(world, player, canvas, size, fps_display3_height);
        zox_set_unique_name(parent, "fps_viewer3");
        zox_add(parent, FPSDisplay);
        zox_setv(parent, FollowOffset, fps_display3_offset);
        position = int2_zero;
        layer = ui3_layer_of(world, parent) + 1;
    }
    entity e = spawn_label(
        world,
        prefab_label2t,
        parent,
        position,
        float2_top_right,
        padding,
        "",
        font_size,
        zox_alignment_top_right,
        layer,
        style_fill(world, zox_id(Button)),
        style_outline(world, zox_id(Button)),
        style_font(world, zox_id(Button)),
        style_font_outline(world, zox_id(Button)));
    zox_set_unique_name(e, "fps_viewer");
    zox_add(e, FPSDisplay);
    zox_setv(e, FPSDisplayTicker, 0);
    return parent == canvas ? e : parent;
}

// z: flips the "FPS" setting (saved), fps_display_show_system shows or hides the display
void toggle_fps_viewer(ecs *world, int32_t keycode) {
    if (keycode != zox_key_z || !zox_valid(main_app)) {
        return;
    }
    // set before the setting's Dirty: its observer (editor_settings_observer_callback) can run right away and set it too
    const byte on = !zox_fps_display;
    zox_fps_display = on;
    iter it = zox_children(world, main_app);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (zox_has(e, SettingFPSDisplay)) {
                zox_set(e, SettingByte, { on });
                zox_add(e, Dirty);
                zox_add(e, Refresh);   // the save
            }
        }
    }
}
