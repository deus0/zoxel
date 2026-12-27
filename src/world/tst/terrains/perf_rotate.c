// tst: perf_rotate, the camera turns in place over loaded terrain: chunks swap in and out of its view every frame
//  - what it loads: chunk_frustum_system and the Invisible changes it makes (their table moves, the merges)
//  - waits for the player, then for streaming to settle (zox_tst_perf_busy), then turns the camera for
//    zox_tst_rotate_span: a whole turn every zox_tst_rotate_turn seconds, pitched up and down as it goes (by time,
//    the same views each run whatever the frame rate)
//  - logs its frames (frames.c), chunk_frustum_system and merges a frame, and chunks turned shown and hidden a frame;
//    checks only that chunks did turn (no speed limits, they'd flake)
//  - numbers: the real gpu, release, the same land and far:
//      zox_tst_seed=666 SDL_VIDEODRIVER=offscreen bash bsh/tests/perf.sh perf_rotate --release --gpu --vulkan
#define zox_tst_rotate_span 12000.0         // ms turning
#define zox_tst_rotate_turn 4.0             // seconds a whole turn
#define zox_tst_rotate_pitch 30.0           // degrees up and down
#define zox_tst_rotate_pitch_period 6.0     // seconds an up and down
double zox_tst_rotate_start = 0;
int zox_tst_rotate_settled = 0;
zox_tst_frames zox_tst_rotate_frames;
// the chunks hidden last frame, sorted, to count the ones that turned
entity* zox_tst_rotate_hidden = NULL;
int zox_tst_rotate_hidden_count = 0;
ulong zox_tst_rotate_shown_total = 0;
ulong zox_tst_rotate_hid_total = 0;
int zox_tst_rotate_counted = 0;

static int zox_tst_rotate_compare(const void* a, const void* b) {
    const entity x = *(const entity*) a, y = *(const entity*) b;
    return x < y ? -1 : x > y;
}

// hidden: an Invisible tag, or an Invisible byte that's on (before it was a tag)
static inline byte zox_tst_rotate_is_hidden(ecs* world, entity e) {
    if (!zox_has(e, Invisible)) {
        return 0;
    }
    if (!ecs_get_type_info(world, zox_id(Invisible))) {
        return 1;
    }
    const byte* value = ecs_get_id(world, e, zox_id(Invisible));
    return value && *value;
}

// counts the streamed chunks that turned shown and hidden since last frame (its time left out of the frame's)
static inline void zox_tst_rotate_count(ecs* world, byte count) {
    const double begin = get_time_ms();
    entity* hidden = NULL;
    int hidden_count = 0, hidden_max = 0;
    ecs_iter_t it = ecs_each_id(world, zox_id(StreamedChunk));
    while (ecs_each_next(&it)) {
        for (int i = 0; i < it.count; i++) {
            if (!zox_tst_rotate_is_hidden(world, it.entities[i])) {
                continue;
            }
            if (hidden_count == hidden_max) {
                hidden_max = hidden_max ? hidden_max * 2 : 256;
                hidden = realloc(hidden, sizeof(entity) * hidden_max);
            }
            hidden[hidden_count++] = it.entities[i];
        }
    }
    if (hidden_count) {
        qsort(hidden, hidden_count, sizeof(entity), zox_tst_rotate_compare);
    }
    if (count) {
        // a merge walk of the two sorted lists: in the new only turned hidden, in the old only turned shown
        int a = 0, b = 0;
        while (a < zox_tst_rotate_hidden_count || b < hidden_count) {
            if (b >= hidden_count || (a < zox_tst_rotate_hidden_count && zox_tst_rotate_hidden[a] < hidden[b])) {
                zox_tst_rotate_shown_total++;
                a++;
            } else if (a >= zox_tst_rotate_hidden_count || hidden[b] < zox_tst_rotate_hidden[a]) {
                zox_tst_rotate_hid_total++;
                b++;
            } else {
                a++;
                b++;
            }
        }
        zox_tst_rotate_counted++;
    }
    free(zox_tst_rotate_hidden);
    zox_tst_rotate_hidden = hidden;
    zox_tst_rotate_hidden_count = hidden_count;
    zox_tst_frames_exclude(&zox_tst_rotate_frames, get_time_ms() - begin);
}

static inline void zox_tst_rotate_look(ecs* world, double seconds) {
    const entity camera = zox_valid(dbg_player) ? zox_get_link(world, dbg_player, CameraLink) : 0;
    if (!zox_valid(camera) || !zox_has(camera, LocalRotation3D)) {
        return;
    }
    const float yaw = (float) (seconds / zox_tst_rotate_turn) * 2 * M_PI;
    const float pitch = sinf((float) (seconds / zox_tst_rotate_pitch_period) * 2 * M_PI) * zox_tst_rotate_pitch *
        degrees_to_radians;
    zox_setv(camera, LocalRotation3D, euler_to_quaternion((float3) { pitch, (is_camera_positive_z ? M_PI : 0) + yaw, 0 }));
}

byte zox_tst_perf_rotate_ready(ecs* world) {
    const double now = get_time_ms();
    if (!zox_tst_rotate_start) {
        if (!zox_tst_player_spawn_ready(world)) {
            return 0;
        }
        zox_tst_waiting = "streaming to settle";
        const int busy = zox_tst_perf_busy(world);
        zox_tst_progress(-busy);
        zox_tst_rotate_settled = busy ? 0 : zox_tst_rotate_settled + 1;
        if (zox_tst_rotate_settled < 3) {
            return 0;
        }
        zox_tst_rotate_start = now;
        zox_tst_frames_begin(world, &zox_tst_rotate_frames);
        zox_tst_rotate_count(world, 0);
        zox_tst_profile_frame(world);
        return 0;
    }
    zox_tst_waiting = "turning the camera";
    zox_tst_profile_frame(world);
    zox_tst_frames_tick(world, &zox_tst_rotate_frames);
    zox_tst_rotate_count(world, 1);
    zox_tst_rotate_look(world, (now - zox_tst_rotate_start) / 1000.0);
    zox_tst_progress(now - zox_tst_rotate_start);
    return now - zox_tst_rotate_start >= zox_tst_rotate_span;
}

void zox_tst_perf_rotate_check(ecs* world) {
    zox_tst_perf_scale("perf_rotate");
    zox_tst_frames* f = &zox_tst_rotate_frames;
    zox_tst_frames_log(world, f, "perf_rotate");
    double total = 0, slowest = 0;
    for (int i = 0; i < f->count; i++) {
        total += f->times[i];
        slowest = f->times[i] > slowest ? f->times[i] : slowest;
    }
    double frustum = 0;
    for (int i = 0; i < zox_tst_profile_systems_count; i++) {
        const char* name = zox_get_name(zox_tst_profile_systems[i].system);
        if (name && !strcmp(name, "chunk_frustum_system")) {
            frustum = zox_tst_profile_systems[i].sum_ms;
        }
    }
    const double frames = zox_tst_profile_sum_frames ? zox_tst_profile_sum_frames : 1;
    const double counted = zox_tst_rotate_counted ? zox_tst_rotate_counted : 1;
    zox_log("[tst] [metric] perf_rotate: frames [%i] fps average [%.1f] lowest low [%.2fms] chunk_frustum_system "
        "[%.3fms] merges [%.3fms] a frame, chunks turned shown [%.1f] hidden [%.1f] a frame", f->count,
        total ? 1000.0 * f->count / total : 0, slowest, frustum / frames, zox_tst_profile_sum_merges / frames,
        zox_tst_rotate_shown_total / counted, zox_tst_rotate_hid_total / counted);
    zox_tst_perf("frame_average", f->count ? total / f->count : 0, "ms");
    zox_tst_perf("frame_slowest", slowest, "ms");
    zox_tst_perf("chunk_frustum_system", frustum / frames, "ms");
    zox_tst_perf("merges", zox_tst_profile_sum_merges / frames, "ms");
    zox_tst_profile_log(world, "perf_rotate");
    zox_tst_check(f->count > 0, "no frames drawn");
    zox_tst_check(zox_tst_rotate_shown_total > 0, "no chunk turned shown as the camera turned");
    zox_tst_check(zox_tst_rotate_hid_total > 0, "no chunk turned hidden as the camera turned");
    zox_tst_frames_dispose(f);
    free(zox_tst_rotate_hidden);
    zox_tst_rotate_hidden = NULL;
}
