// tst: ui3_overlap, a 3D ui in front hides one behind it whichever was spawned first, without a game or terrain
//  - a green canvas at the view, a red one 8 along the view (smaller on screen, wholly behind the green)
//  - twice: the green spawned first, then the red first (the order they draw in)
//  - checks: each time the green shows, no red does
//  - run: bash bsh/tst.sh ui3_overlap
static entity zox_tst_uo_camera;
static entity zox_tst_uo_canvas[2], zox_tst_uo_frame[2];
static uint zox_tst_uo_passes;
static byte zox_tst_uo_stage, zox_tst_uo_round;
static int zox_tst_uo_green[2] = { -1, -1 }, zox_tst_uo_red[2] = { -1, -1 };

static byte zox_tst_uo_uploaded(ecs* world) {
    (void) world;
    const entity frames[2] = { zox_tst_uo_frame[0], zox_tst_uo_frame[1] };
    for (byte i = 0; i < 2; i++) {
        const guint2 mesh = zox_getv(frames[i], MeshGPULink);
        if (!zox_valid(frames[i]) || zox_has(frames[i], Initialize) || zox_has(frames[i], PreInitialize) ||
            zox_has(frames[i], MeshDirty) || !mesh.x || !mesh.y || !zox_getv(frames[i], MeshRenderCount) ||
            !zox_getv(frames[i], TextureGPULink))
        {
            return 0;
        }
    }
    return zox_tst_camera_render_passes >= zox_tst_uo_passes + 4;
}

static void zox_tst_uo_spawn(ecs* world, byte slot, float3 at, color c) {
    zox_tst_uo_canvas[slot] = spawn_canvas3(world, prefab_canvas3, at, 1, int2_single(64));
    zox_tst_uo_frame[slot] = spawn_element3(world, prefab_frame3, zox_tst_uo_canvas[slot], float2_centre, int2_zero, int2_single(64));
    zox_setv(zox_tst_uo_frame[slot], FillColor, c);
    zox_setv(zox_tst_uo_frame[slot], OutlineColor, c);
}

static byte zox_tst_uo_ready(ecs* world) {
    zox_tst_progress(zox_tst_uo_stage);
    fog_density = 0;
    if (zox_tst_uo_stage == 0) {
        if (!zox_valid(main_app)) {
            return 0;
        }
        apply_post_processing_setting(world, main_app, 0);
        const float3 eye = { 0, 0, 3 };
        zox_tst_uo_camera = spawn_viewport_camera(world, main_app, eye, camera_look_at(eye, float3_zero), 60,
            viewport_grid_cell(0, 1, 1));
        zox_setv(zox_tst_uo_camera, Color, ((color) { 20, 24, 32, 255 }));
        nohud = 1;
        zox_tst_uo_stage = 1;
        return 0;
    }
    if (zox_tst_uo_stage == 1) {
        zox_tst_waiting = "the two 3D uis";
        if (zox_tst_uo_round) {
            zox_tst_uo_spawn(world, 1, ((float3) { 0, 0, -8 }), ((color) { 255, 0, 0, 255 }));
            zox_tst_uo_spawn(world, 0, float3_zero, ((color) { 0, 255, 0, 255 }));
        } else {
            zox_tst_uo_spawn(world, 0, float3_zero, ((color) { 0, 255, 0, 255 }));
            zox_tst_uo_spawn(world, 1, ((float3) { 0, 0, -8 }), ((color) { 255, 0, 0, 255 }));
        }
        zox_tst_uo_passes = zox_tst_camera_render_passes;
        zox_tst_uo_stage = 2;
        return 0;
    }
    if (zox_tst_uo_stage == 2) {
        zox_tst_waiting = "the two 3D uis uploaded and drawn";
        if (!zox_tst_uo_uploaded(world) || !zox_tst_ui_drawn(world)) {
            return 0;
        }
        zox_tst_ui_capture("ui3_overlap.bmp");
        zox_tst_uo_stage = 3;
        return 0;
    }
    if (zox_screenshot_request[0]) {
        return 0;
    }
    zox_tst_uo_green[zox_tst_uo_round] = zox_tst_ul_pixels("ui3_overlap.bmp", 1);
    zox_tst_uo_red[zox_tst_uo_round] = zox_tst_ul_pixels("ui3_overlap.bmp", 0);
    zox_delete(zox_tst_uo_canvas[0]);
    zox_delete(zox_tst_uo_canvas[1]);
    zox_tst_uo_round++;
    if (zox_tst_uo_round > 1) {
        return 1;
    }
    zox_tst_uo_stage = 1;
    return 0;
}

static void zox_tst_uo_check(ecs* world) {
    (void) world;
    for (int r = 0; r < 2; r++) {
        zox_log("[tst] ui3_overlap: round %s first, green [%i] red [%i]", r ? "red" : "green",
            zox_tst_uo_green[r], zox_tst_uo_red[r]);
        zox_tst_check(zox_tst_uo_green[r] > 200, "[%s] first, the front (green) 3D ui isn't seen", r ? "red" : "green");
        zox_tst_check(zox_tst_uo_red[r] == 0, "[%s] first, the back (red) 3D ui shows through it [%i]",
            r ? "red" : "green", zox_tst_uo_red[r]);
    }
    zox_delete(zox_tst_uo_camera);
}
