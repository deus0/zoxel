void set_camera_free(
    ecs *world,
    entity e)
{
    // its character's look held: the body keeps its pose, to be seen from outside (bones LookHeld)
    const entity head = zox_get_parent(world, e);
    const entity skeleton = zox_valid(head) && zox_has(head, Bone) ? zox_get_link(world, head, SkeletonLink) : 0;
    if (zox_valid(skeleton)) {
        zox_set(skeleton, LookHeld, { zox_getv(e, LocalRotation3D) });
        zox_set(skeleton, LookHeldEye, { zox_getv(e, LocalPosition3D) });
    }
    float4 rotation = zox_getv(e, Rotation3D);
    float3 euler = quaternion_to_euler(rotation);
    zox_add(e, EulerOverride);
    zox_set(e, Euler, { euler });
    zox_set_parent(world, e, 0);
    if (zox_valid(zox_get_link(world, e, CameraFollowLink))) {
        zox_set_link(world, e, CameraFollowLink, 0);
    }
    if (local_mouse) {
        zox_setv(local_mouse, MouseLock, 0);
    }
    zox_add(e, CanRoam);
}

void attach_camera_to_character(
    ecs *world,
    entity e,
    entity character)
{
    if (zox_has(e, CanRoam)) {
        zox_remove(e, CanRoam);
    }
    if (!zox_valid(character)) {
        zox_loge("Invalid Character [attach_camera_to_character]");
        return;
    }
    float3 euler = (float3) { 0, 180, 0 };
    // Initial Linking
    zox_link(world, e, CharacterLink, character);
    zox_link(world, e, CameraTarget, character);
    zox_link(world, character, CameraLink, e);
    // reset using head bone
    zox_remove(e, EulerOverride);
    zox_setv(e, CameraState, zox_camera_state_first_person);
    zox_setv(e, Euler, euler);
    zox_setv(e, LocalRotation3D,
        quaternion_from_euler(float3_scale(euler, degreesToRadians)));
    // set_camera_locked(world, e, character);
    // TODO: Add CameraDirty to Character for headbone adjustment system
    entity skeleton = get_skeleton(world, character);
    if (zox_valid(skeleton)) {
        zox_add(skeleton, SkeletonDirty);
        if (zox_has(skeleton, LookHeld)) {
            zox_remove(skeleton, LookHeld);     // its look the camera's again
            zox_remove(skeleton, LookHeldEye);
        }
    }
    if (local_mouse) {
        zox_setv(local_mouse, MouseLock, 1);
    }
    zox_set_parent(world, e, character);
}

void free_roam_toggle_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZeviceButton);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZeviceButton, button);
        const entity player = get_input_action_player(world, e);
        const entity camera = zox_get_link(world, player, CameraLink);
        if (!devices_get_pressed_this_frame(button->value) || !zox_valid(camera)) {
            continue;
        }
        if (zox_getv(camera, CameraState) == zox_camera_state_free) {
            zox_remove(camera, Roaming);
            attach_camera_to_character(world, camera, zox_get_link(world, player, CharacterLink));
            zox_setv(camera, CameraState, zox_camera_state_first_person);
        } else {
            set_camera_free(world, camera);
            zox_setv(camera, CameraState, zox_camera_state_free);
        }
    }
    zox_sys_on_end();
} zoxd_system(free_roam_toggle_system);
