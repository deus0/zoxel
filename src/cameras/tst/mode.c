// tst: camera_mode_switch, first/third-person switches retain each camera's own target and attachment
static entity zox_tst_camera_mode_target(ecs* world, float3 position) {
    const entity target = zox_new();
    zox_setv(target, Position3D, position);
    return target;
}

static entity zox_tst_camera_mode_attached(ecs* world, entity target) {
    const entity camera = zox_new();
    zox_setv(camera, CameraState, zox_camera_state_first_person);
    zox_set_parent(world, camera, target);
    zox_link(world, camera, CameraTarget, target);
    return camera;
}

void zox_tst_camera_mode_switch_check(ecs* world) {
    const entity first_target = zox_tst_camera_mode_target(world, (float3) { 2, 3, 4 });
    const entity second_target = zox_tst_camera_mode_target(world, (float3) { -5, 6, -7 });
    const entity first = zox_tst_camera_mode_attached(world, first_target);
    const entity second = zox_tst_camera_mode_attached(world, second_target);
    const entity head = zox_new();
    zox_set_parent(world, first, head);

    set_camera_mode(world, first, first_target, zox_camera_state_third_person);
    zox_tst_check(zox_getv(first, CameraState) == zox_camera_state_third_person, "the first camera isn't third person");
    zox_tst_check(zox_get_link(world, first, CameraTarget) == first_target,
        "third person orbits the head instead of its character target");
    zox_tst_check(zox_get_parent(world, first) == 0, "the orbit camera is still parented");
    zox_tst_check(zox_getv(first, OrbitDistance) == orbit_distance, "third person didn't initialize its orbit distance");

    set_camera_mode(world, second, second_target, zox_camera_state_third_person);
    zox_tst_check(zox_get_link(world, second, CameraTarget) == second_target,
        "switching a second camera lost its character target");
    zox_tst_check(zox_get_link(world, first, CameraTarget) == first_target && zox_get_parent(world, first) == 0,
        "switching a second camera changed the first camera's attachment");

    set_camera_mode(world, first, first_target, zox_camera_state_first_person);
    zox_tst_check(zox_getv(first, CameraState) == zox_camera_state_first_person, "the first camera didn't return to first person");
    zox_tst_check(zox_get_parent(world, first) == first_target, "first person didn't attach to its character");
    zox_tst_check(zox_get_link(world, first, CameraTarget) == first_target, "first person lost its character target");
    zox_tst_check(float3_equals(zox_getv(first, LocalPosition3D), camera_preset_first_person.position),
        "first person didn't restore its local offset");

    set_camera_mode(world, first, first_target, zox_camera_state_third_person);
    zox_tst_check(zox_get_link(world, first, CameraTarget) == first_target && zox_get_parent(world, first) == 0,
        "a repeated first-to-third-person switch lost its target");
}
