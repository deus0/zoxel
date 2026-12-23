// NOTE: Detects character death and respawns when needed
void player3_respawn_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(PlayerStateDirty);
    zox_sys_out(PlayerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(PlayerStateDirty, dirty);
        zox_sys_o(PlayerState, state);
        // Playing happily!
        entity character = zox_get_link(world, e, CharacterLink);
        if (state->value == zox_player_state_playing || state->value == zox_player_state_paused ||
            state->value == zox_player_state_sleeping) {
            byte is_character_dead =
                zox_valid(character) &&
                zox_has(character, Dead);
            if (is_character_dead) {
                // start respawn timer!
                //  + active red overlay
                state->value = zox_player_state_respawn_begin;
                dirty->value = zox_dirty_trigger;
                zox_add(e, Dirty);
                if (dbg_log) {
                    zox_log("Respawn [begin] (character dead)");
                }
                // Position camera above looking at character?
                // zox_set(camera->value, Position3D, { float3_single(4) });
            }
        } else if (state->value == zox_player_state_respawning) {
            byte is_character_alive =
                zox_valid(character) &&
                !zox_has(character, Dead);
            if (is_character_alive) {
                zox_loge("Respawn [cancel] as character alive??? [%s]",
                    zox_getn(character));
                state->value = zox_player_state_play_trigger;
                dirty->value = zox_dirty_trigger;
                zox_add(e, Dirty);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(player3_respawn_system);

// the player's state changed (its core Dirty): at respawn its dead body saves and goes, the camera moves to its bed (it
//  stays where it died without one) and it starts as any game does: its land streams in, then player_begin_system
//  spawns its new character there
void player3_respawn_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PlayerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PlayerState, state);
        if (state->value != zox_player_state_respawn) {
            continue;
        }
        const entity character = zox_get_link(world, e, CharacterLink);
        if (zox_valid(character) && !zox_has(character, Dead)) {
            continue;
        }
        const entity camera = zox_get_link(world, e, CameraLink);
        const entity realm = zox_get_link(world, zox_get_parent(world, e), RealmLink);
        const entity terrain = zox_valid(realm) ? zox_get_link(world, realm, TerrainLink) : 0;
        if (!zox_valid(camera) || !zox_valid(terrain)) {
            zox_loge("[player3_respawn_event] [%s] has no camera or terrain", zox_getn(e));
            continue;
        }
        camera_detach(world, camera);
        if (zox_valid(character)) {
            game_log_keep(world, character, e);
            zox_add(character, CharacterJournalUnload);
            // a failed save keeps the body a while: not the player's now, nor has it a camera to take back
            zox_set_link(world, e, CharacterLink, 0);
            zox_set_link(world, character, CameraLink, 0);
        }
        if (zox_has(e, HomePosition)) {
            game_start_camera_at(world, camera, terrain, zox_getv(e, HomePosition), float3_zero, quaternion_identity);
        }
        zox_add(e, Respawning);
        zox_setv(e, PlayerStateTarget, zox_player_state_starting);  // in its Dirty observer: applied next frame
    }
}
