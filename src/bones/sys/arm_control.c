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
//  - speeding up, slowing and turning the upper body leans with it (MotionLean): the way its velocity changes, as a
//    body balances against the push of its feet; steady or standing it's upright again
//  - its planted feet (near bodies: ik/sys/feet.c) step by this phase, a leg lifting for the half cycle it swings ahead;
//    a walk begins with a step (walk_start_phase); feet left further apart lower the hips more (FeetDrop, there)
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
#define walk_steps_leg 0.55f         // metres: legs shorter than this step faster than swing_steps_max, as a small creature's
#define motion_trail_rate 10.0f      // a second: how closely MotionVelocity follows the body's
#define motion_lean_share 0.35f      // of the lean that balances its change of speed against gravity
#define motion_lean_most 0.15f       // 9 degrees
#define motion_lean_rate 9.0f        // how fast it eases there and back
#define motion_lean_fastest 0.3f    // radians a second: a view's on the head (a run's own lean comes and goes with it)

// steps a second at a speed: as many as its legs' stride takes, crouched shorter, running longer (leg 0: none to stride with)
static inline float walk_steps(float leg, float stride_angle, float speed, float crouch, float run) {
    const float stride = 2 * leg * sinf(stride_angle) * (1 - crouch * 0.3f) * (1 + walk_run_stride * run);
    if (stride <= 0.01f) {
        return swing_walk_speed;
    }
    const float most = swing_steps_max * sqrtf(fmaxf(1, walk_steps_leg / leg));
    return clampf(speed / stride, swing_steps_min, most);
}

// and as it sets off (blend, its SwingBlend, still under 1) up to twice that: its feet begin under it, half a stride
//  from where they'd be left behind; and quicker the more its feet hold it down (dropped, its FeetDrop of its leg: a body
//  turned back on its way leaves one far behind)
//  - no more than a quarter of a step a frame for it: on a slow one it went past where a foot lifts, which stayed behind
//    a whole cycle more, the hips down to it
static inline float walk_steps_now(float steps, float blend, float dropped, float delta) {
    const float quicker = steps * (2 - blend + 1.5f * clampf((dropped - 0.08f) / 0.1f, 0, 1));
    return fminf(quicker, fmaxf(steps, 0.25f / delta));
}

// where in the cycle a leg lifts to swing ahead (it lands half a cycle on)
static inline float walk_lift_phase(float sign) {
    return sign > 0 ? M_PI * 0.5f : M_PI * 1.5f;
}

// a walk's first step: the phase the leg already stepping is at, else the leg furthest behind its place lifts, else the
//  next to; waiting for the phase to come round to one the body left its planted feet behind
static float walk_start_phase(ecs* world, entity skeleton, const entity* bones, uint length, const float* signs, float3 way, float phase) {
    const float3 at = zox_getv(skeleton, Position3D);
    const float4 rotation = zox_getv(skeleton, Rotation3D);
    float behind = 0.02f;   // metres: less apart than this it's either's turn
    float start = cosf(phase) < 0 ? M_PI * 1.5f : M_PI * 0.5f;
    for (uint j = 0; j < length; j++) {
        if (!signs[j] || !zox_has(bones[j], FootPlant) || zox_getv(bones[j], IKWeight) < 0.5f) {
            continue;
        }
        const float step = zox_getv(bones[j], FootStep);
        if (step > 0) {
            return float_wrap(walk_lift_phase(signs[j]) + step * (float) M_PI, 2 * (float) M_PI);
        }
        const float3 place = float3_add(at, float4_rotate_float3(rotation, zox_getv(bones[j], BonePosition)));
        const float off = float3_dot(float3_sub(place, zox_getv(bones[j], FootPlant)), way);
        if (off > behind) {
            behind = off;
            start = walk_lift_phase(signs[j]);
        }
    }
    return start;
}

// the upper body's lean by how its velocity changes: ahead speeding up, back slowing, into a turn; velocity across the ground
static inline void motion_lean_step(MotionVelocity* trail, MotionLean* lean, float3 velocity, float still, float delta) {
    // how fast it changes, from how far behind it the trailing one is
    trail->value = float3_add(trail->value, float3_scale(float3_sub(velocity, trail->value), 1 - expf(-motion_trail_rate * delta)));
    float3 wanted = float3_scale(float3_sub(velocity, trail->value), motion_trail_rate / 9.8f * motion_lean_share * still);
    const float length = float3_length(wanted);
    if (length > motion_lean_most) {
        wanted = float3_scale(wanted, motion_lean_most / length);
    }
    float3 change = float3_scale(float3_sub(wanted, lean->value), 1 - expf(-motion_lean_rate * delta));
    const float changed = float3_length(change);
    if (changed > motion_lean_fastest * delta) {
        change = float3_scale(change, motion_lean_fastest * delta / changed);
    }
    lean->value = float3_add(lean->value, change);
    if (float3_length(lean->value) < 0.0005f) {
        lean->value = float3_zero;
    }
}

// the part of it its hands ask for: against what they pull at, bent down to what they reach (handling/sys/handling.c)
static float4 skeleton_handling_lean(ecs* world, entity skeleton) {
    const body_handling* handling = &zox_get(skeleton, Handling)->value;
    const float3 local = float4_rotate_float3(quaternion_inverse(zox_getv(skeleton, Rotation3D)), handling->lean);
    return quaternion_from_euler((float3) { handling->bend * handling_bend_lean + atanf(local.z), 0, -atanf(local.x) });
}

// a skeleton's upper body leaned by how it moves now: ahead running (RunBlend); the chest turns about the hips
//  (arm_control_system, ik/sys/spine.c), a first person head turns back by it (look_lean_now); and the way it speeds
//  up, slows or turns (MotionLean), or tips off balance (Balance)
static inline float4 skeleton_motion_lean(ecs* world, entity skeleton) {
    const float run = zox_has(skeleton, RunBlend) ? zox_getv(skeleton, RunBlend) : 0;
    float3 motion = zox_has(skeleton, MotionLean) ? zox_getv(skeleton, MotionLean) : float3_zero;
    if (zox_has(skeleton, Balance)) {
        motion = float3_add(motion, zox_get(skeleton, Balance)->value.lean);
    }
    float bend = 0;
    if (zox_has(skeleton, Handling)) {
        // against what its hands pull at, and bent down to what they reach (handling/sys/handling.c)
        const body_handling* handling = &zox_get(skeleton, Handling)->value;
        motion = float3_add(motion, handling->lean);
        bend = handling->bend * handling_bend_lean;
    }
    if (run <= 0 && bend <= 0 && float3_equals(motion, float3_zero)) {
        return quaternion_identity;
    }
    const float3 local = float4_rotate_float3(quaternion_inverse(zox_getv(skeleton, Rotation3D)), motion);
    return quaternion_from_euler((float3) { run * walk_run_lean + bend + atanf(local.z), 0, -atanf(local.x) });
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
static inline float walk_legs_drop(ecs* world, const entity* bones, const float* signs, uint length, float leg, const walk_motion* motion) {
    float reach = 0;
    for (uint j = 0; j < length; j++) {
        float upper, lower, thigh, knee, spread;
        if (signs[j] && zox_getv(bones[j], SwingState) && walk_leg_heights(world, bones[j], &upper, &lower)) {
            walk_leg_angles(zox_getv(bones[j], SwingAngle), signs[j], motion, 0,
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
    zox_sys_out(MotionVelocity);
    zox_sys_out(MotionLean);
    zox_sys_in(FeetDrop);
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
        zox_sys_o(MotionVelocity, trail);
        zox_sys_o(MotionLean, lean_by);
        zox_sys_i(FeetDrop, feet_drop);
        crouch->value += ((crouch_state->value ? 1.0f : 0.0f) - crouch->value) * crouch_t;
        if (crouch->value < 0.001f) {
            crouch->value = 0;
        }
        entity bones[zox_children_capacity];
        uint length = zox_get_children_by_id_recursive(world, e, bones, zox_children_capacity, zox_id(SwingState), 0);
        float leg = 0;              // hip to ankle at rest
        float stride_angle = 0;     // radians each way
        byte starting = 0;          // standing till now
        float3 places[walk_legs_max];
        byte legs = 0;
        for (uint j = 0; j < length; j++) {
            SwingState* swing = zox_getm(bones[j], SwingState);
            if (swing->value) {
                // NOTE: 1 is idle and 2 is moving
                starting |= state->value && swing->value == 1;
                swing->value = state->value + 1;
            }
            if (zox_has(bones[j], ThighBone) && legs < walk_legs_max) {
                places[legs++] = zox_getv(bones[j], BonePosition);
            }
            float upper, lower;
            if (!leg && zox_has(bones[j], ThighBone) && walk_leg_heights(world, bones[j], &upper, &lower)) {
                leg = upper + lower;
                stride_angle = zox_getv(bones[j], SwingAngle) * degrees_to_radians;
            }
        }
        float signs[zox_children_capacity];     // each leg's (walk_leg_sign), 0 not one
        byte leg_index = 0;
        for (uint j = 0; j < length; j++) {
            signs[j] = zox_has(bones[j], ThighBone) && leg_index < legs ? walk_leg_sign(places, legs, leg_index) : 0;
            leg_index += signs[j] != 0;
        }
        // the skeleton's timing
        blend->value += ((state->value ? 1.0f : 0.0f) - blend->value) * blend_t;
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
        const float3 across = { velocity.x, 0, velocity.z };
        motion_lean_step(trail, lean_by, across, 1 - air->value, delta);
        if (starting && blend->value < 0.5f) {
            phase->value = walk_start_phase(world, e, bones, length, signs, speed > 0.001f ? float3_scale(across, 1 / speed) : float3_zero, phase->value);
        }
        // at its pace from the first step (its size eases in, SwingBlend): its feet are on the ground
        const float steps = walk_steps(leg, stride_angle, speed, crouch->value, run->value);
        const float pace = state->value ? walk_steps_now(steps, blend->value, leg > 0 ? feet_drop->value / leg : 0, delta) :
            float_lerp(swing_idle_speed, swing_steps_min, blend->value);
        phase->value = float_wrap(phase->value + (float) M_PI * delta * pace, 2 * (float) M_PI);
        // its limbs on the swing (arm_swing.c), raised ones left be (SwingState 0: arm_raise.c, the ik); a landing
        //  crouches it a moment
        // crouching to jump: down to its takeoff, eased in
        float springing = 0;
        if (takeoff->value > 0) {
            springing = walk_takeoff_dip * float_smoothstep(1 - takeoff->value / walk_takeoff_ramp);
            takeoff->value = fmaxf(0, takeoff->value - delta);
        }
        const float rise = velocity.y / walk_air_rise_speed;
        walk_motion motion = { phase->value, blend->value, fminf(1, crouch->value + fmaxf(dip->value, springing) * (1 - air->value)),
            run->value, air->value, rise < -1 ? -1 : (rise > 1 ? 1 : rise),
            float_smoothstep((-velocity.y - walk_air_fall_from) / walk_air_fall_full), 0, 0, 0 };
        if (zox_has(e, Balance)) {
            const body_balance* balance = &zox_get(e, Balance)->value;
            const float tipped = float3_length(balance->tip);
            const float3 way = float4_rotate_float3(quaternion_inverse(zox_getv(e, Rotation3D)), balance->tip);
            motion.brace = balance->brace;
            motion.tip_side = tipped > 1e-4f ? way.x / tipped : 0;
            motion.tip_ahead = tipped > 1e-4f ? way.z / tipped : 0;
        }
        for (uint j = 0; j < length; j++) {
            if (zox_getv(bones[j], SwingState)) {
                walk_limb(world, bones[j], &motion, zox_has(bones[j], ThighBone), signs[j], follow_t);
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
        // one without legs has only what its hands do to lean it
        const byte handles = leg <= 0 && zox_has(e, Handling) && (zox_get(e, Handling)->value.bend > 0 || zox_get(e, Handling)->value.leans);
        if ((leg > 0 || handles) && zox_valid(root) && (!leaning || shifts)) {
            //  written in place, not deferred (zox_setv): a frame behind the legs it was most of a step at 10 fps
            const float drop = leg > 0 ? walk_legs_drop(world, bones, signs, length, leg, &motion) : 0;
            if (shifts) {
                // the walk's part of it: a crouch's and a landing's, standing in them, stay the view's
                walk_motion still = motion;
                still.blend = 0;
                bob->value = drop - walk_legs_drop(world, bones, signs, length, leg, &still);
                zox_getm(e, HipsShift)->value = (float3) { 0, -drop, 0 };
                continue;
            }
            // leaned (running) about the hips' pivot, the hips turned back upright
            const float4 lean = leg > 0 ? skeleton_motion_lean(world, e) : skeleton_handling_lean(world, e);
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
