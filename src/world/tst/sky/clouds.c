// tool: sky_clouds, a picture of clouds over a whole realm looking up (bsh/tools/compare_backends.sh); their checks run on
//  the sky module's fixture (tst cloud_field: count, height, drift, wrap, seen looking up)
//  - clouds over the realm (src/sky): its children, high above, drifting with the wind
//  - the player lifted, its body hidden and looking up, the screen read, it logs
//    how much of a band above the middle is cloud (clearly brighter than its sky)
//  - run: bash bsh/tst.sh sky_clouds, add --1080p to see it at the game's size (no hud: tst.sh adds --nohud)
static uint zox_tst_clouds_passes;
static byte* zox_tst_sky_clouds_screen = NULL;
static int2 zox_tst_sky_clouds_size;
byte zox_tst_sky_clouds_ready(ecs* world) {
    if (!zox_tst_clouds_stage) {
        if (!zox_tst_player_spawn_ready(world)) {
            return 0;
        }
        const entity character = zox_tst_player_character(world);
        zox_tst_clouds_ground = zox_getv(character, Position3D).y;
        zox_tst_clouds_stage = 1;
        zox_tst_clouds_time = zox_current_time;
    }
    zox_tst_waiting = "clouds, then the sky's picture";
    const entity character = zox_tst_player_character(world);
    float3 position = zox_getv(character, Position3D);
    position.y = zox_tst_clouds_ground + 40;
    zox_setv(character, Position3D, position);
    zox_setv(character, Velocity3D, float3_zero);
    // the body hidden, the camera sits in its head (looking up saw the inside of its hat)
    zox_add(character, Invisible);
    // look up: the camera under the head bone is what mouse look pitches (controllers3/sys/rotation.c)
    const entity skeleton = get_skeleton(world, character);
    zox_tst_head_camera_pitch(world, skeleton, 0.5f);
    zox_tst_progress(zox_current_time - zox_tst_clouds_time);
    if (zox_tst_clouds_stage == 1) {
        const entity realm = zox_get_link(world, character, RealmLink);
        if (!zox_tst_cloud && !zox_tst_realm_clouds(world, realm, &zox_tst_cloud)) {
            return 0;
        }
        if (!zox_tst_cloud_start.y) {
            zox_tst_cloud_start = zox_getv(zox_tst_cloud, Position3D);
            zox_tst_clouds_time = zox_current_time;
        }
        if (float3_distance(zox_getv(zox_tst_cloud, Position3D), zox_tst_cloud_start) <= 1) {
            return 0;
        }
        zox_tst_clouds_passes = zox_tst_camera_render_passes;
        zox_tst_clouds_stage = 2;
        return 0;
    }
    if (zox_tst_clouds_stage == 2) {
        // the camera has to draw the clouds before the picture of them
        zox_tst_waiting = "the clouds drawn";
        if (zox_tst_camera_render_passes < zox_tst_clouds_passes + 3) {
            return 0;
        }
        zox_tst_clouds_stage = 3;
    }
    zox_tst_sky_clouds_screen = zox_tst_screen(&zox_tst_sky_clouds_size);
    return zox_tst_sky_clouds_screen != NULL;
}


void zox_tst_sky_clouds_check(ecs* world) {
    const entity character = zox_tst_player_character(world);
    const entity realm = zox_get_link(world, character, RealmLink);
    zox_tst_check(zox_has(realm, CloudCentre), "the realm has no clouds (no CloudCentre)");
    const int count = zox_tst_realm_clouds(world, realm, NULL);
    zox_tst_check(count >= clouds_count, "the realm has [%i] clouds, under [%i]", count, clouds_count);
    zox_tst_check(zox_valid(zox_tst_cloud), "no cloud to follow");
    if (!zox_valid(zox_tst_cloud)) {
        return;
    }
    const float3 now = zox_getv(zox_tst_cloud, Position3D);
    zox_tst_check(now.y > zox_tst_clouds_ground + 20, "a cloud is at [%.1f], the ground [%.1f]", now.y, zox_tst_clouds_ground);
    const float moved = float3_distance(now, zox_tst_cloud_start);
    zox_tst_check(moved > 1, "a cloud drifted [%.2f] in 3 seconds", moved);
    zox_tst_check(zox_tst_sky_clouds_screen != NULL, "no picture of the sky");
    if (!zox_tst_sky_clouds_screen) {
        return;
    }
    const float share = zox_tst_clouds_share(zox_tst_sky_clouds_screen, zox_tst_sky_clouds_size);
    zox_tst_check(share > 0.2f, "no cloud in the sky looking up, [%.2f%%] of the band", share);
    zox_log("[tst] [metric] sky_clouds [%.1f%%] of the sky band is cloud, [%i] clouds, drifted [%.1f]", share, count, moved);
    zox_tst_look("sky_clouds", zox_tst_sky_clouds_screen, zox_tst_sky_clouds_size);
    free(zox_tst_sky_clouds_screen);
    zox_tst_sky_clouds_screen = NULL;
}

void zox_tsts_zoxel_sky(ecs* world) {
    zox_tst_add("sky_clouds", zox_tst_sky_clouds_ready, zox_tst_sky_clouds_check, 120);
    zox_tst_set_args("sky_clouds", "--window 128x128");
    zox_tst_set_setup("sky_clouds", zox_tst_level_setup, 0);
    zox_tst_set_app("sky_clouds");
    zox_tst_set_tool("sky_clouds");
}
