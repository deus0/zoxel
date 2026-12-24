// tst: sky_colors_lost, a palette set in the merge that ends the last one's Dirty still reaches the gpu (SkyColorsUpdate)
//  - run: bash bsh/tst.sh sky_colors_lost
static void sky_colors_lost_test_check(ecs* world) {
    const entity sky = zox_new();
    add_sky_components(world, sky);
    zox_setv(sky, MaterialGPULink, 1);      // as if its program was made, nothing uploads in a check
    set_skybox_colors(world, sky, color_rgb_red, color_rgb_red);
    zox_tst_check(zox_has(sky, SkyColorsDirty), "a new palette didn't mark its sky");
    zox_defer_begin();
    zox_run(world, zox_id(SkyColors_dirty_system));
    set_skybox_colors(world, sky, color_rgb_blue, color_rgb_blue);
    zox_defer_end();
    zox_tst_check(sky_color_equals(zox_getv(sky, ColorRGB), color_rgb_blue), "the second palette wasn't set");
    zox_tst_check(zox_has(sky, SkyColorsUpdate) || zox_has(sky, SkyColorsDirty), "the second palette is never uploaded");
    zox_setv(sky, MaterialGPULink, 0);      // no program of its own to dispose
    zox_delete(sky);
}

static void zox_tsts_sky_colors_lost(void) {
    zox_tst_add("sky_colors_lost", sky_blend_test_ready, sky_colors_lost_test_check, 10);
    zox_tst_set_setup("sky_colors_lost", NULL, 1);
}
