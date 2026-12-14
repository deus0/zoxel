// tst: dialogue_aim, in a dialogue the player's view aims at the middle of the speaker's head (bones/sys/head_look.c)
//  - in the void (zox_tst_void_setup): the player and a villager spawned 2.5 ahead, held there, no terrain or game
//  - an npc held 2.5 from the player, the player looks at it as a dialogue has it (look_at, its head's LookTarget), its body faced to it and its
//    camera level as dialogue_face_system has them
//  - settled: the camera's forward is at the npc's head's middle (look_point), within 2 degrees, its height off
//    under a tenth of the head's
//  - was: the head aimed from its neck (its pivot), the camera over it looked parallel, at the top of the head
//  - run: bash bsh/tst.sh dialogue_aim
byte zox_tst_daim_stage = 0;
int zox_tst_daim_frames = 0;
entity zox_tst_daim_npc = 0;
float3 zox_tst_daim_place;
float zox_tst_daim_angle = 180, zox_tst_daim_off = 1, zox_tst_daim_head = 0;

byte zox_tst_dialogue_aim_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    const entity character = zox_tst_player_character(world);
    const entity skeleton = get_skeleton(world, character);
    const entity head = zox_valid(skeleton) ? zox_get_link(world, skeleton, HeadBoneLink) : 0;
    const entity camera = zox_valid(head) ? zox_get_child_by_id(world, head, zox_id(Camera)) : 0;
    zox_tst_daim_frames++;
    zox_tst_progress(zox_tst_daim_stage * 1000 + zox_tst_daim_frames);
    if (zox_tst_daim_stage == 0) {
        zox_tst_waiting = "the void realm's humanoid";
        const entity humanoid = zox_tst_realm_humanoid(world, zox_tst_void_realm);
        if (!zox_valid(camera) || !zox_valid(humanoid)) {
            return zox_tst_daim_frames > 600;
        }
        zox_tst_daim_place = float3_add(zox_getv(character, Position3D), (float3) { 0.6f, 0, 2.4f });
        zox_tst_daim_npc = spawn_character3_npc(world, humanoid, zox_tst_void_realm, 0, 1, 0, 0, zox_tst_daim_place,
            quaternion_from_axis_angle(float3_up, M_PI), NULL);
        // no terrain to fall to, be in or aim at, as the void's player (controllers/tst/void_player.c)
        zox_add(zox_tst_daim_npc, DisableGravity);
        zox_remove(zox_tst_daim_npc, InsideBlock);
        zox_remove(zox_tst_daim_npc, RaycastRange);
        zox_remove(zox_tst_daim_npc, RaycastVoxelData);
        zox_tst_daim_stage = 1;
        zox_tst_daim_frames = 0;
        return 0;
    }
    if (zox_tst_daim_stage == 1) {
        zox_tst_waiting = "the npc's head";
        const entity s = get_skeleton(world, zox_tst_daim_npc);
        if (!zox_valid(s) || !zox_valid(zox_get_link(world, s, HeadBoneLink))) {
            return zox_tst_daim_frames > 600;
        }
        // both speakers look at each other, as a dialogue has them
        look_at(world, character, zox_tst_daim_npc);
        look_at(world, zox_tst_daim_npc, character);
        zox_tst_daim_stage = 2;
        zox_tst_daim_frames = 0;
        return 0;
    }
    zox_tst_waiting = "the player's head to turn to the npc's";
    // the npc held 2.5 ahead of the player, as close as a dialogue has them
    zox_setv(zox_tst_daim_npc, Position3D, zox_tst_daim_place);
    if (zox_has(zox_tst_daim_npc, Behaviour)) {
        zox_setv(zox_tst_daim_npc, Behaviour, zox_behaviour_idle);
    }
    if (zox_has(zox_tst_daim_npc, Velocity3D)) {
        zox_setv(zox_tst_daim_npc, Velocity3D, float3_zero);
    }
    // the body faced to the npc and the camera level, as dialogue_face_system has it in a dialogue
    const float3 toward = float3_sub(zox_getv(zox_tst_daim_npc, Position3D), zox_getv(character, Position3D));
    if (toward.x * toward.x + toward.z * toward.z > 0.0001f) {
        zox_setv(character, Rotation3D, quaternion_from_axis_angle(float3_up, atan2f(toward.x, toward.z)));
    }
    zox_setv(camera, LocalRotation3D, euler_to_quaternion((float3) { 0, is_camera_positive_z ? M_PI : 0, 0 }));
    const entity npc_head = zox_get_link(world, get_skeleton(world, zox_tst_daim_npc), HeadBoneLink);
    const float3 eye = zox_getv(camera, Position3D);
    const float3 to = float3_sub(look_point(world, zox_tst_daim_npc), eye);
    const float3 forward = float4_rotate_float3(zox_getv(camera, Rotation3D), (float3) { 0, 0, -1 });
    zox_tst_daim_angle = acosf(float_max(-1, float_min(1, float3_dot(float3_normalize(to), forward)))) * radians_to_degrees;
    // the view's height off the head's middle, at its distance
    const float along = float3_dot(to, forward);
    zox_tst_daim_off = float3_length(float3_sub(to, float3_scale(forward, along)));
    zox_tst_daim_head = zox_getv(npc_head, BoneSize).y * 2;
    // settled on it: on its middle 5 frames running, or 600 frames for the check to say how far off
    static int settled = 0;
    settled = zox_tst_daim_angle < 2 && zox_tst_daim_off < zox_tst_daim_head * 0.1f ? settled + 1 : 0;
    if (settled < 5 && zox_tst_daim_frames < 600) {
        return 0;
    }
    zox_tst_daim_stage = 3;
    return 1;
}

void zox_tst_dialogue_aim_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_daim_stage == 3, "stopped at stage [%i]", zox_tst_daim_stage);
    zox_log("[tst] [metric] dialogue_aim: the view [%.2f] degrees off the head's middle, [%.3f] off it, the head [%.3f] tall",
        zox_tst_daim_angle, zox_tst_daim_off, zox_tst_daim_head);
    zox_tst_check(zox_tst_daim_angle < 2, "the view is [%.2f] degrees off the npc's head's middle", zox_tst_daim_angle);
    zox_tst_check(zox_tst_daim_off < zox_tst_daim_head * 0.1f, "the view passes [%.3f] off the head's middle, its height [%.3f]",
        zox_tst_daim_off, zox_tst_daim_head);
}

void zox_tsts_dialogue_aim(ecs* world) {
    (void) world;
    zox_tst_add("dialogue_aim", zox_tst_dialogue_aim_ready, zox_tst_dialogue_aim_check, 60);
    zox_tst_set_setup("dialogue_aim", zox_tst_void_setup, 1);   // the player and an npc in the void, no game
}
