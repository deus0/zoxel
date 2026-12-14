// tst: window_list_fit3, a 3D window list (zox_huds3D) shows all its rows, a 2D one only what its canvas fits
//  - a 3D window is ahead of the player, not on its canvas's screen: its height isn't the canvas's (the realm
//      window's Enter was clipped on a headset)
//  - a list taller than the fixture canvas, spawned in 2D, then in 3D

#define zox_tst_fit3_rows 40

static entity zox_tst_fit3_spawn(ecs* world, entity canvas, byte is3D) {
    SpawnListElement rows[zox_tst_fit3_rows];
    for (int i = 0; i < zox_tst_fit3_rows; i++) {
        rows[i] = (SpawnListElement) { .text = "Row", .type = list_element_type_button };
    }
    const byte was3D = zox_huds3D;
    zox_huds3D = is3D;
    const entity3 spawned = spawn_window_list_on(world, prefab_window, canvas, "Fit", 12, 12,
        (ClickEvent) { button_event_close_window }, 1, 0, 0, zox_alignment_centre, float2_half, byte2_single(4), NULL,
        rows, zox_tst_fit3_rows, zox_tst_fit3_rows);
    zox_huds3D = was3D;
    return spawned.y;
}

static byte zox_tst_window_list_fit3_ready(ecs* world) {
    zox_tst_waiting = "the fixture canvas";
    const entity canvas = zox_tst_ui_fixture_canvas(world);
    if (!canvas) {
        return 0;
    }
    const entity list2 = zox_tst_fit3_spawn(world, canvas, 0);
    const entity list3 = zox_tst_fit3_spawn(world, canvas, 1);
    const int visible2 = zox_getv(list2, ListVisible);
    const int visible3 = zox_getv(list3, ListVisible);
    zox_tst_check(visible2 < zox_tst_fit3_rows, "the 2D list shows [%i] rows, not fewer than [%i]: the fixture is too short",
        visible2, zox_tst_fit3_rows);
    zox_tst_check(visible3 == zox_tst_fit3_rows, "the 3D list shows [%i] of its [%i] rows", visible3, zox_tst_fit3_rows);
    return 1;
}
