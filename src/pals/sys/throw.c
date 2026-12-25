// the ball a hand holds (its picked item's mesh) hidden while the one it throws is there and gone, then the next is seen
static void zoxball_hand_empty(ecs* world, entity user, float seconds) {
    const entity skeleton = get_skeleton(world, user);
    const entity hand = zox_valid(skeleton) ? zox_get_link(world, skeleton, HandBoneLink) : 0;
    const entity held = zox_valid(hand) ? zox_get_child_by_id(world, hand, zox_id(HeldAction)) : 0;
    if (zox_valid(held)) {
        zox_add(held, Invisible);
        zox_setv(held, ZoxballHandEmpty, seconds);
    }
}

void zoxball_hand_empty_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(ZoxballHandEmpty);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(ZoxballHandEmpty, left);
        left->value -= (float) zox_delta_time;
        if (left->value <= 0) {
            zox_remove(e, ZoxballHandEmpty);
            zox_remove(e, Invisible);
        }
    }
    zox_sys_on_end();
} zoxd_system(zoxball_hand_empty_system);

// a zoxball item used: a ball in its user's hand, thrown at the swing's mark (eve/_.c) and used up then; without an arm,
//  the frame after (its links are there then)
void item_zoxball_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Activate);
    zox_sys_in(Quantity);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Activate, active);
        zox_sys_i(Quantity, quantity);
        if (active->value != zox_dirty_active || !quantity->value) {
            continue;
        }
        const entity user = zox_get_parent(world, e);
        if (!zox_valid(user) || zox_has(user, Dead)) {
            continue;
        }
        spawn_zoxball(world, e, user, zoxball_hand(world, user));
        if (zox_valid(get_skeleton(world, user))) {
            skeleton_swing_begin(world, user, e, zox_current_time, zoxball_swing, zox_swing_throw, float3_zero);
            zoxball_hand_empty(world, user, zoxball_hand_time);
        }
    }
    zox_sys_on_end();
} zoxd_system(item_zoxball_system);

// kept in the hand through its windup; a swing cut short (another begun, a body rebuilt) throws it all the same
void zoxball_in_hand_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ClockDelta);
    zox_sys_out(ZoxballTime);
    zox_sys_out(Position3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(ZoxballTime, time);
        zox_sys_o(Position3D, position);
        time->value += physics_body_dt(ClockDelta_, i);
        const entity user = zox_get_link(world, e, ProjectileUser);
        if (!zox_valid(user) || zox_has(user, Dead)) {
            zox_delete(e);
            continue;
        }
        position->value = zoxball_hand(world, user);
        if (time->value > zoxball_swing || !zox_valid(get_skeleton(world, user))) {
            zoxball_throw(world, e, user, position->value);
        }
    }
    zox_sys_on_end();
} zoxd_system(zoxball_in_hand_system);
