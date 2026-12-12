// tst: lines2_render, one world line and one UI line each draw once through their registered pass
static byte zox_tst_lines2_render_ready(ecs* world) {
    static int frames;
    if (!frames) {
        const entity camera = main_cameras[0];
        const entity canvas = zox_valid(main_app) ? zox_get_link(world, main_app, CanvasLink) : 0;
        if (!zox_valid(camera) || !zox_valid(canvas)) {
            zox_tst_waiting = "the main camera and canvas";
            return 0;
        }
        spawn_line2D_colored(world, (float2) { -0.5f, 0 }, (float2) { 0.5f, 0 }, 0.02f, 0,
            (color_rgb) { 255, 255, 255 });
        spawn_ui_line2(world, canvas, (int2) { -100, 0 }, (int2) { 100, 0 }, float2_zero, float2_zero,
            color_white, 1, 0, float2_zero, int2_zero, 0);
    }
    frames++;
    zox_tst_waiting = "both line2 render passes";
    return frames >= 10;
}

static void zox_tst_lines2_render_check(ecs* world) {
    (void) world;
    zox_tst_check(line2d_world_total > 0, "the ordinary pass drew no world lines");
    zox_tst_check(line2d_ui_total > 0, "the UI pass drew no UI lines");
}

void zox_tsts_lines2_render(void) {
    zox_tst_add("lines2_render", zox_tst_lines2_render_ready, zox_tst_lines2_render_check, 30);
    zox_tst_set_setup("lines2_render", NULL, 1);
    zox_tst_set_app("lines2_render");
    zox_tst_set_full("lines2_render");     // its ui line needs a canvas (ui): kept in the full app's shards
}
