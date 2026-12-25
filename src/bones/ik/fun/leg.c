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
