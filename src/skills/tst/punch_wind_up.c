// tst: punch_wind_up, the punch is instant: the press starts the arm's swing, its windup is animation, and it only
//  damages at the swing's hit (skills/eve/melee_hit.c, on the hit mark), not before (it began at the hit: the pull
//  back after contact looked like a pat; then a warmup timed the hit, a frame or two after the fist)
//  - a user with the arm skeleton (bones/tst/arm_skeleton.c: no game, realm or body meshes), its arm raised (as
//    holding the punch), a melee skill on it (prefab_skill_melee) slowed (a 3s swing) and begun (ActivateBegin, as
//    its key does), and a resource stat that pays for one activation
//  - the swing starts at the press, over the skill's swing time (SwingTime, its attack speed), a punch, of that skill
//  - before the hit the hand is pulled back in (of the arm's reach, the guard's out 0.85), no hit yet; at the hit
//    one hit, at the hit mark's time (within a frame or two); the real pose systems sampled at that mark check the hand out
//  - the body turns away winding up, into the strike (SpineTwist): the shoulder goes forward, the first person
//    camera (on the head, turned back by it) holds still
//  - run: bash bsh/tst.sh punch_wind_up
#define zox_tst_wind_seconds 3.0   // the swing slowed, so slow frames still land in the wind up
byte zox_tst_wind_stage = 0;
double zox_tst_wind_at = 0;
entity zox_tst_wind_skill = 0;
static entity zox_tst_wind_resource;
byte zox_tst_wind_swung = 0;        // the swing started at the press, of the skill, a punch
double zox_tst_wind_swing_start = 0;
float zox_tst_wind_swing_speed = 0;
entity zox_tst_wind_user = 0;
uint zox_tst_wind_hits_from = 0;    // the hits before the press
int zox_tst_wind_hits_early = 0;    // hits before the hit mark
int zox_tst_wind_hits = 0;          // after it
double zox_tst_wind_hit_late = -1;  // the hit after its mark's time, seconds
double zox_tst_wind_frame_at = 0;
double zox_tst_wind_last_frame = 0;
double zox_tst_wind_hit_frames = 0;
float zox_tst_wind_pulled = 1;      // the hand's least reach before the hit
float zox_tst_wind_hit_out = 0;     // its most just after the hit
int zox_tst_wind_samples = 0;       // frames before the hit
float zox_tst_wind_shoulder_back = 1000;    // the shoulder's least forward (the skeleton's +z) wound up
float zox_tst_wind_shoulder_out = -1000;    // its most at the strike, turned into it
float zox_tst_wind_shoulder_side = 0;       // its side (x), the twist's lever
float4 zox_tst_wind_camera_from;
float zox_tst_wind_camera_turn = 0;         // the camera's most turn (radians) through the punch

static float zox_tst_wind_out(ecs* world, entity shoulder) {
    ik_arm arm;
    if (!ik_arm_find(world, shoulder, &arm)) {
        return 0;
    }
    const float3 s = zox_getv(shoulder, Position3D);
    const float3 el = zox_getv(arm.bones[arm.length - 2], Position3D);
    const float3 h = zox_getv(arm.bones[arm.length - 1], Position3D);
    return float3_distance(s, h) / (float3_distance(s, el) + float3_distance(el, h));
}

// the shoulder in the skeleton's space (the body turned: its twist moves it)
static float3 zox_tst_wind_shoulder(ecs* world, entity skeleton, entity shoulder) {
    return float4_rotate_float3(quaternion_inverse(zox_getv(skeleton, Rotation3D)),
        float3_sub(zox_getv(shoulder, Position3D), zox_getv(skeleton, Position3D)));
}

byte zox_tst_punch_wind_up_ready(ecs* world) {
    if (!zox_tst_wind_user) {
        // the skill's user: a place, a rotation and the raycast a melee skill reads
        zox_tst_wind_user = zox_new();
        zox_setv(zox_tst_wind_user, Position3D, float3_zero);
        zox_setv(zox_tst_wind_user, Rotation3D, quaternion_identity);
        zox_set(zox_tst_wind_user, RaycastVoxelData, { 0 });
        zox_tst_arm_skeleton_spawn(world, zox_tst_wind_user);
        // its ik weighed in by the guard as a generated body's is (parts/sys/bones.c), not preset
        zox_setv(zox_tst_arm_shoulder, IKWeight, 0);
        return 0;
    }
    const entity character = zox_tst_wind_user;
    const entity skeleton = zox_get_link(world, character, SkeletonLink);
    const entity shoulder = zox_valid(skeleton) ? zox_get_link(world, skeleton, ShoulderBoneLink) : 0;
    if (!zox_valid(shoulder)) {
        zox_tst_waiting = "the right arm";
        return 0;
    }
    if (!zox_tst_wind_skill) {
        const entity resource = zox_new();
        zox_make_prefab(resource);
        zox_setv(resource, StatValue, 0);
        zox_tst_wind_resource = spawn_stat_state(world, character, resource, 4, 4);
        zox_tst_wind_skill = spawn_user_skill(world, character, prefab_skill_melee);
        zox_set_link(world, zox_tst_wind_skill, SkillResource, resource);
        zox_setv(zox_tst_wind_skill, SkillCost, 3);
        zox_tst_waiting = "the punch skill";
        return 0;
    }
    if (!zox_tst_wind_at) {
        zox_tst_wind_at = zox_current_time;
    }
    zox_getm(skeleton, RaiseShoulder)->value = 1;
    const entity skill = zox_tst_wind_skill;
    const double t = zox_current_time - zox_tst_wind_at;
    zox_tst_progress(zox_tst_wind_stage * 1000 + t * 10);
    if (zox_tst_wind_stage == 0) {
        zox_tst_waiting = "the guard";
        // the arm raised to its guard (swing_ik_system's weight in), not a time
        if (zox_getv(shoulder, IKWeight) >= 0.999f) {
            zox_setv(skill, SwingTime, zox_tst_wind_seconds);
            zox_setv(skill, ActivateBegin, zox_dirty_trigger);
            zox_tst_wind_hits_from = zox_melee_hits;
            zox_tst_wind_at = zox_current_time;
            zox_tst_wind_stage = 1;
        }
        return 0;
    }
    if (zox_current_time - zox_tst_wind_at > zox_tst_wind_seconds + 3) {
        return 1;   // the checks say what didn't happen
    }
    const double swing_start = zox_getv(skeleton, SwingStart);
    if (zox_tst_wind_stage == 1) {
        zox_tst_waiting = "the swing";
        if (swing_start >= zox_tst_wind_at && zox_getv(skeleton, SwingAction) == skill) {
            zox_tst_wind_swung = zox_getv(skeleton, SwingKind) == zox_swing_punch;
            zox_tst_wind_swing_start = swing_start;
            zox_tst_wind_swing_speed = zox_getv(skeleton, SwingSpeed);
            zox_tst_wind_frame_at = zox_current_time;
            zox_tst_wind_last_frame = 0;
            zox_tst_wind_stage = 2;
            zox_tst_wind_camera_from = zox_getv(zox_tst_head_camera(world, skeleton), Rotation3D);
            zox_tst_wind_shoulder_side = fabsf(zox_tst_wind_shoulder(world, skeleton, shoulder).x);
        }
        return 0;
    }
    const float out = zox_tst_wind_out(world, shoulder);
    const float forward = zox_tst_wind_shoulder(world, skeleton, shoulder).z;
    const entity camera = zox_tst_head_camera(world, skeleton);
    if (zox_valid(camera)) {
        const float d = fabsf(float4_dot(zox_tst_wind_camera_from, zox_getv(camera, Rotation3D)));
        const float turn = 2 * acosf(d > 1 ? 1 : d);
        if (turn > zox_tst_wind_camera_turn) {
            zox_tst_wind_camera_turn = turn;
        }
    }
    const double hit_at = zox_tst_wind_swing_start + 0.5 * zox_tst_wind_swing_speed;   // the punch's hit mark
    const double frame_time = zox_current_time - zox_tst_wind_frame_at;
    const double previous_frame = zox_tst_wind_last_frame;
    zox_tst_wind_frame_at = zox_current_time;
    zox_tst_wind_last_frame = frame_time;
    const int hits = (int) (zox_melee_hits - zox_tst_wind_hits_from);
    if (zox_current_time < hit_at) {
        zox_tst_waiting = "the hit";
        zox_tst_wind_hits_early = hits;
        zox_tst_wind_samples++;
        if (out < zox_tst_wind_pulled) {
            zox_tst_wind_pulled = out;
        }
        if (forward < zox_tst_wind_shoulder_back) {
            zox_tst_wind_shoulder_back = forward;
        }
        return 0;
    }
    // just after the hit: the strike holds out a moment
    zox_tst_waiting = "the strike";
    zox_tst_wind_hits = hits;
    if (hits && zox_tst_wind_hit_late < 0) {
        zox_tst_wind_hit_late = zox_melee_hit_time - hit_at;
        zox_tst_wind_hit_frames = previous_frame + frame_time;
    }
    if (out > zox_tst_wind_hit_out) {
        zox_tst_wind_hit_out = out;
    }
    if (forward > zox_tst_wind_shoulder_out) {
        zox_tst_wind_shoulder_out = forward;
    }
    return zox_current_time - hit_at > 0.3;
}

void zox_tst_punch_wind_up_check(ecs* world) {
    const entity character = zox_tst_wind_user;
    const entity skeleton = zox_valid(character) ? zox_get_link(world, character, SkeletonLink) : 0;
    const entity shoulder = zox_valid(skeleton) ? zox_get_link(world, skeleton, ShoulderBoneLink) : 0;
    if (zox_valid(shoulder) && zox_tst_wind_swing_speed > 0) {
        zox_setv(skeleton, SwingStart, zox_current_time - 0.5 * zox_tst_wind_swing_speed);
        zox_run(world, zox_id(swing_ik_system));
        zox_run(world, zox_id(arm_ik_system));
        zox_run(world, zox_id(transform3_children_system));
        zox_tst_wind_hit_out = float_max(zox_tst_wind_hit_out, zox_tst_wind_out(world, shoulder));
    }
    const entity skill = zox_tst_wind_skill;
    const float expected = zox_valid(skill) ? zox_getv(skill, SwingTime) : 0;
    zox_log("[tst] punch_wind_up: swung at the press [%i] over [%.3f]s of [%.3f], pulled in [%.3f] over [%i] frames, hit out [%.3f]",
        zox_tst_wind_swung, zox_tst_wind_swing_speed, expected, zox_tst_wind_pulled, zox_tst_wind_samples, zox_tst_wind_hit_out);
    zox_log("[tst] punch_wind_up: hits before the hit [%i], after [%i], [%.3f]s after its mark", zox_tst_wind_hits_early,
        zox_tst_wind_hits, zox_tst_wind_hit_late);
    zox_tst_check(zox_valid(skill), "the character has no punch skill");
    zox_tst_check(zox_getv(zox_tst_wind_resource, StatValue) == 1, "the punch did not spend exactly 3 resource");
    zox_tst_check(zox_tst_wind_stage >= 2, "the punch never swung");
    zox_tst_check(zox_tst_wind_swung, "the swing at the press isn't a punch");
    zox_tst_check(fabsf(zox_tst_wind_swing_speed - expected) < 0.001f, "the swing isn't over the skill's swing time [%f of %f]", zox_tst_wind_swing_speed, expected);
    zox_tst_check(zox_tst_wind_hits_early == 0, "it hit [%i] times before the swing's hit", zox_tst_wind_hits_early);
    zox_tst_check(zox_tst_wind_hits == 1, "it hit [%i] times at the swing's hit, not once", zox_tst_wind_hits);
    zox_tst_check(zox_tst_wind_hit_late >= 0 && zox_tst_wind_hit_late < float_max(0.1, zox_tst_wind_hit_frames),
        "the hit landed [%f]s from its mark, over two frames [%f]", zox_tst_wind_hit_late, zox_tst_wind_hit_frames);
    zox_tst_check(zox_tst_wind_pulled < 0.75f, "the hand didn't wind back before the hit [%f]", zox_tst_wind_pulled);
    zox_tst_check(zox_tst_wind_hit_out > 0.9f, "the hand wasn't out at the hit [%f]", zox_tst_wind_hit_out);
    // turned away then into it: the twists (-0.35 to 0.3 radians) move the shoulder ~0.6 of its side forward
    const float turned = zox_tst_wind_shoulder_out - zox_tst_wind_shoulder_back;
    zox_log("[tst] punch_wind_up: the shoulder went forward [%.3f] (its side [%.3f]), the camera turned [%.3f]",
        turned, zox_tst_wind_shoulder_side, zox_tst_wind_camera_turn);
    zox_tst_check(turned > 0.3f * zox_tst_wind_shoulder_side, "the body didn't turn into the punch [%f of %f]", turned, zox_tst_wind_shoulder_side);
    zox_tst_check(zox_tst_wind_camera_turn < 0.03f, "the first person camera turned with the body [%f]", zox_tst_wind_camera_turn);
}

void zox_tsts_punch_wind_up(ecs* world) {
    zox_tst_add("punch_wind_up", zox_tst_punch_wind_up_ready, zox_tst_punch_wind_up_check, 30);
    zox_tst_set_setup("punch_wind_up", NULL, 1);
}
