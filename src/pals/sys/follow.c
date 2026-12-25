// A pal out follows its owner: to its place by them (pal_place), a walk near, a run behind, still once it's there
//  - ai moves it (rotate_towards, move_forward: its hops up steps too); this aims it, and only out of a fight
//  - what it can't walk round (a wall, a drop, water) or fell too far behind for, it skips: gone from there and out again
//    by its owner (pal_blink), a fight left if its owner did; no room by them, it's called in
//  - an owner who dies calls them all in
#define pal_stuck_speed 0.25f   // moving slower than this with somewhere to be, it's stuck

static void pal_blink(ecs* world, entity e, entity character, float3 at) {
    float3 spot;
    if (!pal_clear_spot(world, character, e, &spot)) {
        pal_dismiss(world, e);
        return;
    }
    zoxball_sparks(world, at, zoxball_kind_color, 8, 1.2f, 0.3f);
    pal_hold(world, e);
    pal_leave_combat(world, e);
    pal_bring_out(world, e, zoxball_hand(world, character), spot);
}

void pal_follow_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Velocity3D);
    zox_sys_in(Behaviour);
    zox_sys_out(TargetPosition);
    zox_sys_out(MoveSpeed);
    zox_sys_out(MoveToBuffer);
    zox_sys_out(PalStuck);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(Velocity3D, velocity);
        zox_sys_i(Behaviour, behaviour);
        zox_sys_o(TargetPosition, target);
        zox_sys_o(MoveSpeed, speed);
        zox_sys_o(MoveToBuffer, buffer);
        zox_sys_o(PalStuck, stuck);
        const entity owner = zox_get_link(world, e, PalOwner), character = pal_owner_character(world, owner);
        if (!character) {
            continue;       // between bodies, or its game's ending
        }
        if (zox_has(character, Dead)) {
            pal_dismiss(world, e);
            continue;
        }
        if (zox_get_link(world, e, AllyLink) != character) {
            zox_link(world, e, AllyLink, character);        // a respawn's new one
        }
        const float3 by = zox_getv(character, Position3D);
        const float away = float3_distance(position->value, by);
        if (away > pal_lost_distance || position->value.y < by.y - pal_lost_distance * 0.5f) {
            pal_blink(world, e, character, position->value);
            stuck->value = 0;
            continue;
        }
        if (behaviour->value != zox_behaviour_follow) {
            stuck->value = 0;
            continue;       // fighting (sys/guard.c), or running from one
        }
        const float3 place = pal_place(world, character, e);
        const float left = float3_length((float3) { place.x - position->value.x, 0, place.z - position->value.z });
        // close to its owner's close enough: it doesn't circle to keep its exact place behind them
        const byte there = away < pal_follow_distance + 0.8f || left < 0.4f;
        target->value = there ? position->value : (float3) { place.x, position->value.y, place.z };
        buffer->value = 0.35f;
        speed->value = (npc_speed_peace + (pal_speed_run - npc_speed_peace) * float_min(1, float_max(0, away - 2.5f) / 3)) *
            float_max(1, character_speed(world, e));
        const float3 level = { velocity->value.x, 0, velocity->value.z };
        stuck->value = !there && float3_length(level) < pal_stuck_speed ? stuck->value + (float) zox_delta_time : 0;
        if (stuck->value > pal_stuck_time && away > pal_follow_distance + 1.5f) {
            pal_blink(world, e, character, position->value);
            stuck->value = 0;
        }
    }
    zox_sys_on_end();
} zoxd_system(pal_follow_system);
