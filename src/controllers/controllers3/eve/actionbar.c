void player_state_actionbar(
    ecs* world,
    entity player,
    byte state)
{
    byte dbg_log = 0;
    byte is_spawn = state == zox_player_state_play_begin;
    // a navigator's hidden in the game menus, but on 3D huds (VR: kept with them, for now, doc/design/vr.md Inputs)
    byte is_destroy = state == zox_player_state_respawn_begin ||
        (state == zox_player_state_paused && player_navigates_uis(world, player) && !zox_huds3D);
    if (!is_destroy && !is_spawn) {
        return;
    }
    entity canvas = zox_get_link(world, player, CanvasLink);
    if (!zox_valid(canvas)) {
        return;
    }
    entity ui = zox_get_child_by_id(
        world,
        canvas,
        zox_id(MenuActions));
    // a player without a character, or a character without an actionbar (zeland's), has no actions
    const entity character = zox_get_link(world, player, CharacterLink);
    if (is_spawn && !zox_valid(ui) && zox_valid(character) && zox_get_child_by_id(world, character, zox_id(Actionbar))) {
        spawn_menu_actions(world, player);
        if (dbg_log) {
            zox_log("Spawned [MenuActions] for [%s]",
                zox_getn(player));
        }
    } else if (is_destroy && zox_valid(ui)) {
        if (dbg_log) {
            zox_log("Destroying [MenuActions] [%s] for [%s]",
                zox_getn(ui),
                zox_getn(player));
        }
        zox_delete(ui);
    }
}



// the inventory opened by a navigating player: its actionbar with it
void actionbar_inventory_opened(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity canvas = zox_get_parent(world, it->entities[i]);
        const entity player = zox_valid(canvas) ? zox_get_link(world, canvas, PlayerLink) : 0;
        const entity actionbar = player_navigates_uis(world, player) ?
            spawn_menu_actions(world, player) : 0;
        if (actionbar) {
            zox_add(actionbar, NavigationAside);    // the inventory's selected, not it
        }
    }
}

// closed in its menus: its actionbar hidden again (closed as play resumes, it stays)
void actionbar_inventory_closed(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity canvas = zox_get_parent(world, it->entities[i]);
        const entity player = zox_valid(canvas) ? zox_get_link(world, canvas, PlayerLink) : 0;
        const entity actionbar = zox_valid(canvas) ? zox_get_child_by_id(world, canvas, zox_id(MenuActions)) : 0;
        if (zox_valid(actionbar) && player_navigates_uis(world, player) && !zox_huds3D &&
            zox_getv(player, PlayerState) == zox_player_state_paused) {
            zox_delete(actionbar);
        }
    }
}
