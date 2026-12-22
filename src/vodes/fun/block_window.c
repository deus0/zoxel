// A used block's window (a chest's, a sign's; a bed's own its mouse only): its player held still while it's open, its
//  mouse let go, its windows clicked
#define block_window_reach 4    // blocks: past it from its block, its window shuts

void player_mouse_lock(ecs* world, entity player, byte lock) {
    const entity mouse = zox_get_child_by_id(world, player, zox_id(Mouse));
    if (zox_valid(mouse)) {
        zox_setv(mouse, MouseLock, lock);
    }
}

void block_window_begins(ecs* world, entity player, entity character) {
    player_mouse_lock(world, player, 0);
    movement_lock(world, character, movement_lock_chest);
    if (zox_getv(player, PlayerState) == zox_player_state_playing) {
        zox_setv(player, PlayerState, zox_player_state_looting);   // its controls off, its windows clicked
    }
}

void block_window_ends(ecs* world, entity player) {
    player_mouse_lock(world, player, 1);
    const entity character = zox_get_link(world, player, CharacterLink);
    if (zox_valid(character)) {
        movement_unlock(world, character, movement_lock_chest);
    }
    if (zox_getv(player, PlayerState) == zox_player_state_looting) {
        zox_setv(player, PlayerState, zox_player_state_play_trigger);   // as a dialogue ends
        zox_setv(player, PlayerStateDirty, zox_dirty_trigger);
        zox_add(player, Dirty);
    }
}

// a player's Escape this frame, from any of its keyboards
static inline byte player_escaped(ecs* world, entity player) {
    entity keyboards[zox_children_capacity];
    const uint count = zox_get_children_by_id(world, player, keyboards, zox_children_capacity, zox_id(Keyboard));
    byte escape = 0;
    for (uint i = 0; i < count; i++) {
        escape |= !zox_has(keyboards[i], Disabled) && keyboard_key_pressed(world, keyboards[i], zox_key_escape);
    }
    return escape;
}

// should its window shut: Escape, closed, its character dead or out of its block's reach
byte block_window_left(ecs* world, entity window, entity player, int3 block) {
    const entity character = zox_get_link(world, player, CharacterLink);
    if (!zox_valid(character) || zox_has(window, UIClosing) || zox_has(character, Dead) || player_escaped(world, player)) {
        return 1;
    }
    const entity terrain = zox_get_link(world, character, TerrainLink);
    const float scale = zox_valid(terrain) ? zox_getv(terrain, BlockScale) : 1;
    const float3 middle = float3_scale(float3_add(int3_to_float3(block), float3_single(0.5f)), scale);
    return float3_distance(zox_getv(character, Position3D), middle) > block_window_reach * scale;
}
