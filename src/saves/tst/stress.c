#ifdef zox_linux
#include <sys/resource.h>
#endif

enum { save_stress_roots = 32 };
static const uint save_stress_percent[] = { 0, 1, 10, 100 };
static entity save_stress_owners[save_stress_roots];
static entity* save_stress_members;
static uint save_stress_count;
static uint save_stress_changed;
static uint save_stress_phase;
static ulong save_stress_bytes;
static double save_stress_start;
static double save_stress_notify_ms;
static double save_stress_tick;
static double save_stress_worst_frame;
static double save_stress_sync_ms;

static const char* save_stress_path(uint index) {
    char filename[48];
    snprintf(filename, sizeof(filename), "stress-%u.zox", index);
    return zox_tst_path(filename);
}

static long save_stress_peak_kib(void) {
#ifdef zox_linux
    struct rusage usage;
    if (!getrusage(RUSAGE_SELF, &usage)) return usage.ru_maxrss;
#endif
    return 0;
}

static byte zox_tst_save_journal_stress_ready(ecs* world) {
    zox_tst_progress(save_stress_phase);
    if (!save_stress_phase) {
        const char* count = getenv("zox_save_stress_count");
        const long requested = count ? strtol(count, NULL, 10) : 1000;
        if (requested != 1000 && requested != 10000 && requested != 100000 && requested != 1000000) {
            zox_tst_check(0, "use 1000, 10000, 100000, or 1000000 for zox_save_stress_count");
            return 1;
        }
        save_stress_count = (uint) requested;
        const char* unbudgeted = getenv("zox_save_stress_unbudgeted");
        if (unbudgeted && !strcmp(unbudgeted, "1")) zox_disable_process_skips = 1;
        save_stress_members = malloc(save_stress_count * sizeof(*save_stress_members));
        if (!save_stress_members) {
            zox_tst_check(0, "could not allocate the save stress fixture");
            return 1;
        }
        for (uint i = 0; i < save_stress_roots; i++) {
            const entity root = zox_new();
            save_stress_owners[i] = root;
            zox_add(root, Saver);
            // This fixture supplies disjoint identities so identity generation isn't part of the benchmark.
            zox_setv(root, ID, (ulong) i + 1);
        }
        for (uint i = 0; i < save_stress_count; i++) {
            const entity child = zox_new();
            save_stress_members[i] = child;
            zox_set_parent(world, child, save_stress_owners[i % save_stress_roots]);
            zox_setv(child, ID, (ulong) i + 1000);
            zox_setv(child, SaveTestInt, (int) i);
        }
        save_stress_start = get_time_ms();
        save_stress_tick = save_stress_start;
        for (uint i = 0; i < save_stress_roots; i++) {
            const char* path = save_stress_path(i);
            remove(path);
            const byte bound = save_journal_bind(world, save_stress_owners[i], path);
            zox_tst_check(bound, "could not bind stress journal [%u]", i);
            if (!bound) return 1;
        }
        save_stress_phase++;
        return 0;
    }

    const double now = get_time_ms();
    const double tick = now - save_stress_tick;
    if (tick > save_stress_worst_frame) save_stress_worst_frame = tick;
    save_stress_tick = now;
    ulong bytes = 0;
    double sync = 0;
    for (uint i = 0; i < save_stress_roots; i++) {
        const entity root = save_stress_owners[i];
        if (zox_has(root, SaveDirty)) return 0;
        const save_journal_state* state = zox_getv(root, SaveJournal);
        bytes += (ulong) state->committed;
        sync += state->sync_ms;
    }
    zox_log("[metric] save stress phase=%u worst_tick_ms=%.3f worker_sync_ms=%.3f",
        save_stress_phase, save_stress_worst_frame, sync - save_stress_sync_ms);
    const double elapsed = get_time_ms() - save_stress_start;
    if (save_stress_phase == 1) {
        zox_log("[metric] save stress count=%u stages=%d initial_ms=%.3f bytes=%llu peak_kib=%ld",
            save_stress_count, zox_stage_count(world), elapsed, (unsigned long long) bytes, save_stress_peak_kib());
    } else {
        const uint percentage = save_stress_percent[save_stress_phase - 2];
        const ulong written = bytes - save_stress_bytes;
        zox_log("[metric] save stress count=%u stages=%d dirty=%u changed=%u notify_ms=%.3f flush_ms=%.3f "
            "bytes=%llu total_bytes=%llu throughput_mib_s=%.3f peak_kib=%ld",
            save_stress_count, zox_stage_count(world), percentage, save_stress_changed,
            save_stress_notify_ms, elapsed, (unsigned long long) written, (unsigned long long) bytes,
            elapsed > 0 ? (double) written / elapsed * (1000.0 / (1024 * 1024)) : 0, save_stress_peak_kib());
        zox_tst_check(percentage ? written > 0 : written == 0,
            "wrong output size for the [%u%%] dirty population", percentage);
    }
    if (save_stress_phase > sizeof(save_stress_percent) / sizeof(save_stress_percent[0])) return 1;

    const uint change_count = save_stress_count / 100 * save_stress_percent[save_stress_phase - 1];
    const double notify = get_time_ms();
    for (uint i = 0; i < change_count; i++) {
        // 97 is coprime with the supported counts, spreading edits across the journals.
        const uint index = (uint) ((ulong) i * 97 % save_stress_count);
        zox_setv(save_stress_members[index], SaveTestInt, (int) (save_stress_phase * save_stress_count + index));
    }
    save_stress_start = get_time_ms();
    save_stress_tick = save_stress_start;
    save_stress_worst_frame = 0;
    save_stress_sync_ms = sync;
    save_stress_notify_ms = save_stress_start - notify;
    save_stress_changed = change_count;
    save_stress_bytes = bytes;
    save_stress_phase++;
    return 0;
}

static void zox_tst_save_journal_stress_check(ecs* world) {
    for (uint i = 0; i < save_stress_roots; i++) {
        if (save_stress_owners[i]) zox_delete(save_stress_owners[i]);
    }
    free(save_stress_members);
    uint values = 0;
    const double start = get_time_ms();
    for (uint i = 0; i < save_stress_roots; i++) {
        const char* path = save_stress_path(i);
        FILE* file = fopen(path, "rb");
        if (!file) continue;
        const entity root = save_tree_read(world, file);
        fclose(file);
        if (root) {
            iter children = zox_children(world, root);
            while (zox_children_next(children)) {
                for (int j = 0; j < children.count; j++) {
                    const entity child = children.entities[j];
                    const ulong id = zox_getv(child, ID);
                    const SaveTestInt* value = zox_get(child, SaveTestInt);
                    values += value && id >= 1000 && id < save_stress_count + 1000 &&
                        value->value == (int) (4 * save_stress_count + id - 1000);
                }
            }
            zox_delete(root);
        }
        remove(path);
    }
    zox_log("[metric] save stress count=%u stages=%d load_ms=%.3f verified=%u peak_kib=%ld",
        save_stress_count, zox_stage_count(world), get_time_ms() - start, values, save_stress_peak_kib());
    zox_tst_check(values == save_stress_count, "replayed [%u/%u] expected values", values, save_stress_count);
}
