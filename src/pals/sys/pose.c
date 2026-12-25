// A ball's halves posed on it: tilted together about the ground under it (a wobble), the lid turned open on its back edge;
//  bright by its glow, which fades
#define zoxball_lid_angle 1.9f      // radians, wide open
#define zoxball_glow_fade 5.0f      // of it gone a second, about

static void zoxball_half_pose(ecs* world, entity half, float3 at, float4 rotation, float brightness) {
    if (!zox_valid(half) || !zox_has(half, LocalPosition3D)) {
        return;
    }
    zox_getm(half, LocalPosition3D)->value = at;
    zox_getm(half, LocalRotation3D)->value = rotation;
    if (zox_has(half, Brightness)) {
        zox_getm(half, Brightness)->value = brightness;
    }
}

void zoxball_pose_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZoxballOpen);
    zox_sys_in(ZoxballTilt);
    zox_sys_out(ZoxballGlow);
    const float3 ground = { 0, -zoxball_radius, 0 }, hinge = { 0, 0, -zoxball_radius };
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZoxballOpen, open);
        zox_sys_i(ZoxballTilt, tilt);
        zox_sys_o(ZoxballGlow, glow);
        glow->value *= expf(-zoxball_glow_fade * (float) zox_delta_time);
        const float4 over = quaternion_rotate(quaternion_from_axis_angle((float3) { 0, 0, 1 }, tilt->value.x),
            quaternion_from_axis_angle((float3) { 1, 0, 0 }, tilt->value.y));
        const float4 lid = quaternion_from_axis_angle((float3) { 1, 0, 0 }, -zoxball_lid_angle * open->value);
        const float3 base_at = float3_add(ground, float4_rotate_float3(over, float3_scale(ground, -1)));
        const float3 lid_middle = float3_add(hinge, float4_rotate_float3(lid, float3_scale(hinge, -1)));
        const float3 lid_at = float3_add(ground, float4_rotate_float3(over, float3_sub(lid_middle, ground)));
        const float brightness = 1 + glow->value;
        zoxball_half_pose(world, zox_get_link(world, e, ZoxballBase), base_at, over, brightness);
        zoxball_half_pose(world, zox_get_link(world, e, ZoxballLid), lid_at, quaternion_rotate(over, lid), brightness);
    }
    zox_sys_on_end();
} zoxd_system(zoxball_pose_system);
