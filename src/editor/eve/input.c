void editor_key_down_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count && !input_field_focus; i++) {    // typed into a field: the field's
        zox_sys_e();
        switch (zox_getv(e, DeviceButtonType)) {
            case zox_key_z:
                toggle_fps_viewer(world, zox_key_z);
                break;
#ifdef zox_debug
            case zox_key_y:
                toggle_hierarchy(world, zox_key_y);
                break;
            case zox_key_u:
                toggle_inspector(world, zox_key_u);
                break;
            case zox_key_n:
                toggle_files(world, zox_key_n);
                break;
            case zox_key_x:
            case zox_key_c: {
                const entity canvas = get_editor_canvas(world);
                if (!zox_valid(canvas)) {
                    break;
                }
                if (zox_getv(e, DeviceButtonType) == zox_key_x) {
                    toggle_profiler(world, canvas);
                } else {
                    const entity label = zox_get_child_by_id(world, canvas, zox_id(GameDebugLabel));
                    canvas_toggle_ui(world, canvas, label, spawn_game_debug_label);
                }
                break;
            }
#endif
        }
    }
}
