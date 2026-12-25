// Tells the limbs to swing or not, and keeps the skeleton's swing timing, shared by all its limbs
//  - the skeleton's SwingPhase and SwingBlend advance here once, and its limbs are posed from them here too
//    (arm_swing.c), so both arms and legs stay in step (each limb kept its own phase, a raised arm fell out of step)
//  - phase accumulates, so changing speed never jumps the angle, SwingBlend eases idle <-> walking
//  - walking, a step a half cycle, as many as the body's speed over the stride (both legs swing their SwingAngle each
//    way: 2 L sin A) so the feet don't skate; a fixed pace slid them, slow and fast alike
//  - the body bobs over its stance foot: the root bone down by what the longer leg lost of its height (its thigh and
//    knee this frame), so that foot stays on the ground as the legs spread, highest as they pass (the head and a
//    first person camera with it, in step)
//  - crouching (CrouchState, eased into CrouchBlend) the knees bend (arm_swing.c) and the body goes down by what the
//    legs lost, the feet on the ground
//  - running (RunBlend: faster than walk_run_from legs a second, all by walk_run_full) the gait changes (arm_swing.c), the upper
//    body leans ahead (skeleton_motion_lean: the chest about the hips, the hips and legs upright) and the body rides
//    higher as the legs spread: both feet off the ground a moment each step
//  - in the air (AirBlend: up or down faster than walk_air_speed, held till it's on the ground again: Grounded, else
//    without one slow again) the legs and arms take its air pose (arm_swing.c), the body doesn't bob; falling it
//    sets its LandDip by its speed, landed that crouches it a moment, eased off
//  - about to jump (JumpCrouch, its seconds till it leaves the ground) it crouches, deepest as it springs
// TODO: Only signal the bones when WalkStateDirty
#define swing_idle_speed 0.1f   // half cycles per second
#define swing_walk_speed 1.8f   // without legs to stride with
#define swing_steps_min 1.2f    // steps a second walking, the most and least
#define swing_steps_max 4.0f
#define swing_blend_rate 5.0f   // how fast idle <-> walk eases
#define crouch_blend_rate 10.0f // how fast standing <-> crouched eases
#define swing_max_delta 0.1f
#define walk_run_from 4.4f           // legs a second (its speed over its leg's length): faster it runs
#define walk_run_full 6.0f
#define walk_run_lean (14 * degrees_to_radians)  // running, the upper body ahead
#define walk_run_flight 0.5f         // running, of the walk's drop as the legs spread: the feet off the ground
#define walk_air_speed 1.5f          // metres a second up or down: in the air (the feet too, ik/sys/feet.c)
#define walk_air_blend_rate 12.0f
#define walk_land_dip_most 0.7f      // of a crouch, landing at walk_land_dip_speed or faster
#define walk_land_dip_speed 9.0f     // metres a second down
#define walk_land_dip_rate 2.2f      // how fast it eases off
#define walk_takeoff_dip 0.45f       // of a crouch, about to jump: at its takeoff
#define walk_takeoff_ramp 0.1f       // seconds before its takeoff it crouches from

// a skeleton's upper body leaned by how it moves now: ahead running (RunBlend); the chest turns about the hips
//  (arm_control_system, ik/sys/spine.c), a first person head turns back by it (look_lean_now)
static inline float4 skeleton_motion_lean(ecs* world, entity skeleton) {
    const float run = zox_has(skeleton, RunBlend) ? zox_getv(skeleton, RunBlend) : 0;
    return run > 0 ? quaternion_from_euler((float3) { run * walk_run_lean, 0, 0 }) : quaternion_identity;
}

// a leg's thigh and shin heights at rest (the hip to the knee, the knee to the ankle: their pivots), 0 without both
static inline byte walk_leg_heights(ecs* world, entity thigh, float* upper, float* lower) {
    const entity shin = zox_get_child_by_id(world, thigh, zox_id(Bone));
    const entity foot = zox_valid(shin) ? zox_get_child_by_id(world, shin, zox_id(Bone)) : 0;
    if (!zox_valid(foot)) {
        return 0;
    }
    *upper = zox_getv(thigh, BonePosition).y - zox_getv(shin, BonePosition).y;
    *lower = zox_getv(shin, BonePosition).y - zox_getv(foot, BonePosition).y;
    return 1;
}

// how much lower a body stands over its longer leg in a motion, its thigh and knee as walk_limb puts them (arm_swing.c)
//  - running, less as the legs spread (its flight); in the air, none (its legs tuck under it)
static inline float walk_legs_drop(ecs* world, const entity* bones, uint length, float leg, const walk_motion* motion) {
    float reach = 0;
    for (uint j = 0; j < length; j++) {
        float upper, lower, thigh, knee, spread;
        if (zox_has(bones[j], ThighBone) && zox_getv(bones[j], SwingState) && walk_leg_heights(world, bones[j], &upper, &lower)) {
            walk_leg_angles(zox_getv(bones[j], SwingAngle), zox_getv(bones[j], LocalPosition3D).x, motion, 0,
                &thigh, &knee, &spread);
            reach = fmaxf(reach, upper * cosf(thigh * degrees_to_radians) + lower * cosf((thigh + knee) * degrees_to_radians));
        }
    }
    return (leg - (reach > 0 ? reach : leg)) * (1 - walk_run_flight * motion->run) * (1 - motion->air);
}

void arm_control_system(iter* it) {
    zox_sys_on_begin();
    const float delta = zox_delta_time < swing_max_delta ? zox_delta_time : swing_max_delta;
    const float blend_t = 1.0f - expf(-swing_blend_rate * delta);
    const float follow_t = 1.0f - expf(-walk_follow_rate * delta);
    const float crouch_t = 1.0f - expf(-crouch_blend_rate * delta);
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(WalkState);
    zox_sys_out(SwingPhase);
    zox_sys_out(SwingBlend);
    zox_sys_in(CrouchState);
    zox_sys_out(CrouchBlend);
    zox_sys_out(RunBlend);
    zox_sys_out(AirBlend);
    zox_sys_out(LandDip);
    zox_sys_out(JumpCrouch);
    zox_sys_out(WalkBob);
    const float air_t = 1.0f - expf(-walk_air_blend_rate * delta);
    const float dip_t = 1.0f - expf(-walk_land_dip_rate * delta);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(WalkState, state);
        zox_sys_o(SwingPhase, phase);
        zox_sys_o(SwingBlend, blend);
        zox_sys_i(CrouchState, crouch_state);
        zox_sys_o(CrouchBlend, crouch);
        zox_sys_o(RunBlend, run);
        zox_sys_o(AirBlend, air);
        zox_sys_o(LandDip, dip);
        zox_sys_o(JumpCrouch, takeoff);
        zox_sys_o(WalkBob, bob);
        crouch->value += ((crouch_state->value ? 1.0f : 0.0f) - crouch->value) * crouch_t;
        if (crouch->value < 0.001f) {
            crouch->value = 0;
        }
        entity bones[zox_children_capacity];
        uint length = zox_get_children_by_id_recursive(world, e, bones, zox_children_capacity, zox_id(SwingState), 0);
        float leg = 0;              // hip to ankle at rest
        float stride_angle = 0;     // radians each way
        for (uint j = 0; j < length; j++) {
            SwingState* swing = zox_getm(bones[j], SwingState);
            if (swing->value) {
                // NOTE: 1 is idle and 2 is moving
                swing->value = state->value + 1;
            }
            float upper, lower;
            if (!leg && zox_has(bones[j], ThighBone) && walk_leg_heights(world, bones[j], &upper, &lower)) {
                leg = upper + lower;
                stride_angle = zox_getv(bones[j], SwingAngle) * degrees_to_radians;
            }
        }
        // the skeleton's timing
        blend->value += ((state->value ? 1.0f : 0.0f) - blend->value) * blend_t;
        float steps = swing_walk_speed;
        const entity owner = zox_get_parent(world, e);
        const float3 velocity = zox_valid(owner) && zox_has(owner, Velocity3D) ? zox_getv(owner, Velocity3D) : float3_zero;
        const float speed = sqrtf(velocity.x * velocity.x + velocity.z * velocity.z);
        // running by its speed over its legs (any leg's length), not crouched; eased as its walk is, a run let go stood
        //  its lean up in 4 frames, the head and its view with it (tst skeleton_run_stop)
        const float run_target = leg > 0 ? float_smoothstep((speed / leg - walk_run_from) / (walk_run_full - walk_run_from)) * (1 - crouch->value) : 0;
        run->value += (run_target - run->value) * blend_t;
        if (run->value < 0.001f) {
            run->value = 0;
        }
        // in the air: fast up or down, held till it's grounded (or, with no ground to know, slow again)
        const byte has_ground = zox_valid(owner) && zox_has(owner, Grounded);
        const byte grounded = has_ground && zox_getv(owner, Grounded) == ground_state_grounded;
        const float air_target = fabsf(velocity.y) > walk_air_speed ? 1 : (grounded || !has_ground ? 0 : (air->value > 0.5f ? 1 : 0));
        air->value += (air_target - air->value) * air_t;
        if (air_target) {
            dip->value = fmaxf(dip->value, walk_land_dip_most * float_smoothstep(-velocity.y / walk_land_dip_speed));
        } else {
            dip->value -= dip->value * dip_t;
        }
        // crouched shorter, running longer
        const float stride = 2 * leg * sinf(stride_angle) * (1 - crouch->value * 0.3f) * (1 + walk_run_stride * run->value);
        if (stride > 0.01f) {
            steps = speed / stride;
            steps = steps < swing_steps_min ? swing_steps_min : (steps > swing_steps_max ? swing_steps_max : steps);
        }
        phase->value += M_PI * (swing_idle_speed + (steps - swing_idle_speed) * blend->value) * delta;
        if (phase->value > 2 * M_PI) {
            phase->value -= 2 * M_PI;
        }
        // its limbs on the swing (arm_swing.c), raised ones left be (SwingState 0: arm_raise.c, the ik); a landing
        //  crouches it a moment
        // crouching to jump: down to its takeoff, eased in
        float springing = 0;
        if (takeoff->value > 0) {
            springing = walk_takeoff_dip * float_smoothstep(1 - takeoff->value / walk_takeoff_ramp);
            takeoff->value = fmaxf(0, takeoff->value - delta);
        }
        const float rise = velocity.y / walk_air_rise_speed;
        const walk_motion motion = { phase->value, blend->value, fminf(1, crouch->value + fmaxf(dip->value, springing) * (1 - air->value)),
            run->value, air->value, rise < -1 ? -1 : (rise > 1 ? 1 : rise),
            float_smoothstep((-velocity.y - walk_air_fall_from) / walk_air_fall_full) };
        for (uint j = 0; j < length; j++) {
            if (zox_getv(bones[j], SwingState)) {
                walk_limb(world, bones[j], &motion, zox_has(bones[j], ThighBone), follow_t);
            }
        }
        // the body over its stance foot: down by what the longer leg (its foot the lower) lost of its height, its
        //  thigh and knee this frame (walk_legs_drop)
        const entity root = zox_get_child_by_id(world, e, zox_id(Bone));
        // a leaning body (sys/spine.c keeps the root's rest place, RestPosition3D, and places it): a first person one's
        //  drop goes into its HipsShift (spine_lean_system lowers the chest by it), XR's own body sets its HipsShift
        //  (lost when first person bodies leant, 2026-11-22: they never crouched or bobbed, tst crouch, walk_bob)
        const byte leaning = zox_valid(root) && zox_has(root, RestPosition3D);
        const byte shifts = leaning && zox_has(e, LookLean) && zox_has(e, HipsShift);
        bob->value = 0;
        if (leg > 0 && zox_valid(root) && (!leaning || shifts)) {
            //  written in place, not deferred (zox_setv): a frame behind the legs it was most of a step at 10 fps
            const float drop = walk_legs_drop(world, bones, length, leg, &motion);
            if (shifts) {
                // the walk's part of it: a crouch's and a landing's, standing in them, stay the view's
                walk_motion still = motion;
                still.blend = 0;
                bob->value = drop - walk_legs_drop(world, bones, length, leg, &still);
                zox_getm(e, HipsShift)->value = (float3) { 0, -drop, 0 };
                continue;
            }
            // leaned (running) about the hips' pivot, the hips turned back upright
            const float4 lean = skeleton_motion_lean(world, e);
            const entity hips = zox_get_child_by_id(world, root, zox_id(HipsBone));
            float3 local = zox_getv(root, BonePosition);
            if (zox_valid(hips)) {
                const float3 pivot = zox_getv(hips, LocalPosition3D);
                local = float3_add(local, float3_sub(pivot, float4_rotate_float3(lean, pivot)));
                zox_getm(root, LocalRotation3D)->value = lean;
                zox_getm(hips, LocalRotation3D)->value = quaternion_inverse(lean);
            }
            local.y -= drop;
            zox_getm(root, LocalPosition3D)->value = local;
        }
    }
    zox_sys_on_end();
} zoxd_system(arm_control_system);
