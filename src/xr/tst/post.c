// tst: xr_post, an eye's post processing on the simulator (fun/eye_post.c): the xr camera's vignette darkens an eye's
//  corners, under water tints it blue (its reds soaked), its canvas's fade (CanvasOverlay) darkens it all
//  - shots before the game (the start menu over the sky): none, then each alone (tst/xr_post_<n>.bmp), then the
//    vignette with the Post Processing setting turned off (supported in VR, not greyed): none drawn
//  - each set every frame, so a lerp (the main menu's vignette) can't undo it
#define zox_tst_xr_post_shots 5
int zox_tst_xr_post_frames = 0;
int zox_tst_xr_post_shot = 0;
float3 zox_tst_xr_post_mean[zox_tst_xr_post_shots];      // the left eye's mean colour
float zox_tst_xr_post_corners[zox_tst_xr_post_shots];    // its corners' mean brightness

static inline void zox_tst_xr_post_path(char* path, int size, int shot) {
    char name[32];
    snprintf(name, sizeof(name), "xr_post_%i.bmp", shot);
    snprintf(path, size, "%s", zox_tst_path(name));
}

// the shot's effect: 0 none, 1 the vignette, 2 under water, 3 the fade, 4 the vignette with post processing off
static void zox_tst_xr_post_set(ecs* world, int shot) {
    zox_setv(xr_camera, CameraVignette, shot == 1 || shot == 4 ? 2 : 0);
    if ((shot == 4) != zox_disable_post_processing) {
        set_app_setting_byte(world, main_app, "Post Processing", shot != 4);     // as the options' toggle sets it
    }
    zox_setv(xr_camera, CameraTint, shot == 2 ? 1 : 0);
    const entity canvas = zox_get_link(world, zox_players[0], CanvasLink);
    const entity overlay = zox_valid(canvas) ? zox_get_child_by_id(world, canvas, zox_id(CanvasOverlay)) : 0;
    if (zox_valid(overlay)) {
        zox_set_tag(overlay, Invisible, shot != 3);
        zox_setv(overlay, Alpha, shot == 3 ? 0.5f : 0);
        zox_setv(overlay, AnimationState, zox_animation_none);     // the boot's fade out done
    }
}

static void zox_tst_xr_post_measure(int shot) {
    char path[256];
    zox_tst_xr_post_path(path, sizeof(path), shot);
    int2 size;
    byte* pixels = zox_load_bmp(path, &size);
    if (!pixels) {
        return;
    }
    const int half = size.x / 2, corner = size.y / 8;
    double sum[3] = { 0, 0, 0 }, corners = 0;
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < half; x++) {
            const byte* p = zox_tst_pixel(pixels, size, x, y);
            for (int c = 0; c < 3; c++) {
                sum[c] += p[c];
            }
            if ((x < corner || x >= half - corner) && (y < corner || y >= size.y - corner)) {
                corners += p[0] + p[1] + p[2];
            }
        }
    }
    const double total = (double) half * size.y;
    zox_tst_xr_post_mean[shot] = (float3) { sum[0] / total, sum[1] / total, sum[2] / total };
    zox_tst_xr_post_corners[shot] = corners / (4.0 * corner * corner * 3);
    zox_log("[tst] xr_post shot [%i]: mean [%.1f %.1f %.1f] corners [%.1f]", shot, zox_tst_xr_post_mean[shot].x,
        zox_tst_xr_post_mean[shot].y, zox_tst_xr_post_mean[shot].z, zox_tst_xr_post_corners[shot]);
    free(pixels);
}

byte zox_tst_xr_post_ready(ecs* world) {
    if (!zox_valid(xr_camera) || !zox_valid(zox_get_link(world, zox_players[0], MenuStart))) {
        zox_tst_waiting = "the start menu";
        return 0;
    }
    zox_tst_waiting = "the shots";
    zox_tst_xr_post_set(world, zox_tst_xr_post_shot);
    // the boot's fade and the menu's lerps done first, then a shot every 20 frames
    const int f = ++zox_tst_xr_post_frames;
    if (f < 120 || f % 20 || zox_screenshot_request[0]) {
        return 0;
    }
    if (f > 120) {
        zox_tst_xr_post_measure(zox_tst_xr_post_shot++);
        zox_tst_progress(zox_tst_xr_post_shot);
        if (zox_tst_xr_post_shot == zox_tst_xr_post_shots) {
            zox_tst_xr_post_set(world, 0);
            return 1;
        }
        zox_tst_xr_post_frames = 100;   // the next set, a few frames to draw
        return 0;
    }
    zox_tst_xr_post_path(zox_screenshot_request, sizeof(zox_screenshot_request), zox_tst_xr_post_shot);
    return 0;
}

// the app's PostProcessing setting, 0 none
static entity zox_tst_xr_post_setting(ecs* world) {
    iter it = zox_children(world, main_app);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (zox_has(it.entities[i], SettingPostProcessing)) {
                return it.entities[i];
            }
        }
    }
    return 0;
}

void zox_tst_xr_post_check(ecs* world) {
    const entity setting = zox_tst_xr_post_setting(world);
    zox_tst_check(zox_valid(setting) && !zox_has(setting, SettingUnsupported), "in VR the PostProcessing setting is greyed (unsupported)");
    const float3* mean = zox_tst_xr_post_mean;
    const float* corners = zox_tst_xr_post_corners;
    zox_tst_check(mean[0].x > 10, "no eye drawn [%.1f]", mean[0].x);
    zox_tst_check(corners[1] < corners[0] * 0.5f, "the vignette didn't darken the corners [%.1f] from [%.1f]", corners[1], corners[0]);
    zox_tst_check(mean[2].x < mean[0].x * 0.8f && mean[2].z > mean[2].x, "under water isn't blue: [%.1f %.1f %.1f] from [%.1f %.1f %.1f]",
        mean[2].x, mean[2].y, mean[2].z, mean[0].x, mean[0].y, mean[0].z);
    zox_tst_check(mean[3].y < mean[0].y * 0.8f, "the fade didn't darken the eye [%.1f] from [%.1f]", mean[3].y, mean[0].y);
    zox_tst_check(fabsf(corners[4] - corners[0]) < 2, "post processing off, the vignette still drew [%.1f] from [%.1f]", corners[4], corners[0]);
}

void zox_tsts_xr_post(ecs* world) {
    zox_tst_add("xr_post", zox_tst_xr_post_ready, zox_tst_xr_post_check, 60);
    zox_tst_set_setup("xr_post", zox_tst_xr_sim_setup, 1);
}
