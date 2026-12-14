// playing dead (PlayingDead, a character's state): added it falls onto its back and lies still, removed it gets up
//  - its movement locked (movement_lock_play_dead): no walking, turning or jumping, and no balance, so turned onto its
//    back it drops and lies there by its physics (its bounds turn with it)
//  - its skeleton limp (Limp: bones/sys/bodies.c) while it lies
//  - hooks: observe PlayingDead's add and remove beside these (VR's ghost, doc/modules/skills.md)
static inline float4 play_dead_back() {
    return quaternion_from_to((float3) { 0, 0, 1 }, (float3) { 0, 1, 0 });    // its front to the sky
}

static inline void play_dead_still(ecs* world, entity e) {
    if (zox_has(e, Velocity3D)) {
        zox_setv(e, Velocity3D, float3_zero);
    }
    if (zox_has(e, Omega3D)) {
        zox_setv(e, Omega3D, float3_zero);
    }
}

void on_playing_dead(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        movement_lock(world, e, movement_lock_play_dead);
        body_limp(world, e, 1);
        play_dead_still(world, e);
        zox_setv(e, Rotation3D, quaternion_rotate(zox_getv(e, Rotation3D), play_dead_back()));
    }
}

// upright, facing away from where its head lies (lying, its up is its facing's back), however it settled
static inline float4 play_dead_standing(float4 lying) {
    const float3 up = float4_rotate_float3(lying, (float3) { 0, 1, 0 });
    return quaternion_from_axis_angle((float3) { 0, 1, 0 }, atan2f(-up.x, -up.z));
}

// up off its back, raised by what its height is over its depth (standing, its bounds would be in the ground)
void on_stopped_playing_dead(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        movement_unlock(world, e, movement_lock_play_dead);
        body_limp(world, e, 0);
        play_dead_still(world, e);
        zox_setv(e, Rotation3D, play_dead_standing(zox_getv(e, Rotation3D)));
        const float3 bounds = zox_has(e, Bounds3D) ? zox_getv(e, Bounds3D) : float3_zero;
        float3 position = zox_getv(e, Position3D);
        position.y += float_max(0, bounds.y - bounds.z);
        zox_setv(e, Position3D, position);
    }
}
