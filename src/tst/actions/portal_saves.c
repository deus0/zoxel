// tst: portal_saves, a player's two portals kept through the menu: opened, the game left, continued
//  - in portal_walk's room, saved with its land; player_game_saves' way out and back in
//  - the same two (their ids), in their places, leading to each other, on the new world's land, none twice
//  - they stay once their walls are looked at; the player walks into the blue one and out of the red one
//  - run: bash bsh/tst.sh portal_saves
int zox_tst_psaves_stage = 0, zox_tst_psaves_frames = 0;
double zox_tst_psaves_looked[2];      // when each one's wall was first looked at (PortalAttached)
ulong zox_tst_psaves_ids[2];
float3 zox_tst_psaves_places[2], zox_tst_psaves_stood;
entity zox_tst_psaves_left = 0;

static void zox_tst_psaves_next(void) {
    zox_tst_psaves_stage++;
}

// all but the towns', whoever's they are
static int zox_tst_psaves_count(ecs* world) {
    int count = 0;
    zox_each_begin(Portal);
        const entity owner = zox_get_parent(world, e);
        count += !zox_valid(owner) || !zox_has(owner, PortalHouse);
    zox_each_end();
    return count;
}

byte zox_tst_portal_saves_ready(ecs* world) {
    zox_tst_progress(zox_tst_psaves_stage * 100000 + zox_tst_psaves_frames++);
    const entity player = zox_players[0], character = zox_get_link(world, player, CharacterLink);
    switch (zox_tst_psaves_stage) {
        case 0: {
            if (!zox_tst_continue_game_ready(world)) {
                return 0;
            }
            zox_tst_waiting = "the new character's journal";
            if (!zox_valid(character) || !zox_has(character, SaveJournal)) {
                return 0;
            }
            const float scale = zox_getv(local_terrain, BlockScale), high = zox_getv(character, Bounds3D).y;
            const float3 at = zox_getv(character, Position3D);
            zox_tst_pw_feet = real_position_to_block_position((float3) { at.x, at.y - high + scale * 0.5f, at.z }, scale);
            zox_tst_pw_build(world, local_terrain, zox_get_link(world, character, RealmLink));
            zox_tst_psaves_stood = float3_add(zox_tst_pw_at(9, 0.1f, 2, scale), (float3) { 0, high, 0 });
            zox_tst_psaves_next();
            return 0;
        }
        case 1: {
            zox_tst_waiting = "the walls";
            zox_setv(character, Position3D, zox_tst_psaves_stood);
            zox_setv(character, Velocity3D, float3_zero);
            if (!zox_tst_pw_built(world, local_terrain)) {
                return 0;
            }
            const float scale = zox_getv(local_terrain, BlockScale);
            const float3 at[2] = { zox_tst_pw_at(zox_tst_pw_x, 2.1f, 2, scale), zox_tst_pw_at(1, 2.1f, zox_tst_pw_z, scale) };
            const float3 normal[2] = { { -1, 0, 0 }, { 0, 0, -1 } };
            for (byte i = 0; i < 2; i++) {
                zox_tst_check(portal_cast_open(world, character, i, local_terrain, at[i], normal[i], float3_scale(normal[i], -1)), "portal [%i] had no room", i);
            }
            zox_tst_psaves_next();
            return 0;
        }
        case 2:
            zox_tst_waiting = "the portals' ids";
            for (byte i = 0; i < 2; i++) {
                const entity e = portal_cast_of(world, character, i);
                if (!zox_valid(e) || !zox_has(e, ID) || !zox_getv(e, ID)) {
                    return 0;
                }
                zox_tst_psaves_ids[i] = zox_getv(e, ID);
                zox_tst_psaves_places[i] = zox_getv(e, Position3D);
            }
            zox_tst_psaves_left = character;
            zox_tst_load_time = zox_getv(local_realm, ClockTime);
            zox_setv(local_game, GameStateTarget, zox_game_state_the_end);
            zox_tst_psaves_next();
            return 0;
        case 3:
            zox_tst_waiting = "the main menu, the character saved and gone";
            if (zox_getv(player, PlayerState) != zox_player_state_main_menu || zox_alive(zox_tst_psaves_left)) {
                return 0;
            }
            zox_tst_check(!zox_tst_psaves_count(world), "[%i] portals at the menu", zox_tst_psaves_count(world));
            zox_tst_load_stage = 0;
            zox_tst_continue_loaded = 0;
            zox_tst_continue_confirmed = 0;
            zox_tst_psaves_next();
            return 0;
        case 4:
            zox_tst_waiting = "the continued character";
            if (!zox_tst_continue_game_ready(world) || !zox_valid(character) || zox_is_disabled(character)) {
                return 0;
            }
            zox_tst_psaves_next();
            return 0;
        case 5:
            // each one's wall looked at again since it's on the land (portal_surface_system): they'd close if it weren't there
            zox_tst_waiting = "the portals back on their walls";
            for (byte i = 0; i < 2; i++) {
                const entity e = portal_cast_of(world, character, i);
                if (!zox_valid(e) || zox_get_link(world, e, TerrainLink) != local_terrain || zox_tst_terrain_busy(world, local_terrain)) {
                    return 0;
                }
                const double looked = zox_getv(e, PortalAttached);
                if (!zox_tst_psaves_looked[i]) {
                    zox_tst_psaves_looked[i] = looked;
                }
                if (looked == zox_tst_psaves_looked[i]) {
                    return 0;
                }
            }
            zox_tst_check(zox_tst_psaves_count(world) == 2, "[%i] portals came back, not 2", zox_tst_psaves_count(world));
            for (byte i = 0; i < 2; i++) {
                const entity e = portal_cast_of(world, character, i);
                zox_tst_check(zox_valid(e), "portal [%i] didn't come back", i);
                if (!zox_valid(e)) {
                    return 1;
                }
                zox_tst_check(zox_getv(e, ID) == zox_tst_psaves_ids[i], "portal [%i] is another", i);
                zox_tst_check(float3_distance(zox_getv(e, Position3D), zox_tst_psaves_places[i]) < 0.001f, "portal [%i] moved", i);
                zox_tst_check(zox_get_link(world, e, PortalLink) == portal_cast_of(world, character, !i), "portal [%i] doesn't lead to the other", i);
                zox_tst_check(zox_get_link(world, e, TerrainLink) == local_terrain, "portal [%i] isn't on the land", i);
            }
            zox_setv(character, Position3D, zox_tst_psaves_stood);
            zox_setv(character, Velocity3D, float3_zero);
            zox_tst_psaves_next();
            return 0;
        case 6: {
            zox_tst_waiting = "walking through";
            const quad3 out = portal_quad(world, portal_cast_of(world, character, 1));
            const float3 at = zox_getv(character, Position3D);
            if (quad3_distance(&out, at) < 1.2f) {
                zox_log("[tst] portal_saves: out of the red one at [%.2f %.2f %.2f]", at.x, at.y, at.z);
                zox_tst_psaves_next();
                return 1;
            }
            zox_setv(character, Velocity3D, ((float3) { 2, zox_getv(character, Velocity3D).y, 0 }));
            return 0;
        }
    }
    return 1;
}

void zox_tst_portal_saves_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_psaves_stage == 7, "it stopped at stage [%i]", zox_tst_psaves_stage);
}
