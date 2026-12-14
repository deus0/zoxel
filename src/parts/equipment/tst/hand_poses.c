#ifndef zox_module_universe
// tst: hand_poses, a dev tool: the right hand close up in poses, its fingers curled (bones/eve/finger.c), to look at
//  - bash bsh/tst.sh hand_poses, then tst/hand_poses/<n>_<pose>.bmp (the left hand is the right's mirror)
//  - at XR's Block Res (block_depth_limits.y: its body at depth 6), the body_views setup (a character of the player's
//    kind in the void), its views swapped for two cameras on the right hand (HandBoneLink): its palm's side on the left, its
//    outside on the right; each pose's curls on its fingers (hand_bone_curl)
//  - logs the hand's finger segments (FingerBone) by finger
#define zox_tst_hand_poses_count 10
#define zox_tst_hand_poses_settle 8     // frames a pose is held before its screenshot
typedef struct {
    const char* name;
    float curls[5];     // thumb, index, middle, ring, pinky
} zox_tst_hand_pose;
const zox_tst_hand_pose zox_tst_hand_poses[zox_tst_hand_poses_count] = {
    { "open", { 0, 0, 0, 0, 0 } },
    { "fist", { 1, 1, 1, 1, 1 } },
    { "point", { 1, 0, 1, 1, 1 } },
    { "pinch", { 0.6f, 0.6f, 0, 0, 0 } },
    { "thumbs_up", { 0, 1, 1, 1, 1 } },
    { "thumb", { 1, 0, 0, 0, 0 } },
    { "index", { 0, 1, 0, 0, 0 } },
    { "middle", { 0, 0, 1, 0, 0 } },
    { "ring", { 0, 0, 0, 1, 0 } },
    { "pinky", { 0, 0, 0, 0, 1 } } };
byte zox_tst_hand_poses_index = 0;
int zox_tst_hand_poses_frames = 0;

// two cameras close on the hand, on the palm and fingers' middle: its palm's side (the front, +z: fingers curl to it),
//  a little outside (the right's -x) and below; and its outside, the curls seen side on
entity zox_tst_hand_poses_cameras[2];
const float3 zox_tst_hand_poses_views[2] = { { -0.15f, -0.1f, 1 }, { -1, -0.1f, 0.15f } };

static void zox_tst_hand_poses_look(ecs* world, entity hand) {
    const float3 palm = float3_add(zox_getv(hand, Position3D), (float3) { 0, -0.08f, 0 });
    for (byte i = 0; i < 2; i++) {
        const float3 position = float3_add(palm, float3_scale(float3_normalize(zox_tst_hand_poses_views[i]), 0.3f));
        if (!zox_tst_hand_poses_cameras[i]) {
            zox_tst_hand_poses_cameras[i] = spawn_viewport_camera(world, main_app, position,
                camera_look_at(position, palm), 50, viewport_grid_cell(i, 2, 1));
            zox_setv(zox_tst_hand_poses_cameras[i], Color, ((color) { 96, 96, 96, 255 }));
        }
        zox_setv(zox_tst_hand_poses_cameras[i], Position3D, position);
        zox_setv(zox_tst_hand_poses_cameras[i], Rotation3D, camera_look_at(position, palm));
    }
}

// the hand's finger segments, counted by finger
static void zox_tst_hand_poses_log(ecs* world, entity bone, int* counts) {
    iter it = zox_children(world, bone);
    while (zox_children_next(it)) {
        for (int j = 0; j < it.count; j++) {
            if (zox_has(it.entities[j], FingerBone)) {
                counts[zox_getv(it.entities[j], ByteValue) % 5]++;
                zox_tst_hand_poses_log(world, it.entities[j], counts);
            }
        }
    }
}

byte zox_tst_hand_poses_ready(ecs* world) {
    if (zox_tst_body_views_stage < 3) {
        zox_tst_body_views_ready(world);
        return 0;
    }
    const entity character = zox_tst_body_views_character;
    if (!zox_valid(character)) {
        zox_tst_check(0, "the character is gone");
        return 1;
    }
    zox_setv(character, Position3D, zox_tst_body_views_spot);
    zox_setv(character, Rotation3D, quaternion_identity);
    if (zox_has(character, Velocity3D)) {
        zox_setv(character, Velocity3D, float3_zero);
    }
    for (int v = 0; v < zox_tst_body_views_count; v++) {
        if (zox_valid(zox_tst_body_views_cameras[v])) {
            zox_delete(zox_tst_body_views_cameras[v]);
            zox_tst_body_views_cameras[v] = 0;
        }
    }
    const entity skeleton = get_skeleton(world, character);
    const entity hand = zox_valid(skeleton) ? zox_get_link(world, skeleton, HandBoneLink) : 0;
    const entity active = zox_valid(skeleton) ? zox_get_link(world, skeleton, ActiveMesh) : 0;
    if (zox_getv(character, BodyDirty) != zox_generate_body_end || !zox_valid(hand) || !zox_valid(active) ||
        !is_skeleton_mesh_ready(world, active))
    {
        zox_tst_waiting = "the body to settle";
        return 0;
    }
    zox_tst_hand_poses_look(world, hand);
    zox_tst_progress(zox_tst_hand_poses_index * 1000 + zox_tst_hand_poses_frames);
    zox_tst_waiting = "the hand poses' screenshots";
    if (zox_tst_hand_poses_index >= zox_tst_hand_poses_count) {
        return !zox_screenshot_request[0];
    }
    if (!zox_tst_hand_poses_index && !zox_tst_hand_poses_frames) {
        int counts[5] = { 0 };
        zox_tst_hand_poses_log(world, hand, counts);
        zox_log("[tst] hand_poses: finger segments thumb [%i] index [%i] middle [%i] ring [%i] pinky [%i], bones [%i]",
            counts[0], counts[1], counts[2], counts[3], counts[4], zox_get(skeleton, BoneLinks)->length);
        zox_mkdirs(zox_tst_path("hand_poses"));
    }
    const zox_tst_hand_pose* pose = &zox_tst_hand_poses[zox_tst_hand_poses_index];
    hand_bone_curl(world, hand, pose->curls);
    zox_tst_hand_poses_frames++;
    if (zox_tst_hand_poses_frames == zox_tst_hand_poses_settle) {
        char name[128];
        snprintf(name, sizeof(name), "hand_poses/%02i_%s.bmp", zox_tst_hand_poses_index, pose->name);
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(name));
    } else if (zox_tst_hand_poses_frames > zox_tst_hand_poses_settle && !zox_screenshot_request[0]) {
        zox_tst_hand_poses_index++;
        zox_tst_hand_poses_frames = 0;
    }
    return 0;
}

void zox_tst_hand_poses_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_hand_poses_index == zox_tst_hand_poses_count, "only [%i] of [%i] poses shot",
        zox_tst_hand_poses_index, zox_tst_hand_poses_count);
}

// its body at the finest depth (parts/fun/depth.c), XR's
void zox_tst_hand_poses_setup() {
    block_depth_set(local_world, block_depth_limits.y);
}

void zox_tsts_hand_poses(ecs* world) {
    zox_tst_add("hand_poses", zox_tst_hand_poses_ready, zox_tst_hand_poses_check, 240);
    zox_tst_set_game("hand_poses");
    zox_tst_set_setup("hand_poses", zox_tst_hand_poses_setup, 1);
    zox_tst_set_tool("hand_poses");
}

#endif
