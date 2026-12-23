// tst: orbit_drag, the orbit camera's look input on a small fixture (no world spawn)
//  - a player with a Device child; each case adds one child to the device, reads it, deletes it
//  - finger drag {50,0}: yaw turns by -50 * orbit_mouse; {0,50}: pitch by 50 * orbit_mouse
//  - mouse: same x, its y the other way; wheel of 1 zooms z by -orbit_wheel
//  - a Disabled device gives nothing
//  - orbit_follow_yaw: standing still returns the yaw given; running along -z with amount 1 returns 0
//  - run: bash bsh/tst.sh orbit_drag
entity zox_tst_od_player = 0;
entity zox_tst_od_device = 0;

byte zox_tst_orbit_drag_ready(ecs* world) {
    const entity player = zox_new();
    const entity device = zox_new();
    zox_add(device, Device);
    zox_set_parent_non_fragment(world, device, player);
    zox_tst_od_player = player;
    zox_tst_od_device = device;
    return 1;
}

// one child of the device for a case
static inline entity zox_tst_od_child(ecs* world) {
    const entity e = zox_new();
    zox_set_parent_non_fragment(world, e, zox_tst_od_device);
    return e;
}

// a right-finger swipe that passes touch_look_swiping: Finger, the right stick's type, a pressed pointer
static inline void zox_tst_od_finger(ecs* world, entity e, const int2 delta) {
    zox_add(e, Finger);
    zox_setv(e, DeviceButtonType, zox_device_stick_right);
    zox_setv(e, ZevicePointer, process_input_button(0, 1));
    zox_setv(e, ZevicePointerDelta, delta);
}

void zox_tst_orbit_drag_check(ecs* world) {
    const entity player = zox_tst_od_player;
    // finger drag {50,0}: yaw -50 * orbit_mouse, no pitch
    entity e = zox_tst_od_child(world);
    zox_tst_od_finger(world, e, ((int2) { 50, 0 }));
    float3 in = orbit_read_input(world, player);
    zox_tst_check(fabsf(in.x + 50 * orbit_mouse) < 1e-4f && fabsf(in.y) < 1e-6f,
        "finger drag {50,0} gave yaw [%.4f] pitch [%.4f]", in.x, in.y);
    zox_delete(e);
    // finger drag {0,50}: pitch 50 * orbit_mouse, no yaw
    e = zox_tst_od_child(world);
    zox_tst_od_finger(world, e, ((int2) { 0, 50 }));
    in = orbit_read_input(world, player);
    zox_tst_check(fabsf(in.y - 50 * orbit_mouse) < 1e-4f && fabsf(in.x) < 1e-6f,
        "finger drag {0,50} gave yaw [%.4f] pitch [%.4f]", in.x, in.y);
    zox_delete(e);
    // mouse {50,0}: the same x as the finger, no pitch
    e = zox_tst_od_child(world);
    zox_add(e, MousePointer);
    zox_setv(e, ZevicePointerDelta, ((int2) { 50, 0 }));
    in = orbit_read_input(world, player);
    zox_tst_check(fabsf(in.x + 50 * orbit_mouse) < 1e-4f && fabsf(in.y) < 1e-6f,
        "mouse {50,0} gave yaw [%.4f] pitch [%.4f]", in.x, in.y);
    zox_delete(e);
    // mouse {0,50}: its y the other way, pitch -50 * orbit_mouse
    e = zox_tst_od_child(world);
    zox_add(e, MousePointer);
    zox_setv(e, ZevicePointerDelta, ((int2) { 0, 50 }));
    in = orbit_read_input(world, player);
    zox_tst_check(fabsf(in.y + 50 * orbit_mouse) < 1e-4f && fabsf(in.x) < 1e-6f,
        "mouse {0,50} gave yaw [%.4f] pitch [%.4f]", in.x, in.y);
    zox_delete(e);
    // wheel of 1: zoom z by -orbit_wheel
    e = zox_tst_od_child(world);
    zox_setv(e, ZeviceWheel, ((int2) { 0, 1 }));
    in = orbit_read_input(world, player);
    zox_tst_check(fabsf(in.z + orbit_wheel) < 1e-4f && fabsf(in.x) < 1e-6f && fabsf(in.y) < 1e-6f,
        "wheel 1 gave yaw [%.4f] pitch [%.4f] zoom [%.4f]", in.x, in.y, in.z);
    zox_delete(e);
    // a Disabled device gives nothing
    zox_add(zox_tst_od_device, Disabled);
    e = zox_tst_od_child(world);
    zox_tst_od_finger(world, e, ((int2) { 50, 0 }));
    zox_setv(e, ZeviceWheel, ((int2) { 0, 1 }));
    in = orbit_read_input(world, player);
    zox_tst_check(in.x == 0 && in.y == 0 && in.z == 0,
        "a Disabled device gave yaw [%.4f] pitch [%.4f] zoom [%.4f]", in.x, in.y, in.z);
    zox_delete(e);
    zox_remove(zox_tst_od_device, Disabled);
    // orbit_follow_yaw: standing still keeps the yaw
    zox_tst_check(orbit_follow_yaw(0.7f, ((float3) { 0, 0, 0 }), 1) == 0.7f,
        "follow yaw standing gave [%.4f], not 0.7", orbit_follow_yaw(0.7f, ((float3) { 0, 0, 0 }), 1));
    // orbit_follow_yaw: running along -z turns the yaw to 0
    const float yaws = orbit_follow_yaw(0.7f, ((float3) { 0, 0, -1 }), 1);
    zox_tst_check(fabsf(yaws) < 1e-4f, "follow yaw running -z gave [%.4f], not 0", yaws);
}
