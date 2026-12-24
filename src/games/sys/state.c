// a journal still open in a realm (a character whose save failed, retrying): the realm can't go yet
static inline byte game_realm_journals_open(ecs* world, entity realm) {
    iter it = zox_each(world, SaveJournal);
    while (zox_each_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (zox_get_link(world, e, RealmLink) == realm) {
                zox_children_end(it);
                return 1;
            }
        }
    }
    return 0;
}

void game_state_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GameState);
    zox_sys_out(GameStateTarget);
    zox_sys_out(LastGameState);
    zox_sys_out(GameStateWait);
    zox_sys_out(GameStateTime);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(GameState, state);
        zox_sys_o(GameStateTarget, target);
        zox_sys_o(LastGameState, last);
        zox_sys_o(GameStateWait, wait);
        zox_sys_o(GameStateTime, time);
        if (wait->value) {
            wait->value--;
            continue;
        }
        if (target->value == state->value) {
            continue;
        }
        entity realm = zox_get_link(world, e, RealmLink);
        // the_clean deletes the realm, so returning to none (the main menu) doesn't need one
        if (!zox_valid(realm) && target->value != zox_game_none && target->value != zox_game_boot) {
            zox_loge("[game_state_system] Invalid [realm]");
            continue;
        }
        // NOTE: Handles Game State Transition Checks
        byte is_update = 0;
        if (target->value == zox_game_load_fading) {
            // NOTE: Waits for fade to finish
            double time_passed = zox_current_time - time->value;
            if (zox_valid(realm) && time_passed >= zox_game_fade_time) {
                // zox_log("Time Passed [%f] -> [%f] - %f", time->value, zox_current_time, time_passed);
                is_update = 1;
            }
        } else if (state->value == zox_game_loading_realm) {
            // NOTE: Waits for the realm to finish generating
            if (zox_valid(realm) && !realm_generating(world, realm)) {
                is_update = 1;
            }
        } else if (state->value == zox_game_loading_terrain) {
            // NOTE: Waits for the terrain to finish loading
            const entity terrain = zox_get_link(world, realm, TerrainLink);
            if (!zox_valid(terrain)) {
                // only the voxel mode streams one in to wait on
                if (zox_game_type == zox_game_mode_3D) {
                    zox_loge("Terrain not found in Realm [%s]", zox_getn(realm));
                }
                is_update = 1;
            } else if (!zox_has(terrain, Loading)) {
                is_update = 1;
            } else {
                if (dbg_log) {
                    zox_log("Game Waiting on Loading Terrain [%s]",
                        zox_getn(terrain));
                }
            }
        } else if (target->value == zox_game_state_the_clean) {
            // a save that failed is retried: its realm (its prefabs) waits for it
            is_update = !game_realm_journals_open(world, realm);
        } else {
            is_update = 1;
        }
        if (!is_update) {
            continue;
        }
        byte old_state = state->value;
        byte new_state = target->value;
        last->value = state->value;
        state->value = new_state;
        wait->value = zox_game_state_wait;
        time->value = zox_current_time;
        zox_add(e, Dirty);    // observers react to the new state
        // --profile's phases: each one reported when it ends (bsh/tools/profile.sh)
        zox_profile_set_game_phase(world, new_state >= zox_game_load_start && new_state <= zox_game_load_end ? "loading" :
            new_state == zox_game_state_playing ? "playing" : new_state <= zox_game_boot ? "menu" : "other");
        // Start Loading Realm after faded
        if (state->value == zox_game_boot) {
            target->value = zox_game_none;
        } else if (state->value == zox_game_load_start) {
            target->value = zox_game_load_fading;
        } else if (state->value == zox_game_load_fading) {
            target->value = zox_game_load_faded;
        } else if (state->value == zox_game_load_faded) {
            target->value = zox_game_loading_realm;
            realm_generate_start(world, realm);
        } else if (state->value == zox_game_loading_realm) {
            target->value = zox_game_terrain_spawn;
        }  else if (state->value == zox_game_terrain_spawn) {
            target->value = zox_game_loading_terrain;
        } else if (state->value == zox_game_loading_terrain) {
            target->value = zox_game_load_end;
        } else if (state->value == zox_game_state_play_begin) {
            target->value = zox_game_state_playing;
        } else if (state->value == zox_game_state_respawn_on_pause) {
            // special edge case
            target->value = zox_game_state_playing;
        }
        // Remove realm (TODO: Move to realm event
        else if (state->value == zox_game_state_the_end) {
            target->value = zox_game_state_the_clean;
            if (dbg_log) {
                zox_log("Game Set To [Clean] [%s]",
                    zox_getn(e));
            }
        } else if (state->value == zox_game_state_the_clean) {
            target->value = zox_game_none;
            if (dbg_log) {
                zox_log("Game Set To [Start] [%s]",
                    zox_getn(e));
            }
            // zox_setv(e, RealmLink, 0);
            if (!zox_valid(realm)) {
                zox_loge("Realm Invalid in end game");
            } else {
                zox_log("Destroying The Realm [%s]",
                    zox_getn(realm));
                zox_delete(realm);
            }
        }
        if (dbg_log) {
            zox_log("[%f] Game State [%i] -> [%i] (-> [%i])",
                time->value,
                old_state,
                new_state,
                target->value);
        }
    }
    zox_sys_on_end();
} zoxd_system(game_state_system);
