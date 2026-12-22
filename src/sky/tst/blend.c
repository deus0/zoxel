// Shared transitions work without cameras, materials or a running game.
static byte sky_blend_test_ready(ecs* world) {
    (void) world;
    return 1;
}

static void sky_blend_test_check(ecs* world) {
    const entity owner = zox_new();
    const entity sky = zox_new();
    const entity other = zox_new();
    const entity camera = zox_new();
    const entity old_camera = main_cameras[0];
    const int old_count = main_cameras_count;
    main_cameras[0] = camera;
    main_cameras_count = 1;
    zox_setv(camera, FogColor, color_rgb_white);
    add_sky_components(world, sky);
    add_sky_components(world, other);
    zox_set_parent(world, sky, owner);
    zox_add(sky, GameSky);
    const SkyPalette start = { { 10, 20, 30 }, { 100, 80, 60 } };
    const SkyPalette target = { { 210, 120, 30 }, { 40, 40, 40 } };
    const SkyPalette midpoint = { { 110, 70, 30 }, { 70, 60, 50 } };
    set_skybox_colors(world, sky, start.top, start.bottom);
    request_sky_blend(world, sky, target.top, target.bottom);
    const entity tween = zox_get_link(world, sky, SkyBlendLink);
    zox_tst_check(tween, "no tween was started");
    zox_setv(sky, SkyBlend, 0.5f);
    zox_tst_check(sky_color_equals(zox_getv(sky, ColorRGB), midpoint.top) &&
        sky_color_equals(zox_getv(sky, SecondaryColorRGB), midpoint.bottom), "gradient endpoints did not interpolate independently");
    zox_tst_check(sky_color_equals(zox_getv(other, ColorRGB), color_rgb_white), "the other sky's palette changed");
    zox_tst_check(sky_color_equals(zox_getv(camera, FogColor), midpoint.bottom), "the fog did not follow the horizon palette");
    request_sky_blend(world, sky, start.top, start.bottom);
    zox_tst_check(zox_get_link(world, sky, SkyBlendLink) == tween, "interruption restarted with a different tween");
    zox_tst_check(sky_color_equals(zox_get(sky, SkyColorFrom)->top, midpoint.top) &&
        sky_color_equals(zox_get(sky, SkyColorFrom)->bottom, midpoint.bottom), "interruption snapped away from the displayed palette");
    zox_setv(sky, SkyBlend, 2);
    zox_tst_check(sky_color_equals(zox_getv(sky, ColorRGB), start.top) &&
        sky_color_equals(zox_getv(sky, SecondaryColorRGB), start.bottom), "the new blend did not clamp at its target");
    set_skybox_colors(world, sky, target.top, target.bottom);
    zox_tst_check(!zox_get_link(world, sky, SkyBlendLink), "an immediate palette retained its tween");
    zox_delete(owner);
    zox_tst_check(!zox_alive(sky) && zox_alive(other), "deleting the owner did not clean up its sky independently");
    zox_delete(other);
    main_cameras[0] = old_camera;
    main_cameras_count = old_count;
    zox_delete(camera);
}

static void zox_tsts_sky_blend(void) {
    zox_tst_add("sky_blend", sky_blend_test_ready, sky_blend_test_check, 10);
    zox_tst_set_setup("sky_blend", NULL, 1);
}
