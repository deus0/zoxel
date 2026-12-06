// eases position and rotation towards a target's pose plus a target-local offset
#define follow_pose_speed 4.0f

void follow_pose_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity target = ecs_get_target(world, e, FollowTargetLink, 0);
        if (!zox_valid(target) || !zox_has(target, Position3D) || !zox_has(target, Rotation3D)) {
            continue;
        }
        const float4 rotation = zox_getv(target, Rotation3D);
        const float3 offset = zox_has(e, FollowOffset) ? zox_getv(e, FollowOffset) : float3_zero;
        const float3 position = float3_add(zox_getv(target, Position3D), float4_rotate_float3(rotation, offset));
        const float t = zox_delta_time <= 0 ? 1 : float_min(1, zox_delta_time * follow_pose_speed);
        zox_setv(e, Position3D, float3_lerp(zox_getv(e, Position3D), position, t));
        zox_setv(e, Rotation3D, quaternion_slerp(zox_getv(e, Rotation3D), rotation, t));
    }
    zox_sys_on_end();
} zoxd_system(follow_pose_system);
