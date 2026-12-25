// A leg as the skeleton built it: a thigh (ThighBone), its calf (the knee) and foot, each the one bone under the last
//  (hips -> thigh -> calf -> foot from parts/sys/character.c)
typedef struct {
    entity thigh;
    entity calf;
    entity foot;
} ik_leg;

static inline byte ik_leg_find(ecs* world, entity thigh, ik_leg* leg) {
    leg->thigh = thigh;
    leg->calf = zox_get_child_by_id(world, thigh, zox_id(Bone));
    leg->foot = zox_valid(leg->calf) ? zox_get_child_by_id(world, leg->calf, zox_id(Bone)) : 0;
    return zox_valid(leg->calf) && zox_valid(leg->foot);
}

// its length, thigh to calf to foot, from the bones as the hierarchy left them (all one frame's)
static inline float ik_leg_length(ecs* world, const ik_leg* leg) {
    const float3 calf = zox_getv(leg->calf, Position3D);
    return float3_distance(zox_getv(leg->thigh, Position3D), calf) + float3_distance(calf, zox_getv(leg->foot, Position3D));
}

// where a bone's put this frame, from its and its parents' local turns and places as they are now (the hierarchy hasn't
//  placed them yet): its body's bob and lean this frame are in it, last frame's left a foot off by what the body bobbed
static inline void skeleton_now_bone(ecs* world, const skeleton_now* now, entity skeleton, entity bone, float3* point, float4* rotation) {
    entity chain[10];
    byte length = 0;
    for (entity e = bone; zox_valid(e) && e != skeleton && length < 10; e = zox_get_parent(world, e)) {
        chain[length++] = e;
    }
    const float scale = zox_has(skeleton, Scale1) ? zox_getv(skeleton, Scale1) : 1;
    *point = now->now_position;
    *rotation = now->now_rotation;
    while (length) {
        const entity e = chain[--length];
        *point = float3_add(*point, float4_rotate_float3(*rotation, float3_scale(zox_getv(e, LocalPosition3D), scale)));
        *rotation = quaternion_rotate(*rotation, zox_getv(e, LocalRotation3D));
    }
}

// a leg's turns, each bone's on its parent, its foot's in the world too
typedef struct {
    float4 thigh;
    float4 calf;
    float4 foot;
    float4 foot_world;
} ik_leg_turns;

// what a leg's bent from: its hip, its hips' turn, its bones' lengths and rest lines, the way its knee bends and its
//  foot's wanted turn in the world
typedef struct {
    float3 hip;
    float4 hips;
    float upper, lower;
    float3 upper_rest, lower_rest;
    float3 pole;
    float4 foot;
} ik_leg_bend;

// a bone's turn within its joint's limits (joint_limit), as it is without one
static inline float4 bone_joint_limit(ecs* world, entity bone, float4 turn) {
    return zox_has(bone, JointAxis) ? joint_limit(turn, zox_getv(bone, JointAxis), zox_getv(bone, JointLimits), zox_getv(bone, JointCone)) : turn;
}

// the turns that put a leg's ankle at a point: its knee turned about the axis it hinges on (the thigh's turned about its
//  line to bring it round), its foot as wanted as far as its ankle bends
static inline ik_leg_turns ik_leg_solve(ecs* world, const ik_leg* leg, const ik_leg_bend* bend, float3 ankle) {
    ik_leg_turns turns;
    float3 knee, end;
    ik_two_bone(bend->hip, bend->upper, bend->lower, ankle, bend->pole, &knee, &end);
    const float4 from_hips = quaternion_inverse(bend->hips);
    const float3 side = float3_cross(bend->pole, float3_sub(end, bend->hip));
    const float3 hinge = zox_has(leg->calf, JointHinge) ? zox_getv(leg->calf, JointAxis) : (float3) { 1, 0, 0 };
    turns.thigh = ik_turn_to(bend->upper_rest, hinge, float4_rotate_float3(from_hips, float3_sub(knee, bend->hip)),
        float4_rotate_float3(from_hips, side));
    const float4 thigh_world = quaternion_rotate(bend->hips, turns.thigh);
    turns.calf = quaternion_from_to(bend->lower_rest, float4_rotate_float3(quaternion_inverse(thigh_world), float3_sub(end, knee)));
    const float4 calf_world = quaternion_rotate(thigh_world, turns.calf);
    turns.foot = bone_joint_limit(world, leg->foot, quaternion_rotate(quaternion_inverse(calf_world), bend->foot));
    turns.foot_world = quaternion_rotate(calf_world, turns.foot);
    return turns;
}

// where a foot's ankle goes for its sole to stay down where its ankle can't bend as far as wanted: it rolls up over its
//  toes (its shin leant far ahead) or back on its heel, the end of its part's box that's lower
static inline float3 ik_foot_roll_ankle(ecs* world, entity foot, float scale, float3 ankle, float3 up, float4 wanted, float4 turned) {
    const float3 ahead = { 0, 0, 1 };
    const float3 size = zox_getv(foot, BoneSize);
    const float ahead_up = float3_dot(float4_rotate_float3(turned, ahead), up) - float3_dot(float4_rotate_float3(wanted, ahead), up);
    float3 end = float3_sub(zox_getv(foot, BoneCentre), zox_getv(foot, BonePosition));
    end = float3_scale((float3) { end.x, end.y - size.y, end.z + (ahead_up < 0 ? size.z : -size.z) }, scale);
    return float3_add(ankle, float3_sub(float4_rotate_float3(wanted, end), float4_rotate_float3(turned, end)));
}
