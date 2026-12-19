// tst: xr_play's checks (its flow, zox_tst_xr_play_ready, is in src/xr/tst/menu.c: the in game tests enter by it)
// an eye's share of black pixels, and of bright ones (the label's)
static inline void zox_tst_xr_dark_eye(const byte* pixels, int2 size, int eye, float* black, float* lit) {
    const int half = size.x / 2;
    int blacks = 0, lits = 0;
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < half; x++) {
            const byte* p = zox_tst_pixel(pixels, size, x + eye * half, y);
            const int sum = p[0] + p[1] + p[2];
            blacks += sum < 12;
            lits += sum > 60;
        }
    }
    *black = blacks / ((float) half * size.y);
    *lit = lits / ((float) half * size.y);
}

void zox_tst_xr_play_check(ecs* world) {
    zox_tst_check(zox_tst_xr_play_playing, "never playing");
    zox_tst_check(zox_tst_xr_realm_scrolls == 0, "the realm menu hid [%i] rows, Enter needed scrolling", zox_tst_xr_realm_scrolls);
    zox_tst_check(zox_tst_xr_play_load3, "loading had no 3D load ui on a dark view");
    zox_tst_check(zox_tst_xr_play_chunks, "the 3D load ui's chunks text never counted chunks loaded");
    zox_tst_check(!load_dark && !load_lids && zox_getv(xr_camera, CameraLids) == 0, "still dark playing [%.2f]", zox_getv(xr_camera, CameraLids));
    zox_log("[tst] xr_play: closed over [%i] frames, opened over [%i], opened off the body [%i]", zox_tst_xr_play_fade_in, zox_tst_xr_play_fade_out, zox_tst_xr_play_opened_early);
    zox_tst_check(zox_tst_xr_play_opened_early == 0, "the eyes opened before the camera was on the body [%i frames]", zox_tst_xr_play_opened_early);
    {
        int2 size;
        byte* pixels = zox_load_bmp(zox_tst_path("xr_lids.bmp"), &size);
        zox_tst_check(pixels != NULL, "no screenshot tst/xr_lids.bmp (the eyes closing)");
        if (pixels) {
            // the left eye: its top and bottom rows black, its middle the world
            const int half = size.x / 2;
            int top_black = 0, bottom_black = 0, middle_lit = 0;
            for (int x = half / 4; x < half * 3 / 4; x++) {
                const byte* t = zox_tst_pixel(pixels, size, x, size.y - 2);
                const byte* b = zox_tst_pixel(pixels, size, x, 1);
                const byte* m = zox_tst_pixel(pixels, size, x, size.y / 2);
                top_black += t[0] + t[1] + t[2] < 12;
                bottom_black += b[0] + b[1] + b[2] < 12;
                middle_lit += m[0] + m[1] + m[2] >= 12;
            }
            const int across = half / 2;
            zox_log("[tst] xr_play: closing, the top row black [%i] the bottom [%i] the middle lit [%i] of [%i]", top_black, bottom_black, middle_lit, across);
            zox_tst_check(top_black > across * 0.9f && bottom_black > across * 0.9f, "closing, no lids at the top and bottom [%i] [%i]", top_black, bottom_black);
            zox_tst_check(middle_lit > across * 0.9f, "closing, the middle's shut already [%i]", middle_lit);
            free(pixels);
        }
    }
    zox_tst_check(zox_tst_xr_play_fade_in >= 3, "loading cut to black, no fade in [%i frames]", zox_tst_xr_play_fade_in);
    zox_tst_check(zox_tst_xr_play_fade_out >= 3, "loading cut from black, no fade out [%i frames]", zox_tst_xr_play_fade_out);
    zox_tst_check(!zox_valid(zox_get_child_by_id(world, zox_get_link(world, zox_players[0], CanvasLink), zox_id(LoadUI))), "the load ui is up playing");
    {
        int2 size;
        byte* pixels = zox_load_bmp(zox_tst_path("xr_load.bmp"), &size);
        zox_tst_check(pixels != NULL, "no screenshot tst/xr_load.bmp");
        if (pixels) {
            for (int i = 0; i < 2; i++) {
                float black, lit;
                zox_tst_xr_dark_eye(pixels, size, i, &black, &lit);
                zox_log("[tst] xr_play: loading, eye [%i] black [%.3f] label [%.4f]", i, black, lit);
                zox_tst_check(black > 0.8f, "loading, eye [%i] isn't dark [%.3f black]", i, black);
                zox_tst_check(lit > 0.002f, "loading, eye [%i] shows no label [%.4f]", i, lit);
            }
            free(pixels);
        }
    }
    zox_tst_check(main_cameras[0] == xr_camera, "the main camera isn't the xr camera");
    int2 size;
    byte* pixels = zox_load_bmp(zox_tst_path("xr_play.bmp"), &size);
    zox_tst_check(pixels != NULL, "no screenshot tst/xr_play.bmp");
    if (!pixels) {
        return;
    }
    const int half = size.x / 2;
    int drawn[2] = { 0, 0 };
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < half; x++) {
            for (int i = 0; i < 2; i++) {
                const byte* p = zox_tst_pixel(pixels, size, x + i * half, y);
                drawn[i] += abs(p[0] - xr_clear_color.r) + abs(p[1] - xr_clear_color.g) + abs(p[2] - xr_clear_color.b) > 12;
            }
        }
    }
    const float total = (float) half * size.y;
    zox_log("[tst] [metric] xr_play drawn [%.2f] [%.2f]", drawn[0] / total, drawn[1] / total);
    zox_tst_check(drawn[0] > total * 0.3f && drawn[1] > total * 0.3f, "an eye drew little in game [%.2f] [%.2f]", drawn[0] / total, drawn[1] / total);
    free(pixels);
}

