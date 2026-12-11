#ifndef zox_module_universe
// tst: head_camera, the first person camera sits at the face: screenshots looking down and up
//  (tst/head_down.bmp, tst/head_up.bmp) to look at, the head's own voxels shouldn't fill the view
//  - run: bash bsh/tst.sh head_camera (no hud: tst.sh adds --nohud)
byte zox_tst_head_camera_stage = 0;
double zox_tst_head_camera_time = 0;

// the player's first person camera pitched, as mouse look does (controllers3/sys/rotation.c)
static inline entity zox_tst_head_camera_look(ecs* world, float pitch) {
    return zox_tst_head_camera_pitch(world, get_skeleton(world, zox_tst_player_character(world)), pitch);
}

byte zox_tst_head_camera_ready(ecs* world) {
    if (!zox_tst_head_camera_stage) {
        if (!zox_tst_player_spawn_ready(world)) {
            return 0;
        }
        zox_tst_head_camera_stage = 1;
        zox_tst_head_camera_time = zox_current_time;
    }
    zox_tst_waiting = "the head camera screenshots";
    zox_tst_progress(zox_tst_head_camera_stage);
    if (zox_screenshot_request[0]) {
        return 0;
    }
    const float pitch = zox_tst_head_camera_stage <= 2 ? 1.2f : -1.2f;
    const entity camera = zox_tst_head_camera_look(world, pitch);
    // until the pitched camera holds still in the world (its head's look and its transform caught up), 3 frames, a
    //  1s cap
    static float4 last;
    static int still = 0;
    const float4 rotation = zox_valid(camera) ? zox_getv(camera, Rotation3D) : quaternion_identity;
    still = fabsf(float4_dot(rotation, last)) > 0.999999f ? still + 1 : 0;
    last = rotation;
    if (still < 3 && zox_current_time - zox_tst_head_camera_time < 1) {
        return 0;
    }
    still = 0;
    zox_tst_head_camera_time = zox_current_time;
    if (zox_tst_head_camera_stage == 1) {
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("head_down.bmp"));
    } else if (zox_tst_head_camera_stage == 3) {
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("head_up.bmp"));
    } else if (zox_tst_head_camera_stage == 4) {
        return 1;
    }
    zox_tst_head_camera_stage++;
    return 0;
}

void zox_tst_head_camera_check(ecs* world) {
    const entity character = zox_tst_player_character(world);
    const entity skeleton = get_skeleton(world, character);
    const entity head = zox_get_link(world, skeleton, HeadBoneLink);
    const entity camera = zox_get_link(world, character, CameraLink);
    const float3 hs = zox_getv(head, BoneSize), hp = zox_getv(head, Position3D), cp = zox_getv(camera, Position3D), cl = zox_getv(camera, LocalPosition3D);
    const float4 r = zox_getv(character, Rotation3D);
    zox_log("[tst] head size [%.3f %.3f %.3f] at [%.3f %.3f %.3f] camera local [%.3f %.3f %.3f] at [%.3f %.3f %.3f] parent [%s] rot [%.2f %.2f %.2f %.2f] scale [%.3f]", hs.x, hs.y, hs.z, hp.x, hp.y, hp.z, cl.x, cl.y, cl.z, cp.x, cp.y, cp.z, zox_getn(zox_get_parent(world, camera)), r.x, r.y, r.z, r.w, zox_getv(character, BlockScale));
    // the camera at the eyes: a little over the head's middle (head_camera_offset), not at its top
    const float3 centre = bone_centre_now(world, head);
    const float3 up = float4_rotate_float3(zox_getv(head, Rotation3D), float3_up);
    const float height = float3_dot(float3_sub(cp, centre), up) / hs.y;     // hs is half its height
    zox_log("[tst] head_camera: the camera [%.2f] of the head's half height over its middle", height);
    zox_tst_check(height > -0.1f && height < 0.4f, "the camera is [%.2f] of the head's half height over its middle, not at the eyes", height);
    zox_tst_check(zox_tst_clouds_share(zox_tst_path("head_down.bmp")) >= 0, "no screenshot looking down");
    zox_tst_check(zox_tst_clouds_share(zox_tst_path("head_up.bmp")) >= 0, "no screenshot looking up");
}

void zox_tsts_head_camera(ecs* world) {
    zox_tst_add("head_camera", zox_tst_head_camera_ready, zox_tst_head_camera_check, 120);
    zox_tst_set_setup("head_camera", zox_tst_level_setup, 0);
}
#endif
