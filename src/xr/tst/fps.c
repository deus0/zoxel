// tst: xr_fps, the "FPS" setting in XR: its display on a 3D hud following the head, low on the view's left
//  (under the menus, editor/ins/fps.c), its text updating; the setting off, it's gone
//  - in a game on the simulator: z flips the setting (as on desktop), the display's root a canvas3 under the player's
//    canvas, linked to follow the xr camera, its label in the view's bottom left quadrant
//  - its text set and its ticker restarting twice (updated each second), then z again, the display deleted
//  - run: bash bsh/tst.sh xr_fps
int zox_tst_xr_fps_stage = 0;
int zox_tst_xr_fps_frames = 0;
byte zox_tst_xr_fps_3D = 0;         // the display a canvas3 root following the xr camera
byte zox_tst_xr_fps_quadrant = 0;   // its label left of and below the view's centre, ahead
byte zox_tst_xr_fps_text = 0;       // its text set
int zox_tst_xr_fps_updates = 0;     // its ticker restarts
double zox_tst_xr_fps_tick = 0;
byte zox_tst_xr_fps_gone = 0;

static inline void zox_tst_xr_fps_toggle(ecs* world) {
    toggle_fps_viewer(world, zox_key_z);
    zox_tst_xr_fps_stage++;
    zox_tst_xr_fps_frames = 0;
}

byte zox_tst_xr_fps_ready(ecs* world) {
    if (zox_tst_xr_play_stage < 3) {
        zox_tst_xr_play_ready(world);
        return 0;
    }
    const entity canvas = zox_get_link(world, zox_players[0], CanvasLink);
    const entity display = zox_get_child_by_id(world, canvas, zox_id(FPSDisplay));
    const entity label = zox_valid(display) ? zox_get_child_by_id(world, display, zox_id(FPSDisplay)) : 0;
    const int f = ++zox_tst_xr_fps_frames;
    zox_tst_progress(zox_tst_xr_fps_stage * 1000 + f);
    switch (zox_tst_xr_fps_stage) {
        case 0:
            if (zox_fps_display) {
                zox_tst_xr_fps_stage++;
                return 0;
            }
            zox_tst_xr_fps_toggle(world);
            return 0;
        case 1: {
            zox_tst_waiting = "the 3D fps display, low left, updating";
            if (!zox_valid(label) || !zox_has(label, Position3D)) {
                return f > 300;
            }
            zox_tst_xr_fps_3D = zox_has(display, Canvas3) && zox_get_link(world, display, FollowTargetLink) == xr_camera;
            const float4 rotation = zox_getv(xr_camera, Rotation3D);
            const float3 local = float4_rotate_float3(quaternion_inverse(rotation),
                float3_sub(zox_getv(label, Position3D), zox_getv(xr_camera, Position3D)));
            zox_tst_xr_fps_quadrant = local.x < -0.02f && local.y < -0.02f && local.z < -0.2f;
            zox_tst_xr_fps_text = zox_get(label, TextData)->length > 0;
            const double tick = zox_getv(label, FPSDisplayTicker);
            zox_tst_xr_fps_updates += tick > zox_tst_xr_fps_tick + 0.5;
            zox_tst_xr_fps_tick = tick;
            if ((zox_tst_xr_fps_quadrant && zox_tst_xr_fps_text && zox_tst_xr_fps_updates >= 2) || f > 600) {
                zox_tst_xr_fps_toggle(world);
            }
            return 0;
        }
        default:
            zox_tst_waiting = "the fps display gone";
            zox_tst_xr_fps_gone = !zox_valid(display) && !zox_fps_display;
            return zox_tst_xr_fps_gone || f > 120;
    }
}

void zox_tst_xr_fps_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_xr_fps_3D, "the fps display wasn't a 3D hud following the xr camera");
    zox_tst_check(zox_tst_xr_fps_quadrant, "the fps display wasn't in the view's bottom left");
    zox_tst_check(zox_tst_xr_fps_text, "the fps display had no text");
    zox_tst_check(zox_tst_xr_fps_updates >= 2, "the fps display updated [%i] times, not twice", zox_tst_xr_fps_updates);
    zox_tst_check(zox_tst_xr_fps_gone, "the fps display stayed with the setting off");
}

void zox_tsts_xr_fps(ecs* world) {
    zox_tst_add("xr_fps", zox_tst_xr_fps_ready, zox_tst_xr_fps_check, 120);
    zox_tst_set_setup("xr_fps", zox_tst_xr_sim_setup, 1);
}
