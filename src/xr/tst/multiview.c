// tst: xr_multiview, both eyes drawn in one pass (multiview, doc/plans/multiview.md) against each eye drawn alone by
//  the same shaders (xr_views_per_eye, the per eye path): the simulator's window the same, near enough pixel for pixel
//  - the world as xr_sim_eyes stands in it, the vignette on (each eye's post processing on its own layer)
//  - the head turned and tipped (xr_script_head_euler) once the world settles
//  - like with like: the terrain done meshing (a chunk's crease remeshed between the shots), then game time stopped
//    for both (updating_time: the body settling moved them a pixel); 2 runs in 5 failed
//  - its setup asks for multiview: it needs GL_OVR_multiview2 (mesa's llvmpipe has it)
//  - post processing on (outlines, the eyes' targets): both eyes' post in one multiview pass (xr_views_post_drawn);
//    xr_multiview_nopost the same drawn straight into the eyes' image
#define zox_tst_xr_mv_wait 4    // frames drawn after a switch before its shot
#define zox_tst_xr_mv_settle 90 // frames more after the head turns
int zox_tst_xr_mv_stage = 0;    // 0 the world settling, 1 each eye alone, 2 both in one pass, 3 done
int zox_tst_xr_mv_frames = 0;
static inline int zox_tst_terrain_busy(ecs* world, entity terrain);

static inline const char* zox_tst_xr_mv_path(byte views) {
    return zox_tst_path(views ? "xr_multiview_views.bmp" : "xr_multiview_eyes.bmp");
}

void zox_tst_xr_multiview_setup() {
    zox_tst_xr_sim_setup();
    zox_gpu_multiview_wanted = 1;
}

byte zox_tst_xr_multiview_ready(ecs* world) {
    if (!zox_tst_xr_mv_stage) {
        if (!zox_tst_xr_sim_eyes_ready(world)) {
            return 0;
        }
        zox_tst_xr_mv_stage = 1;
        // the head turned and tipped: on a headset multiview's world moved with the head (an eye's matrices
        //  wrong only once it turns), the passes must still match; the uis that follow the head settled first
        xr_script_head_euler = (float3) { -0.3f, 0.5f, 0.15f };
        zox_tst_xr_mv_frames = -zox_tst_xr_mv_settle;
    }
    zox_setv(xr_camera, CameraVignette, 1);
    zox_tst_waiting = "the two shots";
    if (zox_screenshot_request[0]) {
        return 0;
    }
    if (zox_tst_xr_mv_stage == 3) {
        xr_views_per_eye = 0;
        updating_time = 1;
        return 1;
    }
    if (zox_tst_xr_mv_frames == 0 && zox_tst_xr_mv_stage == 1) {
        if (zox_tst_terrain_busy(world, local_terrain)) {
            zox_tst_waiting = "the terrain to finish meshing";
            return 0;
        }
        updating_time = 0;  // the head turned and settled: nothing moves till both are shot
    }
    xr_views_per_eye = zox_tst_xr_mv_stage == 1;
    if (++zox_tst_xr_mv_frames < zox_tst_xr_mv_wait) {
        return 0;
    }
    zox_tst_xr_mv_frames = 0;
    snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_xr_mv_path(zox_tst_xr_mv_stage == 2));
    zox_tst_xr_mv_stage++;
    zox_tst_progress(zox_tst_xr_mv_stage);
    return 0;
}

void zox_tst_xr_multiview_nopost_setup() {
    zox_tst_xr_multiview_setup();
    zox_disable_post_processing = 1;
}

void zox_tst_xr_multiview_check(ecs* world) {
    zox_tst_check(zox_gpu_multiview, "multiview isn't on (no GL_OVR_multiview2?)");
    const byte post = xr_eye_targets_wanted(world);
    zox_log("[tst] xr_multiview: post processing [%i], its passes in one [%u]", post, xr_views_post_drawn);
    zox_tst_check(post == !zox_disable_post_processing, "post processing [%i], asked [%i]", post, !zox_disable_post_processing);
#ifdef zox_multiview_offscreen
    zox_tst_check(!post || xr_views_post_drawn > 0, "post processing on but no one pass drew both eyes' post");
#endif
    int2 size, size2;
    byte* eyes = zox_load_bmp(zox_tst_xr_mv_path(0), &size);
    byte* views = zox_load_bmp(zox_tst_xr_mv_path(1), &size2);
    zox_tst_check(eyes && views && int2_equals(size, size2), "no shots, or of different sizes");
    if (eyes && views && int2_equals(size, size2)) {
        int differ = 0, drawn = 0;
        double difference = 0;
        for (int y = 0; y < size.y; y++) {
            for (int x = 0; x < size.x; x++) {
                const byte* a = zox_tst_pixel(eyes, size, x, y);
                const byte* b = zox_tst_pixel(views, size, x, y);
                const int d = abs(a[0] - b[0]) + abs(a[1] - b[1]) + abs(a[2] - b[2]);
                differ += d > 6;
                difference += d;
                drawn += abs(b[0] - xr_clear_color.r) + abs(b[1] - xr_clear_color.g) + abs(b[2] - xr_clear_color.b) > 12;
            }
        }
        const float total = (float) size.x * size.y;
        zox_log("[tst] [metric] xr_multiview pixels differing [%i] of [%.0f], by [%.3f] a channel, drawn [%.2f]",
            differ, total, difference / (total * 3), drawn / total);
        zox_tst_check(drawn > total * 0.3f, "both eyes in one pass drew little [%.2f]", drawn / total);
        zox_tst_check(differ < total * 0.005f, "the passes differ in [%i] pixels", differ);
    }
    free(eyes);
    free(views);
}

void zox_tsts_xr_multiview(ecs* world) {
    zox_tst_add("xr_multiview", zox_tst_xr_multiview_ready, zox_tst_xr_multiview_check, 60);
    zox_tst_set_setup("xr_multiview", zox_tst_xr_multiview_setup, 1);
    zox_tst_set_vulkan("xr_multiview");     // vulkan's views texture pass and arrays (vulkan/fun/views.c)
    zox_tst_add("xr_multiview_nopost", zox_tst_xr_multiview_ready, zox_tst_xr_multiview_check, 60);
    zox_tst_set_setup("xr_multiview_nopost", zox_tst_xr_multiview_nopost_setup, 1);
}
