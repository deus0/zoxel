// tst: mask_select, a mask's select recolours it as it's drawn (TextureMask, ui.frag): no redraw, no upload
//  - a red button (dark green selected) drawn, the mouse over it: its fill the selected colour, its texture never
//    drawn again (Generate, Generating, TextureDirty) while it's held, the screen its colour beside the
//    mouse
static entity zox_tst_msel_button;
static int zox_tst_msel_step, zox_tst_msel_frames, zox_tst_msel_redraws;
static int2 zox_tst_msel_point;
static const color zox_tst_msel_selected = { 0, 100, 0, 255 };

static void zox_tst_mask_select_setup(void) {
    zox_tst_msel_button = 0;
    zox_tst_msel_step = zox_tst_msel_frames = zox_tst_msel_redraws = 0;
}

static byte zox_tst_mask_select_ready(ecs* world) {
    zox_tst_progress(zox_tst_msel_step);
    const entity canvas = zox_tst_ui_fixture_canvas(world);
    const entity e = zox_tst_msel_button;
    if (!e) {
        if (canvas) {
            zox_tst_msel_button = zox_tst_ui_color_button(world, canvas, int2_zero, float2_half, zox_tst_ui_red, NULL);
            zox_setv(zox_tst_msel_button, SelectedFillColor, zox_tst_msel_selected);
        }
        return 0;
    }
    if (zox_tst_msel_step == 0) {
        zox_tst_waiting = "the button drawn";
        if (!zox_getv(e, TextureGPULink) || zox_has(e, TextureDirty) || !zox_tst_ui_drawn(world) ||
            !zox_tst_ui_pointer_position(world, canvas, e, &zox_tst_msel_point)) {
            return 0;
        }
        zox_tst_check(zox_has(e, TextureMask), "a button isn't a mask");
        zox_tst_mouse(zox_tst_msel_point, 0);
    } else if (zox_tst_msel_step == 1) {
        zox_tst_waiting = "the button selected";
        if (!color_equals(zox_getv(e, FillColor), zox_tst_msel_selected)) {
            return 0;
        }
    } else if (zox_tst_msel_step == 2) {
        zox_tst_msel_redraws += texture_generating(world, e) || zox_has(e, TextureDirty);
        if (++zox_tst_msel_frames < 20) {
            return 0;
        }
        zox_tst_ui_capture("selected.bmp");
    } else if (zox_tst_msel_step == 3) {
        if (zox_screenshot_request[0]) {
            return 0;
        }
        zox_tst_mouse_end();
        zox_tst_check(!zox_tst_msel_redraws, "selecting it drew its texture again, [%i] frames", zox_tst_msel_redraws);
        int2 size = int2_zero;
        byte* pixels = zox_load_bmp(zox_tst_path("selected.bmp"), &size);
        const int2 beside = { zox_tst_msel_point.x - 12, zox_tst_msel_point.y };
        zox_tst_check(zox_tst_ui_pixel_is(pixels, size, beside, zox_tst_msel_selected), "the selected button isn't its selected colour");
        free(pixels);
        return 1;
    }
    zox_tst_msel_step++;
    return 0;
}
