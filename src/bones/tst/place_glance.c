// tst: place_glance, placing a block turns a bare skeleton's head part way to it, then back
//  - the head has no first person camera; the production head-look and transform systems run directly
//  - run: bash bsh/tst.sh place_glance

static byte zox_tst_place_glance_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_place_glance_check(ecs* world) {
    zox_tst_arm_skeleton_spawn(world, 0);
    zox_delete(zox_tst_arm_camera);
    const entity head = zox_tst_arm_head;
    const entity skeleton = zox_tst_arm_skeleton;
    const float3 point = float3_add(zox_getv(head, Position3D),
        float4_rotate_float3(zox_getv(zox_tst_arm_owner, Rotation3D), (float3) { 0.5f, -1.5f, 1.5f }));
    const float3 to = float3_normalize(float3_sub(point, zox_getv(head, Position3D)));
    const float before = float3_dot(float4_rotate_float3(zox_getv(head, Rotation3D), float3_forward), to);
    zox_setv(skeleton, SwingStart, zox_current_time);
    zox_setv(skeleton, SwingSpeed, 2);
    zox_setv(skeleton, SwingKind, zox_swing_place);
    zox_setv(skeleton, SwingTarget, point);
    const double previous_dt = zox_delta_time;
    zox_delta_time = 1;
    zox_run(world, zox_id(head_steady_system));
    zox_run(world, zox_id(transform3_children_system));
    const float turned = float3_dot(float4_rotate_float3(zox_getv(head, Rotation3D), float3_forward), to);
    zox_setv(skeleton, SwingStart, zox_current_time - 3);
    zox_run(world, zox_id(head_steady_system));
    zox_run(world, zox_id(transform3_children_system));
    zox_delta_time = previous_dt;
    const float after = 2 * acosf(float_min(1, fabsf(zox_getv(head, LocalRotation3D).w)));
    zox_log("[tst] place_glance: facing the point ahead [%.3f], turned [%.3f], after the turn left [%.3f] radians",
        before, turned, after);
    zox_tst_check(turned > before + 0.15f, "the head didn't turn to the place [%f of %f]", turned, before);
    zox_tst_check(after < 0.05f, "the head didn't look ahead again [%f]", after);
}

void zox_tsts_place_glance(ecs* world) {
    zox_tst_add("place_glance", zox_tst_place_glance_ready, zox_tst_place_glance_check, 30);
    zox_tst_set_setup("place_glance", NULL, 1);
}
