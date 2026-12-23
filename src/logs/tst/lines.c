// tst: game_log_lines, a log's lines added at once come on its player's screen one at a time, then fade
//  - eight lines in one frame: never two more on screen from a frame to the next, game_log_interval apart
//  - they stack from the bottom left, the newest lowest, at most game_log_lines_max; their delays run out and they go
//  - the menu canvas, no game: the wait and the delays are set to 0, the fade system runs at its end time
//  - run: bash bsh/tst.sh game_log_lines
static int zox_tst_gll_stage, zox_tst_gll_frames, zox_tst_gll_seen, zox_tst_gll_jumps, zox_tst_gll_bad, zox_tst_gll_open;
static int zox_tst_gll_early, zox_tst_gll_after = -1;
static entity zox_tst_gll_log, zox_tst_gll_last;

static byte zox_tst_game_log_lines_ready(ecs* world) {
    const entity player = zox_players[0];
    const entity canvas = zox_valid(player) ? zox_get_link(world, player, CanvasLink) : 0;
    zox_tst_waiting = "the player's canvas";
    if (!zox_valid(canvas)) {
        return 0;
    }
    zox_tst_progress(zox_tst_gll_stage * 1000 + ++zox_tst_gll_frames);
    if (zox_tst_gll_stage == 0) {
        const entity character = zox_new();
        zox_set_link(world, character, PlayerLink, player);
        zox_tst_gll_log = spawn_game_log(world, character, player);
        char text[16];
        for (int i = 0; i < 8; i++) {
            snprintf(text, sizeof(text), "line %i", i);
            game_log_add(world, character, zox_id(GameLogCombat), text, 0);
        }
        zox_tst_gll_stage = 1;
        return 0;
    }
    entity_array_d* lines = zox_children_collect(world, canvas, zox_id(GameLogLine));
    int open = 0;
    entity lowest = 0;
    for (size_t i = 0; i < lines->size; i++) {
        const entity e = lines->data[i];
        if (!zox_has(e, UIClosing)) {
            open++;
            lowest = !lowest || zox_getv(e, LayoutPosition).y < zox_getv(lowest, LayoutPosition).y ? e : lowest;
        }
    }
    const int all = lines->size;
    dispose_entity_array_d(lines);
    if (zox_tst_gll_stage == 1) {
        zox_tst_waiting = "the lines to come on screen";
        const ordered_children entries = zox_get_ordered_children(world, zox_tst_gll_log);
        int seen = 0;
        for (int i = 0; i < entries.length; i++) {
            seen += !zox_has(entries.value[i], GameLogNew);
        }
        zox_tst_gll_jumps += seen > zox_tst_gll_seen + 1;
        if (seen > zox_tst_gll_seen) {
            // the newest is a new element, the lowest
            zox_tst_gll_bad += lowest == zox_tst_gll_last;
            zox_tst_gll_last = lowest;
            zox_tst_gll_early += zox_getv(zox_tst_gll_log, EventTime) != game_log_interval;
            zox_setv(zox_tst_gll_log, EventTime, 0);
        }
        zox_tst_gll_seen = seen;
        zox_tst_gll_open = int_max(zox_tst_gll_open, open);
        if (seen < 8) {
            return 0;
        }
        zox_each_begin(EventInput);
            zox_each_o(EventInput, input);
            if (zox_valid(input->value) && zox_has(input->value, GameLogLine)) {
                zox_setv(e, EventTime, 0);
            }
        zox_each_end();
        zox_tst_gll_stage = 2;
        return 0;
    }
    if (zox_tst_gll_stage == 2) {
        zox_tst_waiting = "the lines to start fading";
        if (!open) {
            zox_tst_animation_run_at(world, zox_id(lerp_float_system), zox_current_time + game_log_fade_time + 0.1);
            zox_tst_gll_stage = 3;
        }
        return 0;
    }
    zox_tst_waiting = "the faded lines to go";
    zox_tst_gll_after = all;
    return !all;
}

static void zox_tst_game_log_lines_check(ecs* world) {
    (void) world;
    zox_tst_check(!zox_tst_gll_jumps, "more than one line came on screen in a frame, [%i] times", zox_tst_gll_jumps);
    zox_tst_check(!zox_tst_gll_early, "[%i] lines didn't start the wait for the next", zox_tst_gll_early);
    zox_tst_check(!zox_tst_gll_bad, "the newest line wasn't the lowest, [%i] times", zox_tst_gll_bad);
    zox_tst_check(zox_tst_gll_open == game_log_lines_max, "[%i] lines up at most, not [%i]", zox_tst_gll_open, game_log_lines_max);
    zox_tst_check(!zox_tst_gll_after, "[%i] lines left after their fade", zox_tst_gll_after);
}
