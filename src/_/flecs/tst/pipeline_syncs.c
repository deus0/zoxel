// tst: pipeline_syncs, logs the pipeline as it runs in game: its systems in order, by phase, and its merges
//  - a merge (sync point) is where flecs waits for every worker and applies the deferred commands
//  - flecs merges when execution switches between multi threaded and main thread (or immediate) systems,
//    and when a system reads what another wrote through commands, not between phases
//  - a main thread system between multi threaded ones adds 2 merges and leaves the other cores waiting, those
//    are listed (not barriers, zox_phase_barrier): keep main thread systems together (zoxp_spawn), make the
//    rest multi threaded, see doc/thread_safety.md
//  - how to read a pipeline's sync points: ecs_pipeline_stats_get, its systems with a 0 at each merge
//  - systems that read another's output through a query of their own (flecs can't see it, so it doesn't make them
//    wait): each after its writer with a merge between (zox_tst_pipeline_ordered); chunk culling read the camera
//    planes while their worker still wrote them, chunks beside the camera hidden a frame (2026-12-21)
//  - run: bash bsh/tst.sh pipeline_syncs

#define zox_tst_pipeline_merges_max 13

static const char* zox_tst_pipeline_phase_name(ecs* world, entity system) {
    const entity phase = ecs_get_target(world, system, EcsDependsOn, 0);
    return phase ? ecs_get_name(world, phase) : "?";
}

static inline byte zox_tst_pipeline_is_mt(ecs* world, entity system) {
    const ecs_system_t* s = ecs_system_get(world, system);
    return s && s->multi_threaded && !s->immediate;
}

// a writer and the system that reads what it wrote through a query of its own
static const char* zox_tst_pipeline_ordered[][2] = {
    { "balance_system", "loose3_system" },  // a skeleton pushes its body (Acceleration3D): the contacts count every push
    { "loose3_system", "friction3_system" },    // and the body, stepped by another worker, has what they give it
    { "transform3_children_system", "chunk_frustum_system" },   // the cameras it culls by
    { "portal_views_system", "chunk_frustum_system" },  // and the ones past portals
    { "chunk_frustum_system", "camera_render3_system" },    // its Invisible tags, the draws filter them
    { "sound_gain_system", "mixer_sum_system" },    // every sound's samples
    { "transform3_children_system", "sound_read_system" },  // its source and listener placed
};

// the reader after its writer with a merge between them (every worker done writing), else it logs why
static inline byte zox_tst_pipeline_merged_between(const entity* systems, int count, ecs* world, const char* writer,
    const char* reader)
{
    int at_writer = -1, at_reader = -1, merge = -1;
    for (int i = 0; i < count; i++) {
        if (!systems[i]) {
            if (at_writer >= 0 && merge < 0) {
                merge = i;
            }
            continue;
        }
        const char* name = ecs_get_name(world, systems[i]);
        if (name && !strcmp(name, writer)) {
            at_writer = i;
        } else if (name && !strcmp(name, reader)) {
            at_reader = i;
        }
    }
    if (at_writer < 0 || at_reader < 0) {
        zox_log("[pipeline] [%s] or [%s] isn't in the pipeline", writer, reader);
        return 0;
    }
    if (at_reader < at_writer || merge < 0 || merge > at_reader) {
        zox_log("[pipeline] [%s] reads [%s]'s output with no merge between them (a race)", reader, writer);
        return 0;
    }
    return 1;
}

// for a module's own test, its bodies keeping both systems in the pipeline: a race that's short is seen here every time
byte zox_tst_merged_between(ecs* world, const char* writer, const char* reader) {
    ecs_pipeline_stats_t stats = { 0 };
    const byte merged = ecs_pipeline_stats_get(world, ecs_get_pipeline(world), &stats) && zox_tst_pipeline_merged_between(
        ecs_vec_first_t(&stats.systems, entity), ecs_vec_count(&stats.systems), world, writer, reader);
    ecs_pipeline_stats_fini(&stats);
    return merged;
}

void zox_tst_pipeline_syncs_check(ecs* world) {
    ecs_pipeline_stats_t stats = { 0 };
    const byte got = ecs_pipeline_stats_get(world, ecs_get_pipeline(world), &stats);
    zox_tst_check(got, "no pipeline stats");
    if (!got) {
        return;
    }
    const entity* systems = ecs_vec_first_t(&stats.systems, entity);
    const int count = ecs_vec_count(&stats.systems);
    int merges = 0;
    int system_count = 0;
    int sandwiched = 0;
    // the pipeline, one line per phase: systems in order, [1] main thread, [!] immediate, | a merge
    char line[512];
    int length = 0;
    const char* phase_name = NULL;
    for (int i = 0; i < count; i++) {
        const entity system = systems[i];
        if (!system) {
            merges++;
            length += snprintf(line + length, sizeof(line) - length, " |");
            continue;
        }
        system_count++;
        const char* phase = zox_tst_pipeline_phase_name(world, system);
        if (!phase_name || strcmp(phase, phase_name)) {
            if (phase_name) {
                zox_log("[pipeline] %s:%s", phase_name, line);
            }
            phase_name = phase;
            length = 0;
            line[0] = 0;
        }
        const ecs_system_t* s = ecs_system_get(world, system);
        const char* tag = !s ? "?" : (s->immediate ? "[!]" : (s->multi_threaded ? "" : "[1]"));
        // wrap long phases, logs clamp long lines
        if (length > 300) {
            zox_log("[pipeline] %s:%s", phase_name, line);
            length = 0;
            line[0] = 0;
        }
        length += snprintf(line + length, sizeof(line) - length, " %s%s", tag, ecs_get_name(world, system));
        // a main thread system between multi threaded ones: 2 merges for one system
        if (s && !s->multi_threaded && !s->immediate) {
            entity before = 0, after = 0;
            for (int j = i - 1; j >= 0; j--) if (systems[j]) { before = systems[j]; break; }
            for (int j = i + 1; j < count; j++) if (systems[j]) { after = systems[j]; break; }
            const char* name = ecs_get_name(world, system);
            const byte is_barrier = name && (strstr(name, "_write") || strstr(name, "_wait"));
            if (!is_barrier && before && after &&
                zox_tst_pipeline_is_mt(world, before) && zox_tst_pipeline_is_mt(world, after)) {
                sandwiched++;
                zox_log("[pipeline] main thread between multi threaded (2 merges): [%s] in [%s]",
                    ecs_get_name(world, system), phase);
            }
        }
    }
    if (phase_name) {
        zox_log("[pipeline] %s:%s", phase_name, line);
    }
    zox_log("[tst] [metric] pipeline systems [%i] observers [%i] merges [%i] main thread between multi threaded [%i]",
        system_count, zox_observer_timings_count, merges, sandwiched);
    // guards, raise with a reason: 11 merges (2026-11-12), one per op from spawn to the end of the frame, and
    //  zox_tst_system (immediate, only on with --tst or --profile, games have 10); 12 with zoxp_bodies_sync (2026-12-14,
    //  bones as bodies after every pose: doc/design/physics.md Bodies); 14 with saves (2026-12-19): its writable world
    //  steps (save_identify_system, the player's character_journal_system), immediate, in zoxp_writable,
    //  no workers waiting on them; 13 with zoxp_end before zoxp_cleanup (2026-12-19): render, time and present one
    //  main thread op, the resets after (doc/engine/systems.md Audit); 14 with pals_journal_system (2026-12-25): the pals'
    //  journals, a writable world step beside the character's, no workers waiting on it; 16 with zoxp_contacts_sync and
    //  zoxp_physics_sync (2026-12-26): every push in before loose bodies are solved, theirs in before a body steps;
    //  15 with save_identify_system off till one asks for its ID,
    //  14 with character_journal_system off till one is asked for;
    //  13 without zoxp_bodies_sync, a skeleton's own worker poses its limbs and turns its bones
    zox_tst_check(merges <= zox_tst_pipeline_merges_max, "[%i] merges, over [%i]: a main thread system in a multi \
threaded phase? (listed above)", merges, zox_tst_pipeline_merges_max);
    zox_tst_check(!sandwiched, "[%i] main thread systems between multi threaded ones", sandwiched);
    for (uint i = 0; i < sizeof(zox_tst_pipeline_ordered) / sizeof(zox_tst_pipeline_ordered[0]); i++) {
        zox_tst_check(zox_tst_pipeline_merged_between(systems, count, world, zox_tst_pipeline_ordered[i][0],
            zox_tst_pipeline_ordered[i][1]), "[%s] reads [%s]'s output with no merge between",
            zox_tst_pipeline_ordered[i][1], zox_tst_pipeline_ordered[i][0]);
    }
    ecs_pipeline_stats_fini(&stats);
}
