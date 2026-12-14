// play dead's rules, per skill (PlayDead) for its user: used, it starts or stops playing dead (PlayingDead); wanting
//  to move (MoveDirection, a player's input while locked) stops it, it gets up (eve/play_dead.c)
static inline byte play_dead_moved(ecs* world, entity user) {
    if (!zox_has(user, MoveDirection)) {
        return 0;
    }
    const float3 move = zox_getv(user, MoveDirection);
    return move.x || move.y || move.z;
}

void play_dead_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Activate);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Activate, active);
        const entity user = zox_get_parent(world, e);
        if (!zox_valid(user) || zox_has(user, Dead)) {
            continue;
        }
        const byte playing = zox_has(user, PlayingDead);
        if (active->value == zox_dirty_active && !playing) {
            zox_add(user, PlayingDead);
        } else if (playing && (active->value == zox_dirty_active || play_dead_moved(world, user))) {
            zox_remove(user, PlayingDead);
        }
    }
    zox_sys_on_end();
} zoxd_system(play_dead_system);
