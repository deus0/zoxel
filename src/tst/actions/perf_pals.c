// perf: perf_pals, what pals cost a frame, in the player's place, still: none, many put away, some out, and none again
//  - stored should cost nothing: all of one's disabled, no system sees it
//  - its numbers: bash bsh/tst.sh perf_pals --release
typedef struct {
    const char* label;
    int stored, out;
} zox_tst_pf_run;
const zox_tst_pf_run zox_tst_pf_runs[] = {
    { "none", 0, 0 },
    { "200 stored", 200, 0 },
    { "200 stored, 2 out", 198, 2 },
    { "200 stored, 6 out", 194, 6 },
    { "200 stored, 20 out", 180, 20 },
    { "200 stored again", 200, 0 },
    { "none again", 0, 0 },
};
#define zox_tst_pf_count (int) (sizeof(zox_tst_pf_runs) / sizeof(zox_tst_pf_runs[0]))
#define zox_tst_pf_pals 200
#define zox_tst_pf_settle 180
#define zox_tst_pf_frames 300
int zox_tst_pf_at = -1, zox_tst_pf_frame = 0, zox_tst_pf_made = 0;
double zox_tst_pf_began = 0, zox_tst_pf_ms[zox_tst_pf_count], zox_tst_pf_cpu[zox_tst_pf_count];
entity zox_tst_pf_all[zox_tst_pf_pals];

static double zox_tst_pf_systems_ms(ecs* world) {
    double ms = 0;
    for (int i = 0; i < zox_tst_profile_systems_count; i++) {
        const char* name = zox_get_name(zox_tst_profile_systems[i].system);
        ms += name && (!strncmp(name, "pal_", 4) || !strncmp(name, "pals_", 5)) ? zox_tst_profile_systems[i].frame_ms : 0;
    }
    return ms;
}

byte zox_tst_perf_pals_ready(ecs* world) {
    zox_tst_profile_frame(world);
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    zox_tst_progress((zox_tst_pf_at + 1) * 10000 + zox_tst_pf_frame++);
    const entity character = zox_tst_player_character(world), player = zox_players[0];
    if (zox_tst_pf_at < 0) {
        zox_tst_waiting = "the terrain";
        if (zox_tst_pf_frame == 1) {
            is_warn_capacity = 0;       // the minimap's markers, warned each frame: its log's time isn't a pal's
            zox_tst_pj_floor(world, character);
            zox_tst_pf_began = zox_current_time;
        }
        if (zox_current_time - zox_tst_pf_began < 6) {
            return 0;
        }
        zox_tst_pf_at = 0;
        zox_tst_pf_frame = 0;
        return 0;
    }
    if (zox_tst_pf_at >= zox_tst_pf_count) {
        return 1;
    }
    const zox_tst_pf_run* run = &zox_tst_pf_runs[zox_tst_pf_at];
    zox_tst_waiting = run->label;
    zox_tst_pj_place(world, character, 0.5f, 0.5f);
    if (zox_tst_pf_at == 1 && zox_tst_pf_made < zox_tst_pf_pals * 2) {
        // two a frame made, theirs the next: not saved, it's their being there that's measured
        for (int k = 0; k < 2 && zox_tst_pf_made < zox_tst_pf_pals; k++) {
            const entity e = zox_tst_pj_slime(world, zox_get_link(world, character, RealmLink), 100 + zox_tst_pf_made, 3, 0.5f);
            zox_link(world, e, AllyLink, character);        // or that many at once are the end of them
            zox_tst_pf_all[zox_tst_pf_made++] = e;
        }
        if (zox_tst_pf_frame > zox_tst_pf_pals / 2 + 30) {
            for (int k = 0; k < 4 && zox_tst_pf_made < zox_tst_pf_pals * 2; k++) {
                const entity e = zox_tst_pf_all[zox_tst_pf_made++ - zox_tst_pf_pals];
                pal_own(world, player, e);
                zox_remove(e, PalJournalBind);
                pal_hold(world, e);
                zox_remove(e, PalCaptive);
                pal_put_away(world, e);
            }
        }
        if (zox_tst_pf_made == zox_tst_pf_pals * 2) {
            zox_tst_pf_frame = 1;
        }
        return 0;
    }
    if (zox_tst_pf_frame == 2) {
        pal_limit = run->out;
        for (int i = 0; i < zox_tst_pf_made / 2; i++) {
            const entity e = zox_tst_pf_all[i];
            if (!run->stored && !run->out) {
                zox_delete(e);
            } else if (i < run->out && !zox_has(e, PalSummoned)) {
                const char* why = pal_summon(world, player, e);
                zox_tst_check(!why, "[%i] doesn't come out: %s", i, why);
            } else if (i >= run->out) {
                pal_dismiss(world, e);
            }
        }
    } else if (zox_tst_pf_frame == zox_tst_pf_settle) {
        zox_tst_check((int) pals_out(world, player) == run->out, "[%s] has [%i] out", run->label, (int) pals_out(world, player));
        zox_tst_pf_began = get_time_ms();
    } else if (zox_tst_pf_frame > zox_tst_pf_settle) {
        zox_tst_pf_cpu[zox_tst_pf_at] += zox_tst_pf_systems_ms(world) / zox_tst_pf_frames;
    }
    if (zox_tst_pf_frame == zox_tst_pf_settle + zox_tst_pf_frames) {
        zox_tst_pf_ms[zox_tst_pf_at++] = (get_time_ms() - zox_tst_pf_began) / zox_tst_pf_frames;
        zox_tst_pf_frame = 0;
    }
    return 0;
}

void zox_tst_perf_pals_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_pf_at == zox_tst_pf_count, "it stopped at run [%i]", zox_tst_pf_at);
    const double none = (zox_tst_pf_ms[0] + zox_tst_pf_ms[zox_tst_pf_count - 1]) / 2;
    for (int i = 0; i < zox_tst_pf_at; i++) {
        zox_log("[tst] [metric] perf_pals [%s]: [%.3fms] a frame, [%+.3fms] over none, the pals' systems [%.4fms]",
            zox_tst_pf_runs[i].label, zox_tst_pf_ms[i], zox_tst_pf_ms[i] - none, zox_tst_pf_cpu[i]);
    }
}
