// tst: town_enter, walking into a town greets you and plays its own song, leaving plays the overworld's
//  - puts the player's character out past a town's walls, then over its middle, then out again (held, no falling;
//    it may start in that town, its toast long gone)
//  - in: its character has InTown, TownLink that town, a toast "Welcome to <its name>" (tst/town_enter.bmp), its own
//      song playing: its child, composed, from its seed in the realm's style, as calm as its size
//  - a foe fights it there: the realm's battle song at once, from its start; the foe gone, the town's again
//  - out: no InTown, no TownLink, the overworld's song playing, the town's kept for next time
//  - run: bash bsh/tst.sh town_enter
int zox_tst_te_stage = 0;
double zox_tst_te_time = 0;
entity zox_tst_te_town = 0;
byte zox_tst_te_in = 0, zox_tst_te_linked = 0, zox_tst_te_out = 0, zox_tst_te_unlinked = 0;
entity zox_tst_te_song_in = 0;
byte zox_tst_te_song_out = 0, zox_tst_te_fought = 0, zox_tst_te_calmed = 0;
entity zox_tst_te_foe = 0;
char zox_tst_te_toast[96];

static entity zox_tst_te_playing(ecs* world, entity realm) {
    return zox_get_link(world, zox_get_link(world, realm, GameLink), MusicPlayingLink);
}

// the toast's text, empty if there's none
static inline void zox_tst_te_read_toast(ecs* world, entity canvas) {
    zox_tst_te_toast[0] = 0;
    const entity toast = zox_get_child_by_id(world, canvas, zox_id(Toast));
    if (!zox_valid(toast)) {
        return;
    }
    iter it = zox_children(world, toast);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (zox_has(it.entities[i], TextData)) {
                char* text = get_zext_text(zox_get(it.entities[i], TextData));
                snprintf(zox_tst_te_toast, sizeof(zox_tst_te_toast), "%s", text ? text : "");
                free(text);
            }
        }
    }
}

byte zox_tst_town_enter_ready(ecs* world) {
    if (!zox_tst_te_stage) {
        if (!zox_tst_player_spawn_ready(world)) {
            return 0;
        }
        const entity region = zox_tst_player_region(world);
        entity towns[zox_children_capacity];
        const uint count = zox_valid(region) ? zox_get_children_by_id(world, region, towns, zox_children_capacity, zox_id(Town)) : 0;
        if (!count) {
            zox_tst_check(0, "no town in the player's region");
            return 1;
        }
        zox_tst_te_town = towns[0];
        zox_tst_te_stage = 1;
        zox_tst_te_time = zox_current_time;
    }
    zox_tst_waiting = "in and out of a town";
    zox_tst_progress(zox_tst_te_stage);
    const entity character = zox_tst_player_character(world);
    const entity realm = zox_get_link(world, character, RealmLink);
    const float scale = zox_getv(zox_get_link(world, character, TerrainLink), BlockScale);
    const int2 center = zox_getv(zox_tst_te_town, BlockPosition2);
    const byte2 size = zox_getv(zox_tst_te_town, TownSize);
    // out past its walls (a side not in another town), in its middle (stage 2), out again, high up (held, no falling)
    int2 at = center;
    if (zox_tst_te_stage != 2 && zox_tst_te_stage < 4) {
        const int2 sides[] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
        for (int s = 0; s < 4; s++) {
            at = (int2) { center.x + sides[s].x * (size.x / 2 + 24), center.y + sides[s].y * (size.y / 2 + 24) };
            if (!town_at(world, at)) {
                break;
            }
        }
    }
    zox_setv(character, Position3D, ((float3) { (at.x + 0.5f) * scale, 90 * scale, (at.y + 0.5f) * scale }));
    zox_setv(character, Velocity3D, float3_zero);
    const double since = zox_current_time - zox_tst_te_time;
    if (zox_tst_te_stage == 1) {
        // until it's out (it may start in that town, spawning holds it there a while)
        if (since < 0.6 || zox_has(character, InTown) || zox_get_link(world, character, TownLink)) {
            return 0;
        }
        zox_tst_te_stage = 2;
        zox_tst_te_time = zox_current_time;
        return 0;
    }
    if (zox_tst_te_stage == 2) {
        // until its toast has popped in; the old town's closing toast can still be the one named Toast this frame
        if (since < 0.4) {
            return 0;
        }
        zox_tst_te_read_toast(world, zox_get_link(world, dbg_player, CanvasLink));
        const char* name = zox_has(zox_tst_te_town, ZoxName) ? zox_getv(zox_tst_te_town, ZoxName) : "Town";
        char expected[96];
        snprintf(expected, sizeof(expected), "Welcome to %s", name);
        const byte linked = zox_get_link(world, character, TownLink) == zox_tst_te_town;
        const entity song = zox_tst_te_playing(world, realm);
        if (strcmp(zox_tst_te_toast, expected) || !zox_has(character, InTown) || !linked ||
            zox_get_parent(world, song) != zox_tst_te_town || !zox_getv(song, MusicLength)) {
            return 0;
        }
        zox_tst_te_in = 1;
        zox_tst_te_linked = 1;
        zox_tst_te_song_in = song;
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("town_enter.bmp"));
        zox_tst_te_stage = 4;
        zox_tst_te_time = zox_current_time;
        zox_tst_te_foe = zox_new();
        zox_setv(zox_tst_te_foe, LastCombatTime, zox_current_time);
        zox_setv(zox_tst_te_foe, CombatState, zox_combat_battle);
        zox_set_link(world, zox_tst_te_foe, AttackerLink, character);
        return 0;
    }
    if (zox_tst_te_stage == 4) {
        const entity song = zox_tst_te_playing(world, realm);
        if (song != get_realm_track(world, realm, song_track_battle) || zox_getv(song, MusicVolume) < 1) {
            return 0;
        }
        zox_tst_te_fought = zox_getv(song, MusicEnabled) && zox_getv(song, MusicStyle) == realm_battle_style(zox_getv(realm, Seed));
        zox_delete(zox_tst_te_foe);
        zox_setv(character, BattleTime, clock_time_of(world, character) - battle_over_seconds);
        zox_tst_te_stage = 5;
        return 0;
    }
    if (zox_tst_te_stage == 5) {
        if (zox_tst_te_playing(world, realm) != zox_tst_te_song_in) {
            return 0;
        }
        zox_tst_te_calmed = 1;
        zox_tst_te_stage = 3;
        zox_tst_te_time = zox_current_time;
        return 0;
    }
    const byte out = !zox_has(character, InTown) && !zox_get_link(world, character, TownLink);
    const entity song = zox_tst_te_playing(world, realm);
    if (since < 0.6 || !out || song != get_realm_track(world, realm, 0)) {
        return 0;
    }
    zox_tst_te_out = out;
    zox_tst_te_unlinked = out;
    zox_tst_te_song_out = 1;
    return 1;
}

void zox_tst_town_enter_check(ecs* world) {
    const char* name = zox_valid(zox_tst_te_town) ? zox_getv(zox_tst_te_town, ZoxName) : "";
    char expected[96];
    snprintf(expected, sizeof(expected), "Welcome to %s", name[0] ? name : "Town");
    zox_log("[tst] in town: the toast [%s]", zox_tst_te_toast);
    zox_tst_check(zox_tst_te_in, "the character in the town isn't InTown");
    zox_tst_check(zox_tst_te_linked, "the character in the town isn't linked to it (TownLink)");
    zox_tst_check(!strcmp(zox_tst_te_toast, expected), "the toast says [%s], not [%s]", zox_tst_te_toast, expected);
    const entity song = zox_tst_te_song_in;
    zox_tst_check(zox_valid(song), "the town plays no song of its own, or it's gone after leaving");
    if (zox_valid(song)) {
        const lint realm_seed = zox_getv(zox_get_link(world, zox_tst_player_character(world), RealmLink), Seed);
        const byte2 size = zox_getv(zox_tst_te_town, TownSize);
        zox_tst_check(zox_getv(song, Seed) == realm_song_seed(zox_getv(zox_tst_te_town, Seed), 0), "its song isn't from its seed");
        zox_tst_check(zox_getv(song, MusicStyle) == realm_song_style(realm_seed), "its song isn't in the realm's style");
        zox_tst_check(zox_getv(song, MusicCalm) == town_song_calm(size), "its song's calm [%i] isn't its size's [%ix%i]",
            zox_getv(song, MusicCalm), size.x, size.y);
    }
    zox_tst_check(zox_tst_te_fought, "a foe fights it, its realm's battle song doesn't play");
    zox_tst_check(zox_tst_te_calmed, "its battle over, the town's song doesn't play again");
    zox_tst_check(zox_tst_te_out, "the character out of the town is still InTown");
    zox_tst_check(zox_tst_te_unlinked, "the character out of the town still has its TownLink");
    zox_tst_check(zox_tst_te_song_out, "out of the town the overworld's song doesn't play");
}

void zox_tsts_town_enter(ecs* world) {
    zox_tst_add("town_enter", zox_tst_town_enter_ready, zox_tst_town_enter_check, 120);
    zox_tst_set_app("town_enter");
}
