// an app's window or its split changed (WindowSizeDirty): its cameras are placed in it first, then the tag comes off, and
//  what lays out by them follows that (canvas_resize_event): observers of one tag have no order between them
void viewport_resize_event(iter* it) {
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(WindowSize);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(WindowSize, size);
        if (dbg_log) {
            zox_log("Viewport Dirty at [%ix%i]", size->value.x, size->value.y);
        }
        uint j = 0;
        while (1) {
            entity camera = zox_get_link_index(world, e, ViewportCamera, j);
            if (!camera) {
                break;
            }
            j++;
            // TODO: Camera should have CanvasLinks and a size dirty flag!
            camera_viewport_place(world, camera, size->value, zox_getv(camera, ScreenToCanvas));
        }
        zox_remove(e, WindowSizeDirty);
    }
}
