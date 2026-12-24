// tst: arm_guard, an arm hangs and swings with the walk, raised to its guard only as its action needs it (sys/guard.c)
//  - the arm skeleton fixture (bones/tst/arm_skeleton.c) on a character with an action picked, its systems run directly
//    at 60 frames a second
//  - standing the hand hangs, walking the arm swings; a punch lands out at its hit, stays up guard_linger after its
//    swing, then eases down with no snap
//  - in battle it's up; an item held is up in its first person view, hanging without the camera on its head
//  - run: bash bsh/tst.sh arm_guard
#define zox_tst_arm_guard_turn 8.0f     // degrees a frame, the most easing down

typedef struct {
    float down;     // the hand under the shoulder, of the arm's reach
    float out;      // from it
    float swing;    // the shoulder's range about x, degrees
    float turn;     // its most in a frame, degrees
} zox_tst_arm_guard_pose;

static zox_tst_arm_guard_pose zox_tst_arm_guard_run(ecs* world, float seconds) {
    const entity shoulder = zox_tst_arm_shoulder;
    zox_tst_arm_guard_pose pose = { 0 };
    float low = 1000, high = -1000;
    zox_delta_time = 1.0 / 60;
    for (int i = 0; i < seconds * 60; i++) {
        const float4 was = zox_getv(shoulder, LocalRotation3D);
        zox_current_time += zox_delta_time;
        zox_run(world, zox_id(action_guard_system));
        zox_run(world, zox_id(arm_control_system));
        zox_run(world, zox_id(shoulder_raise_system));
        zox_run(world, zox_id(swing_ik_system));
        zox_run(world, zox_id(arm_ik_system));
        zox_run(world, zox_id(transform3_children_system));
        const float4 now = zox_getv(shoulder, LocalRotation3D);
        const float angle = zox_tst_skeleton_arms_swing(world, shoulder) * radians_to_degrees;
        low = fminf(low, angle);
        high = fmaxf(high, angle);
        pose.turn = fmaxf(pose.turn, 2 * acosf(fminf(1, fabsf(float4_dot(was, now)))) * radians_to_degrees);
    }
    ik_arm arm;
    if (ik_arm_find(world, shoulder, &arm)) {
        const float3 s = zox_getv(shoulder, Position3D), el = zox_getv(arm.bones[arm.length - 2], Position3D);
        const float3 h = zox_getv(arm.bones[arm.length - 1], Position3D);
        const float reach = float3_distance(s, el) + float3_distance(el, h);
        pose.down = (s.y - h.y) / reach;
        pose.out = float3_distance(s, h) / reach;
    }
    pose.swing = high - low;
    zox_log("[tst] arm_guard [%.2f]s: down [%.2f] out [%.2f] of reach, swung [%.1f], most a frame [%.1f]", seconds, pose.down,
        pose.out, pose.swing, pose.turn);
    return pose;
}

static byte zox_tst_arm_guard_ready(ecs* world) {
    const double time = zox_current_time, delta = zox_delta_time;
    const entity character = zox_new();
    zox_setv(character, Position3D, float3_zero);
    zox_setv(character, Rotation3D, quaternion_identity);
    zox_setv(character, CombatState, zox_combat_peace);
    zox_setv(character, ActiveAction, zox_new());
    zox_add(character, Character);
    zox_add(character, SkeletonOwner);
    const entity skeleton = zox_tst_arm_skeleton_spawn(world, character);

    zox_tst_arm_guard_run(world, 2);    // the fixture's starts raised
    zox_tst_arm_guard_pose pose = zox_tst_arm_guard_run(world, 1);
    zox_tst_check(pose.down > 0.9f, "standing the arm doesn't hang, the hand [%.2f] of its reach down", pose.down);
    zox_setv(skeleton, WalkState, 1);
    pose = zox_tst_arm_guard_run(world, 3);
    zox_tst_check(pose.swing > 35, "walking the arm swings [%.1f] degrees", pose.swing);
    zox_setv(skeleton, WalkState, 0);

    skeleton_swing_begin(world, character, 0, zox_current_time, 0.5f, zox_swing_punch, float3_zero);
    pose = zox_tst_arm_guard_run(world, 0.27f);
    zox_tst_check(pose.out > 0.9f && pose.down < 0.5f, "at a punch's hit the arm isn't out [%.2f], [%.2f] down", pose.out, pose.down);
    pose = zox_tst_arm_guard_run(world, 0.2f + guard_linger);
    zox_tst_check(pose.down < 0.5f, "just after a punch the arm isn't up, [%.2f] down", pose.down);
    pose = zox_tst_arm_guard_run(world, 1.5f);
    zox_tst_check(pose.down > 0.9f, "a while after a punch the arm is still up, [%.2f] down", pose.down);
    zox_tst_check(pose.turn < zox_tst_arm_guard_turn, "lowered, the arm turned [%.1f] degrees in a frame", pose.turn);

    zox_setv(character, CombatState, zox_combat_battle);
    pose = zox_tst_arm_guard_run(world, 1);
    zox_tst_check(pose.down < 0.5f, "in battle the arm isn't up, [%.2f] down", pose.down);
    zox_setv(character, CombatState, zox_combat_peace);
    zox_add(skeleton, HoldingItem);
    pose = zox_tst_arm_guard_run(world, 3);
    zox_tst_check(pose.down < 0.5f, "in first person a held item isn't up in view, [%.2f] down", pose.down);
    zox_delete(zox_tst_arm_camera);
    pose = zox_tst_arm_guard_run(world, 3);
    zox_tst_check(pose.down > 0.7f, "seen from outside the arm holding an item doesn't hang, [%.2f] down", pose.down);

    zox_delete(character);
    zox_current_time = time;
    zox_delta_time = delta;
    return 1;
}
