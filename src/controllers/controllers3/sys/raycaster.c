// A player's raycaster rides its head bone, at its eyes, in first and third person alike, so both reach and hit the same: the
//  camera's own ray began metres behind the body in third person, past the reach of its hands
//  - a body rebuilt carries it to its new head (parts/sys/bones.c)
//  - it looks up and down as the player does: first person as the camera on that head, on the crosshair; third person ahead,
//    up or down as the camera looks. A free camera leaves it as it was
void player3_raycaster_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Rotation3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Rotation3D, rotation);
        const entity raycaster = zox_get_link(world, e, RaycasterLink);
        const entity skeleton = get_skeleton(world, e);
        const entity head = zox_valid(skeleton) ? camera_view_bone(world, skeleton) : 0;
        if (!zox_valid(raycaster) || !zox_valid(head) || !head_has_eyes(world, head)) {
            continue;
        }
        if (zox_get_parent(world, raycaster) != head) {
            zox_set_parent(world, raycaster, head);
        }
        zox_getm(raycaster, LocalPosition3D)->value = head_camera_offset(world, skeleton, head);
        const entity camera = zox_get_link(world, e, CameraLink);
        if (!zox_valid(camera)) {
            continue;
        }
        const float3 view = { 0, 0, -1 };
        float3 look;    // on the head
        if (zox_get_parent(world, camera) == head && zox_has(camera, LocalRotation3D)) {
            look = float4_rotate_float3(zox_getv(camera, LocalRotation3D), view);
        } else if (zox_has(camera, XrCamera)) {
            look = float4_rotate_float3(quaternion_inverse(zox_getv(head, Rotation3D)), float4_rotate_float3(zox_getv(camera, Rotation3D), view));
        } else if (zox_getv(camera, CameraState) == zox_camera_state_third_person) {
            const float3 up = float4_rotate_float3(rotation->value, float3_up);
            const float rise = clampf(float3_dot(float4_rotate_float3(zox_getv(camera, Rotation3D), view), up), -1, 1);
            look = (float3) { 0, rise, sqrtf(1 - rise * rise) };
        } else {
            continue;
        }
        zox_getm(raycaster, LocalRotation3D)->value = quaternion_from_between_vectors((float3) { 0, 0, 1 }, look);
    }
    zox_sys_on_end();
} zoxd_system(player3_raycaster_system);
