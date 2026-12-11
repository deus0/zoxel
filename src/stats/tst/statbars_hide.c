#ifndef zox_module_universe
// tst: statbars_hide, the player's stat bars each hide when their stat doesn't change, pop back in when it does
//  (AutoHide on each bar, ui_poke), the panel itself stays, fitting its shown bars; the soul (level) bar never hides
//  - as they spawn, each bar is hidden if its stat is full, shown if not (read then, not assumed)
//  - its stats filled (nothing regenerates), waits for every bar to hide, shrunk to nothing
//  - hurts the player: its health bar shows again at full size, the others stay hidden
//  - saves tst/statbars_hide.bmp idle (the panel fit to its soul bar)
//  - run: bash bsh/tst.sh statbars_hide
byte zox_tst_hide_stage = 0;
double zox_tst_hide_time = 0;
int zox_tst_hide_frames = 0;
byte zox_tst_hide_hid = 0;          // every bar hidden and shrunk once idle
float zox_tst_hide_health = -1;     // its health bar's scale once hurt
int zox_tst_hide_others = 0;        // the other bars still hidden then
int zox_tst_hide_bars = 0;
byte zox_tst_hide_panel = 0;        // the panel hid (it shouldn't)
int zox_tst_hide_height_idle = 0, zox_tst_hide_height_hurt = 0, zox_tst_hide_bar_height = 0;    // the panel's, fitting its shown bars
byte zox_tst_hide_soul = 0;         // the soul (level) bar still shown
int zox_tst_hide_health_settled = 0;
int zox_tst_hide_start_full = 0;    // bars whose stat was full as they spawned
int zox_tst_hide_start_wrong = 0;   // bars shown though full, or hidden though not

// as they spawn: a full stat's bar hidden, another's shown
static inline int zox_tst_hide_start(ecs* world, entity e) {
    int count = 0;
    if (zox_has(e, AutoHide) && zox_has(e, Statbar)) {
        const entity stat = zox_get_link(world, e, StatLink);
        if (zox_valid(stat) && zox_has(stat, StatState)) {
            count++;
            const float value = zox_getv(stat, StatValue);
            const float max = zox_getv(stat, StatValueMax);
            const byte full = max > 0 && value >= max;
            const byte hidden = zox_has(e, AutoHidden) && zox_getv(e, LocalScale1) < 0.01f;
            zox_tst_hide_start_full += full;
            if (full != hidden) {
                zox_tst_hide_start_wrong++;
                zox_log("[tst]   [%s] at [%.1f/%.1f] started %s", zox_get_name(stat), value, max, hidden ? "hidden" : "shown");
            }
        }
    }
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            count += zox_tst_hide_start(world, it.entities[i]);
        }
    }
    return count;
}

static inline entity zox_tst_statbars(ecs* world) {
    const entity canvas = zox_get_link(world, dbg_player, CanvasLink);
    return zox_valid(canvas) ? zox_get_child_by_id(world, canvas, zox_id(StatBars)) : 0;
}

// idle as long as they hide after, once: each bar's last change moved back its delay (it hid after waiting it, 5s)
static inline void zox_tst_hide_fast_forward(ecs* world, entity e) {
    if (zox_has(e, AutoHide) && zox_has(e, Statbar) && zox_has(e, AutoHideTime)) {
        zox_setv(e, AutoHideTime, zox_current_time - zox_getv(e, AutoHide) - 0.01);
    }
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            zox_tst_hide_fast_forward(world, it.entities[i]);
        }
    }
}

// the panel's bars (AutoHide), how many are hidden, and the health bar
int zox_tst_hide_health_index = -1;  // the health bar's place in the panel, second after the soul (it came anywhere)

static inline int zox_tst_hide_scan(ecs* world, entity e, int* hidden, entity* health) {
    int count = 0;
    if (zox_has(e, AutoHide) && zox_has(e, Statbar)) {
        count++;
        *hidden += zox_has(e, AutoHidden) && zox_getv(e, LocalScale1) < 0.01f;
        const entity stat = zox_get_link(world, e, StatLink);
        if (zox_valid(stat) && zox_has(stat, StatHealth)) {
            *health = e;
        }
    }
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            count += zox_tst_hide_scan(world, it.entities[i], hidden, health);
        }
    }
    return count;
}

// its soul (level) bar: shown, full size, never hiding
static inline byte zox_tst_hide_soul_shown(ecs* world, entity e) {
    if (zox_has(e, Statbar)) {
        const entity stat = zox_get_link(world, e, StatLink);
        if (zox_valid(stat) && zox_has(stat, StatLevel)) {
            const float scale = zox_has(e, LocalScale1) ? zox_getv(e, LocalScale1) : 1;
            return !zox_has(e, AutoHide) && !zox_has(e, AutoHidden) && fabsf(scale - 1) < 0.01f;
        }
    }
    byte found = 0;
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count && !found; i++) {
            found = zox_tst_hide_soul_shown(world, it.entities[i]);
        }
    }
    return found;
}

byte zox_tst_statbars_hide_ready(ecs* world) {
    if (!zox_tst_hide_stage) {
        if (!zox_tst_player_spawn_ready(world) || !zox_valid(zox_tst_statbars(world))) {
            return 0;
        }
        // the bars as they spawned, once they're there
        zox_tst_waiting = "the stat bars";
        zox_tst_hide_start_full = zox_tst_hide_start_wrong = 0;
        if (!zox_tst_hide_start(world, zox_tst_statbars(world))) {
            return 0;
        }
        zox_log("[tst] [metric] statbars_hide [%i] bars full as they spawned", zox_tst_hide_start_full);
        // its stats full, nothing regenerates (energy and mana start low)
        const entity character = zox_tst_player_character(world);
        entity stats[zox_children_capacity];
        const uint stats_count = zox_get_children_by_id(world, character, stats, zox_children_capacity, zox_id(Stat));
        for (uint i = 0; i < stats_count; i++) {
            if (zox_has(stats[i], StatState)) {
                zox_setv(stats[i], StatValue, zox_getv(stats[i], StatValueMax));
            }
        }
        zox_tst_hide_stage = 1;
        zox_tst_hide_time = zox_current_time;
    }
    const entity panel = zox_tst_statbars(world);
    if (!zox_valid(panel)) {
        return 1;
    }
    zox_tst_progress(zox_tst_hide_stage);
    zox_tst_hide_panel |= zox_has(panel, AutoHidden);
    int hidden = 0;
    entity health = 0;
    zox_tst_hide_bars = zox_tst_hide_scan(world, panel, &hidden, &health);
    if (zox_tst_hide_stage == 1) {
        zox_tst_waiting = "the stat bars to hide";
        // a few frames after its stats were filled (their bars poked), not waiting out their delay; one still poked
        //  after stays shown, as it would
        if (++zox_tst_hide_frames == 4) {
            zox_tst_hide_fast_forward(world, panel);
        }
        if (zox_tst_hide_bars && hidden == zox_tst_hide_bars) {
            zox_tst_hide_hid = 1;
            zox_tst_hide_height_idle = zox_getv(zox_get_child_by_id(world, panel, zox_id(WindowBody)), LayoutSize).y;
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("statbars_hide.bmp"));
            zox_tst_hide_bar_height = zox_valid(health) ? zox_getv(health, LayoutSize).y : 0;
            zox_tst_hide_health_index = zox_valid(health) && zox_has(health, ChildIndex) ? zox_getv(health, ChildIndex) : -1;
            // hurt: its health changes, its bar pokes itself
            const entity character = zox_tst_player_character(world);
            const entity stat = zox_get_child_by_id(world, character, zox_id(StatHealth));
            zox_setv(stat, StatValue, zox_getv(stat, StatValue) - 1);
            zox_tst_hide_stage = 2;
            zox_tst_hide_time = zox_current_time;
        }
        return zox_current_time - zox_tst_hide_time > statbars_hide_time + 10;
    }
    zox_tst_waiting = "the health bar to show";
    const byte shown = zox_valid(health) && !zox_has(health, AutoHidden) && hidden == zox_tst_hide_bars - 1 &&
        fabsf(zox_getv(health, LocalScale1) - 1) < 0.01f;
    zox_tst_hide_health_settled = shown ? zox_tst_hide_health_settled + 1 : 0;
    if (zox_tst_hide_health_settled < 3) {
        return 0;
    }
    zox_tst_hide_health = zox_getv(health, LocalScale1);
    zox_tst_hide_others = hidden;
    zox_tst_hide_height_hurt = zox_getv(zox_get_child_by_id(world, panel, zox_id(WindowBody)), LayoutSize).y;
    zox_tst_hide_soul = zox_tst_hide_soul_shown(world, panel);
    return 1;
}

void zox_tst_statbars_hide_check(ecs* world) {
    (void) world;
    zox_log("[tst] [metric] statbars_hide [%i] bars, [%i] others hidden after a hit", zox_tst_hide_bars, zox_tst_hide_others);
    zox_tst_check(!zox_tst_hide_start_wrong, "[%i] bars started shown though full, or hidden though not", zox_tst_hide_start_wrong);
    zox_tst_check(zox_tst_hide_hid, "the stat bars didn't all hide after [%.0f] seconds idle", statbars_hide_time);
    zox_tst_check(zox_tst_hide_health_index == 1, "the health bar is [%i] in the panel, not second (after the soul)", zox_tst_hide_health_index);
    zox_tst_check(fabsf(zox_tst_hide_health - 1) < 0.01f, "hurt, the health bar came back at [%.2f], not 1", zox_tst_hide_health);
    zox_tst_check(zox_tst_hide_others == zox_tst_hide_bars - 1, "hurt, [%i] of [%i] bars stayed hidden, all but health should",
        zox_tst_hide_others, zox_tst_hide_bars);
    zox_tst_check(!zox_tst_hide_panel, "the panel hid, only its bars should");
    zox_log("[tst] [metric] statbars_hide its body [%i] tall idle, [%i] hurt, a bar [%i]", zox_tst_hide_height_idle,
        zox_tst_hide_height_hurt, zox_tst_hide_bar_height);
    zox_tst_check(zox_tst_hide_soul, "the soul (level) bar isn't shown");
    // idle only the soul shows, hurt the health too: a bar and its gap taller
    zox_tst_check(zox_tst_hide_height_idle == zox_tst_hide_bar_height + 2 * statbars_panel_padding_y,
        "idle the panel is [%i] tall, not one bar's [%i]", zox_tst_hide_height_idle, zox_tst_hide_bar_height + 2 * statbars_panel_padding_y);
    zox_tst_check(zox_tst_hide_height_hurt - zox_tst_hide_height_idle == zox_tst_hide_bar_height + statbars_bar_padding,
        "hurt the panel grew [%i], not a bar and its gap [%i]", zox_tst_hide_height_hurt - zox_tst_hide_height_idle,
        zox_tst_hide_bar_height + statbars_bar_padding);
}

void zox_tsts_statbars_hide(ecs* world) {
    zox_tst_add("statbars_hide", zox_tst_statbars_hide_ready, zox_tst_statbars_hide_check, 120);
    zox_tst_set_setup("statbars_hide", zox_tst_level_setup, 0);
    zox_tst_set_app("statbars_hide");
}
#endif
