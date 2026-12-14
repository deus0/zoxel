// NOTE: This handles player dialogue state changes
void player_dialogue_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(PlayerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(PlayerState, state);
        /*entity canvas = zox_get_link(world, e, CanvasLink);
        if (!zox_valid(canvas)) {
            // zox_logw("Canvas is missing from Player");
            continue;
        }*/
        entity character = zox_get_link(world, e, CharacterLink);
        if (state->value == zox_player_state_dialogue_begin) {
            entity camera = zox_get_link(world, e, CameraLink);
            state->value = zox_player_state_dialogue_active;
            // XR's camera has a vignette but no blur, cameras without post processing neither
            if (zox_has(camera, CameraVignette)) {
                zox_lerp_float(camera, CameraVignette, dialogue_vignette, 2.5f);
            }
            if (zox_has(camera, CameraBlur)) {
                zox_lerp_float(camera, CameraBlur, dialogue_blur, 2.5f);
            }
            entity mouse = zox_get_child_by_id(
                world,
                e,
                zox_id(Mouse));
            if (mouse) {
                zox_setv(mouse, MouseLock, 0);
            }
            movement_lock(world, character, movement_lock_dialogue);
        } else if (state->value == zox_player_state_dialogue_end) {
            state->value = zox_player_state_play_trigger; // zox_player_state_playing;
            zox_setv(e, PlayerStateDirty, zox_dirty_trigger);
            zox_add(e, Dirty);
            // lerp our component value over time to new value
            // trigger_canvas_half_fade(world, canvas->value, pause_fade_time, pause_fade_alpha, 0);
            entity mouse = zox_get_child_by_id(world, e, zox_id(Mouse));
            if (mouse) {
                zox_setv(mouse, MouseLock, 1);
            }
            movement_unlock(world, character, movement_lock_dialogue);
        }
    }
    zox_sys_on_end();
} zoxd_system(player_dialogue_system);

// the player's state changed (its core Dirty): its camera's blur and vignette lerp to the state's
void camera_player_state_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PlayerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PlayerState, state);
        entity camera = zox_get_link(world, e, CameraLink);
        if (!zox_valid(camera)) {
            zox_loge("Player's camera is invalid [%s]", zox_sys_e_name);
            continue;
        }
        // XR's camera has a vignette but no blur, cameras without post processing neither
        if (!zox_has(camera, CameraVignette)) {
            continue;
        }
        const byte blur = zox_has(camera, CameraBlur);
        if (state->value == zox_player_state_pause_begin) {
            zox_lerp_float(camera, CameraVignette, pause_vignette, 0.5f);
        } else if (state->value == zox_player_state_main_menu_begin) {
            zox_lerp_float(camera, CameraVignette, main_menu_vignette, 2.5f);
            if (blur) {
                zox_lerp_float(camera, CameraBlur, main_menu_blur, 2.5f);
            }
        } else if (state->value == zox_player_state_play_begin) {
            zox_lerp_float(camera, CameraVignette, game_vignette, 2.5f);
            if (blur) {
                zox_lerp_float(camera, CameraBlur, game_blur, 2.5f);
            }
        }
    }
}

