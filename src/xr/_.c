/*
 * +------------------------------------------------------------------+
 * | Zox Module: XR                                                   |
 * |                                                                  |
 * |  Eyes - VR - Hands - Environments - OpenXR                       |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *  - XR is on (zox_xr_active, cameras/_.c) with a headset (zox_xr) or the simulator (--xr-sim); other modules
 *    branch on it at runtime, not #ifdef zox_xr
 *  - pre, ins: the xr camera (XrCamera) and controllers (XrController, a device a hand), spawned at boot while XR is on
 *  - the ui: huds spawns its menus as 3D lists (zox_huds3D), navigated and clicked by the controllers
 *  - the runtime (fun/runtime.c): a headset's (openxr/runtime.c) or the simulator's (sim/), one interface, so the
 *    frame, the controllers (aim and grip) and the eyes run through the same systems
 *  - fun: shared by both: the hands (the body's arms reach the controllers, bones/ik), free roam (the sticks move and turn it, the headset turns the head on top), an eye's render
 *  - culling: the xr camera's frustum is both eyes' views in one (fun/cull.c, FieldOfViewAngles), tst xr_frustum
 *  - openxr (zox_xr, Android): the session, eyes, swapchains, inputs, a headset's runtime (openxr/runtime.c)
 *  - sim: the simulator's runtime, both eyes side by side in the window, the head and sticks from the keyboard
 *  - shared maths in cameras (fun/projection_angles.c, free_roam.c), tested there (cameras/tst/xr.c); tst/cube.c is
 *    a standalone app (free roam among cubes), not part of the engine's build
 *  - plan: doc/plans/xr.md
 */
#ifdef zox_xr
#include "openxr/_.c"
#endif
#include "com/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "fun/_.c"
#include "sim/_.c"
#ifdef zox_xr
#include "openxr/runtime.c"

void module_dispose_xr(ecs *world, void *ctx) {
    xr_end();
}
#endif
#ifdef zox_tests
#include "tst/_.c"
#endif

// a headset draws two eyes at a high refresh rate, so its defaults are lighter than the desktop's (a saved
//  settings.cfg still wins): a shorter view, no grass animation, fewer npcs closer in
static inline void xr_lower_graphics_defaults() {
    terrain_lod_near = 2;
    terrain_lod_far = 4;
    render_distance_y = 2;
    zox_grass_animation = 0;
    character_spawn_rate_max = 2;
    character_spawn_distance = 1;
}

static void xr_players_ready_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity app = it->entities[i];
        if (!zox_xr_active) {
            continue;
        }
        xr_spawn_camera(world, app);
        xr_feed_devices(world, app);
        xr_systems_boot(world, app);
        zox_add(app, ScreenReady);
    }
}

static void process_launch_xr(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "xr"), argv)) {
            process_arguments_xr(world, argv, 3);
        }
    }
}

void import_xr(ecs* world) {
    zox_module(xr);
    spawn_launch_arg(world, zox_lookup(world, "xr"), "--xr-sim");
    zox_on_add(process_launch_xr, [none] args.ArgInvoke);
    zoxd_tag(XrController);
    zoxd_tag(SettingXRHeight);
    zoxd_byte(XrHand);
    add_hook_spawn_prefabs(zox_spawn_prefabs_xr);
    zox_on_add(xr_players_ready_event, [none] players.PlayersReady);
    zox_systems_xr_hands(world);
    zox_systems_xr_body(world);
    zox_systems_xr_scale(world);
    zox_systems_xr_runtime(world);
#ifdef zox_tests
    zox_tsts_xr(world);
#endif
#ifdef zox_xr
    zox_log("[XR] Engaged");
    zox_xr_active = 1;
    zox_huds3D = 1;
    xr_lower_graphics_defaults();
    xr_runtime_now = &xr_openxr_runtime;
    zox_module_dispose(module_dispose_xr);
#endif
}
