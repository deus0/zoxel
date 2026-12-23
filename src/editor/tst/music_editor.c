// tst: music_editor, a music opened from the inspector's row: its notes as bars, the ones sounding lit
//  - a song of 4 notes at 0, 0, 1 and 90 seconds, a second each; the last is out of view: 3 bars
//  - played in place of the game's (a holder of its own), paused, stopped, closed: the game's goes on
//  - time is set by hand, tests play no sounds (nosounds)
//  - run: bash bsh/tst.sh music_editor
static int zox_tst_music_bars(ecs* world, entity roll, byte lit) {
    entity_array_d* bars = zox_children_collect(world, roll, lit ? zox_id(MusicRollLit) : zox_id(MusicRollNote));
    const int count = bars->size;
    dispose_entity_array_d(bars);
    return count;
}

static entity zox_tst_music_row(ecs* world, entity canvas) {
    const entity inspector = get_canvas_inspector(world, canvas);
    const entity list = inspector ? get_editor_window_list(world, inspector) : 0;
    entity_array_d* rows = list ? zox_children_collect(world, list, zox_id(ClickEvent)) : NULL;
    entity found = 0;
    for (size_t i = 0; rows && i < rows->size; i++) {
        found = zox_getv(rows->data[i], ClickEvent) == &button_event_open_music ? rows->data[i] : found;
    }
    if (rows) {
        dispose_entity_array_d(rows);
    }
    return found;
}

static byte zox_tst_music_editor_ready(ecs* world) {
    static int step, frames;
    static entity canvas, music, game, theirs, tab, roll;
    zox_tst_progress(step);
    if (step == 0 && !zox_tst_ui_fixture_canvas(world)) {
        return 0;
    }
    if (++frames < 4) {
        return 0;   // the last step's clicks and spawns are in, the editor drawn
    }
    frames = 0;
    const int line = roll ? zox_getv(zox_get_child_by_id(world, tab, zox_id(MusicRollLine)), LayoutPosition).x : 0;
    static int line_start;
    switch (step++) {
        case 0: {
            canvas = get_editor_canvas(world);
            game = local_game = zox_new();
            theirs = spawn_music(world, prefab_music, 1);
            crossfade_music(world, game, theirs);
            music = spawn_music(world, prefab_music, 1);
            const double starts[] = { 0, 0, 1, 90 };
            for (int i = 0; i < 4; i++) {
                spawn_note(world, prefab_note, music, 48 + i * 4, i == 1 ? instrument_harp : i ? instrument_piano_file : instrument_cello, starts[i], 1, 1);
            }
            spawn_inspector(world, canvas, dbg_player, canvas);
            break;
        }
        case 1:
            inspector_select_target(world, dbg_player, zox_get_ordered_children(world, music).value[2]);
            break;
        case 2:
            zox_tst_check(zox_tst_music_row(world, canvas) != 0, "a note's inspector has no open music row");
            zox_tst_click(world, dbg_player, zox_tst_music_row(world, canvas));
            break;
        case 3:
            tab = dock_tab_find(world, canvas, music);
            zox_tst_check(tab != 0, "the row opened no tab");
            if (!tab) {
                return 1;
            }
            roll = zox_get_child_by_id(world, tab, zox_id(MusicRoll));
            break;
        case 4:
            line_start = line;
            zox_tst_check(zox_tst_music_bars(world, roll, 0) == 3, "[%i] bars, not the 3 in view", zox_tst_music_bars(world, roll, 0));
            zox_tst_check(!zox_tst_music_bars(world, roll, 1), "bars lit at its start");
            zox_tst_check(!zox_getv(music, MusicEnabled) && zox_getv(theirs, MusicEnabled), "opening it changed what plays");
            zox_tst_click(world, dbg_player, zox_get_child_by_id(world, tab, zox_id(MusicPlayButton)));
            break;
        case 5:
            zox_tst_check(zox_getv(music, MusicEnabled) && !zox_getv(theirs, MusicEnabled) &&
                zox_get_link(world, game, MusicPlayingLink) == music, "it doesn't play in place of the game's");
            zox_setv(music, MusicTime, 0.5);
            break;
        case 6:
            zox_tst_check(zox_tst_music_bars(world, roll, 1) == 2, "[%i] lit in its chord of 2", zox_tst_music_bars(world, roll, 1));
            zox_tst_check(line == line_start + music_editor_second / 2, "its line moved [%i] in half a second", line - line_start);
            zox_tst_click(world, dbg_player, zox_get_child_by_id(world, tab, zox_id(MusicPlayButton)));
            break;
        case 7:
            zox_tst_check(!zox_getv(music, MusicEnabled) && zox_getv(music, MusicTime) == 0.5, "paused, it lost its place");
            zox_setv(music, MusicTime, 90.5);
            music_solo(world, game, music);
            break;
        case 8:
            zox_tst_check(zox_tst_music_bars(world, roll, 0) == 1 && zox_tst_music_bars(world, roll, 1) == 1,
                "it doesn't show the page it plays");
            music_stop(world, music);
            break;
        case 9:
            zox_tst_check(zox_getv(music, MusicTime) == 0 && !zox_tst_music_bars(world, roll, 1), "stopped, it isn't at its start");
            open_music_editor(world, canvas, music);
            zox_delete(tab);
            roll = 0;
            break;
        default:
            zox_tst_check(!dock_tabs_strip(world, canvas), "its tab was opened twice");
            zox_tst_check(!zox_getv(music, MusicEnabled) && zox_getv(theirs, MusicEnabled) &&
                zox_get_link(world, game, MusicPlayingLink) == theirs, "closed, the game's music isn't back");
            return 1;
    }
    return 0;
}
