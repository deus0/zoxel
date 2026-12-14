// tst: slider_track, pressing a slider's panel (not its handle) jumps its handle there and sets its value, as a
//  scrollbar's track (scrollbar_track_press_system)
static float zox_tst_slider_track_value;

static void zox_tst_slider_track_slid(ecs* world, const SlideEventData* event) {
    (void) world;
    zox_tst_slider_track_value = event->value;
}

static byte zox_tst_slider_track_ready(ecs* world) {
    static entity canvas, slider, handle;
    static int step;
    static int2 point;
    const float2 bounds = { -2, 6 };
    zox_tst_progress(step);
    if (step == 0) {
        zox_tst_waiting = "the slider fixture canvas";
        canvas = zox_tst_ui_fixture_canvas(world);
        if (!canvas) {
            return 0;
        }
        const entity2 spawned = spawn_slider(world, (LayoutParentData) { .e = canvas }, (LayoutParentData) { .e = canvas },
            (ElementSpawnData) { .prefab = prefab_slider, .anchor = float2_half, .size = { 184, 32 } },
            (SpawnSliderData) { .name = "Fixture slider", .prefab_handle = prefab_handle, .value = 2, .bounds = bounds,
                .handle_width = 24 },
            style_fill(world, zox_id(Button)), style_outline(world, zox_id(Button)), 12, color_white, color_black);
        slider = spawned.x;
        handle = spawned.y;
        zox_setv(handle, SlideEvent, zox_tst_slider_track_slid);
        zox_tst_slider_track_value = bounds.x - 1;
    } else if (step == 1) {
        zox_tst_waiting = "the slider on the screen";
        if (!zox_tst_ui_pointer_position(world, canvas, slider, &point)) {
            return 0;
        }
        point.x += zox_getv(slider, LayoutSize).x / 2 - 3;      // the panel's right end, away from the handle
        zox_tst_mouse(point, 0);
    } else if (step == 2) {
        zox_tst_waiting = "the panel to receive the pointer";
        zox_tst_mouse(point, 0);
        if (zox_tst_mouse_target(world, dbg_player) != slider) {
            return 0;
        }
        zox_tst_mouse(point, 1);
    } else if (step == 3) {
        zox_tst_waiting = "the handle to jump right, its value the top";
        zox_tst_mouse(point, 1);
        if (zox_tst_slider_track_value != bounds.y) {
            return 0;
        }
        zox_tst_check(zox_getv(handle, LayoutPosition).x == zox_getv(handle, LayoutConstraints).y,
            "the handle isn't at the panel's end");
        zox_tst_mouse(point, 0);
    } else {
        zox_tst_waiting = "the release to let go";
        return !zox_getv(handle, DraggableState);
    }
    step++;
    return 0;
}
