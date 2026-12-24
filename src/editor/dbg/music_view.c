// --view-music <seed>: a realm's songs in the music editor, pictures and a summary, then quits (bsh/tools/view_music.sh)
//  - --view-music-out <folder>: 1_start (the overworld's, stopped), 2_playing (part way, its line and lit notes),
//    3_town (the towns', zoomed out to half, beside the inspector)
#define music_view_settle 10        // frames for it to be drawn

typedef struct {
    char out[200];
    int seed;
    byte stage;
    int frames;         // in its stage
    entity songs[2];    // a playlist's as a realm's: the overworld's, its towns'
} music_view;
zoxc(MusicView, music_view);
zox_tag(ViewMusic);         // drawing its pictures (--view-music): its system runs only then

static void music_view_summary(int seed, byte track) {
    Song song;
    const byte style = realm_song_style(seed);
    const lint song_seed = realm_song_seed(seed, track);
    compose_song((uint) song_seed, song_style_lead(style, song_seed, track), style, track, &song);
    zox_log("[music] realm [%i]'s %s: [%s], [%.0f] beats a minute, [%s] on [%s%i], [%i] notes, [%i:%02i]", seed,
        track ? "towns" : "overworld", song_styles[style].name, 30 / song.step_seconds, song_mode_names[song.mode],
        music_note_names[song.tonic % 12], song.tonic / 12, song.events_count, (int) song.seconds / 60,
        (int) song.seconds % 60);
    zox_log("[music]     melody [%s] [%s], bass [%s], arpeggio [%s], pad [%s]%s", instruments[song.theme_lead].name,
        instruments[song.contrast_lead].name, instruments[song.bass].name, instruments[song.arpeggio].name,
        instruments[song.pad].name, song.swing ? ", swinging" : "");
}

// the open song played on from part of its way, its notes before that passed
static void music_view_play_from(ecs* world, entity music, float part) {
    const ordered_children notes = zox_get_ordered_children(world, music);
    const double time = zox_getv(music, MusicLength) * part;
    uint next = 0;
    while (next < (uint) notes.length && zox_getv(notes.value[next], NoteStart) < time) {
        next++;
    }
    zox_setv(music, MusicTime, time);
    zox_setv(music, MusicNote, next);
    music_solo(world, local_game, music);
}

// a picture, its time held for a few frames first: they're slow in software, the notes lit are a frame's behind its line
static void music_view_shot(music_view* view, const char* name) {
    if (view->frames < music_view_settle * 2) {
        global_music_speed = view->frames < music_view_settle * 3 / 2;
        return;
    }
    global_music_speed = 1;
    snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s/%s.bmp", view->out, name);
    view->stage++;
    view->frames = 0;
}

static void music_view_step(ecs* world, music_view* view) {
    const entity canvas = get_editor_canvas(world);
    if (zox_screenshot_request[0] || ++view->frames < music_view_settle) {
        return;
    }
    const entity tab = canvas && view->songs[0] ? dock_tab_find(world, canvas, view->songs[view->stage > 2]) : 0;
    switch (view->stage) {
        case 0: {
            if (!canvas || !zox_valid(main_app) || !zox_has(main_app, ShadersReady) || !zox_valid(local_game)) {
                return;
            }
            nosounds = 0;   // hidden, it has none, and a music's time stands still
            const entity playlist = spawn_playlist(world, local_game);
            for (byte track = 0; track < 2; track++) {
                music_view_summary(view->seed, track);
                view->songs[track] = spawn_realm_song(world, playlist, view->seed, track, track);
            }
            view->frames = 0;
            view->stage++;
            break;
        }
        case 1:
            if (!tab) {
                open_music_editor(world, canvas, view->songs[0]);
                view->frames = 0;
                return;
            }
            music_view_shot(view, "1_start");
            break;
        case 2:
            if (!zox_getv(view->songs[0], MusicEnabled)) {
                music_view_play_from(world, view->songs[0], 0.4f);
                view->frames = 0;
                return;
            }
            music_view_shot(view, "2_playing");
            break;
        case 3:
            open_music_editor(world, canvas, view->songs[1]);
            spawn_inspector(world, canvas, dbg_player, view->songs[1]);
            view->frames = 0;
            view->stage++;
            break;
        case 4:
            if (!zox_getv(view->songs[1], MusicEnabled)) {
                pan_view_zoom(world, zox_get_child_by_id(world, tab, zox_id(MusicRoll)), -2, int2_zero);
                music_view_play_from(world, view->songs[1], 0.4f);
                view->frames = 0;
                return;
            }
            music_view_shot(view, "3_town");
            break;
        default:
            engine_end();
    }
}

void music_view_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(MusicView);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(MusicView, view);
        music_view_step(world, &view->value);
    }
    zox_sys_on_end();
} zoxd_system(music_view_system);

static void process_launch_music_view(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (!launch_argument(world, it->entities[i], zox_lookup(world, "editor"), argv)) {
            continue;
        }
        const entity e = zox_lookup(world, "music_view");
        music_view* view = &zox_getm(e, MusicView)->value;
        if (!strcmp(argv[1], "--view-music")) {
            view->seed = int_max(0, atoi(argv[2]));
            zox_add(e, ViewMusic);
        } else if (!strcmp(argv[1], "--view-music-out")) {
            snprintf(view->out, sizeof(view->out), "%s", argv[2]);
        }
    }
}

static void spawn_music_view(ecs* world) {
    zoxd(MusicView);
    zoxd_tag(ViewMusic);
    zox_system_1(
        music_view_system,
        zoxp_dbg_end,
        [out] editor.MusicView,
        [none] editor.ViewMusic
    );
    static const char* launch_args[] = { "--view-music", "--view-music-out" };
    spawn_launch_args(world, zox_lookup(world, "editor"), launch_args, 2);
    zox_on_add(process_launch_music_view, [none] args.ArgInvoke);
    const entity e = zox_new();
    zox_set_name(e, "music_view");
    zox_set(e, MusicView, { { .out = "." } });
}
