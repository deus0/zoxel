// an observer on AttachDirty (a one-off event, removed here)
void camera_attach_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Target);
    for (int i = 0; i < it->count; i++) {
        zox_remove(it->entities[i], AttachDirty);
        zox_sys_e();
        zox_sys_i(Target, target);
        zox_setv(e, CameraState, zox_camera_state_first_person);
        zox_set_parent(world, e, target->value);
    }
}

// it lets go of its body (the game ends, a respawn): where it is now, or the body going would take it too
void camera_detach(ecs* world, entity camera) {
    zox_remove_parent(world, camera);
    if (zox_has(camera, LocalPosition3D)) {
        zox_remove(camera, LocalPosition3D);
    }
    if (zox_has(camera, LocalRotation3D)) {
        zox_remove(camera, LocalRotation3D);
    }
}
