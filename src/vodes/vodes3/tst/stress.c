// tst: vox_instances_stress, many instanced vox meshes drawn at once (vox_instance_render_system: grass, minivoxes),
//  a stress test (bash bsh/tst.sh stress)
//  - a realm of its own (world_only.c, no game, no terrain shown), the fixture's single block model (vox_blocks.c): its
//    most detailed mesh on the gpu, its least in software
//  - in rounds, N instances of it in a grid in front of a viewport camera (all in view), held for frames; each round
//    repeated (spawned, drawn, deleted) zox_tst_stress_repeats times
//  - logs a round's spawn and delete ms (medians of its repeats), and every held frame's render system time (its cpu
//    side: gathering, uploads, draw calls) and frame time: median and spread (slowest - fastest)
//    (software rendering in tests: the gpu side is slow here, compare runs on one machine; --gpu for a real one)
//  - checks no held frame passes zox_tst_stress_frame_cap, every instance is drawn each frame (the last round: half
//    behind the camera, culled), and no gl errors (a mesh's instances past the uniform buffer's size
//    (zox_get_safe_ubo_size) overflowed it)
//  - run: bash bsh/tst.sh vox_instances_stress --gpu --release for real numbers (zox_tst_stress_counts=1000,8000 for
//    other rounds)
#define zox_tst_stress_rounds_max 8
#define zox_tst_stress_frame_cap 1000.0    // ms, the slowest held frame allowed (software, debug)
#define zox_tst_stress_repeats 3
#define zox_tst_stress_warmup 10
#define zox_tst_stress_frames 30
#define zox_tst_stress_samples (zox_tst_stress_repeats * zox_tst_stress_frames)
int zox_tst_stress_counts[zox_tst_stress_rounds_max] = { 1000, 4000, 16000, 16000 };
int zox_tst_stress_rounds = 4;   // the last with half behind the camera
byte zox_tst_stress_stage = 0;
int zox_tst_stress_round = 0, zox_tst_stress_repeat = 0, zox_tst_stress_frame = 0;
entity zox_tst_stress_mesh = 0, zox_tst_stress_camera = 0;
entity* zox_tst_stress_instances = NULL;
int zox_tst_stress_count = 0;
double zox_tst_stress_render_last = 0, zox_tst_stress_wall_last = 0;
uint zox_tst_stress_drawn_total = 0, zox_tst_stress_drawn_last = 0;
double zox_tst_stress_render_ms[zox_tst_stress_samples], zox_tst_stress_frame_ms[zox_tst_stress_samples];
double zox_tst_stress_spawn_ms[zox_tst_stress_repeats], zox_tst_stress_delete_ms[zox_tst_stress_repeats];
float zox_tst_stress_drawn[zox_tst_stress_rounds_max];
byte zox_tst_stress_gl_errors[zox_tst_stress_rounds_max];
double zox_tst_stress_slowest[zox_tst_stress_rounds_max];

// the fixture's single block model, its most detailed mesh on the gpu (least in software), 0 until there
static inline entity zox_tst_stress_find_mesh(ecs* world) {
    const entity model = zox_tst_vox_models[zox_tst_vox_single];
    if (!zox_valid(model) || !zox_has(model, VoxLods)) {
        return 0;
    }
    // software rendering (tests without --gpu): its least detailed, the most detailed took seconds a frame there
    const byte software = getenv("LIBGL_ALWAYS_SOFTWARE") != NULL;
    for (int k = 0; k < model_lods_max_length; k++) {
        const int d = software ? k : model_lods_max_length - 1 - k;
        const entity mesh = get_model_lod_mesh(world, model, d);
        if (zox_valid(mesh) && zox_has(mesh, MeshGPULink) && zox_getv(mesh, MeshGPULink).x &&
            mesh_index_count(world, mesh))
        {
            return mesh;
        }
    }
    return 0;
}

// a round's instances: a square grid ahead of the camera (it looks along -z from the origin), a quarter block apart,
//  far enough out to be all in view; behind: every other one behind the camera instead (culled)
static inline void zox_tst_stress_spawn(ecs* world, int count, byte behind) {
    const double begin = get_time_ms();
    zox_tst_stress_instances = malloc(sizeof(entity) * count);
    const int side = (int) ceilf(sqrtf((float) count));
    const float spacing = 0.25f;
    for (int i = 0; i < count; i++) {
        float3 p = { (i % side - side * 0.5f) * spacing, -3, -20 - (i / side) * spacing };
        if (behind && i % 2) {
            p.z = -p.z;
        }
        // from the instance prefab: every term vox_instance_render_system reads (built by hand, they missed its
        //  BlockBrightness once that was added, and none drew)
        const entity e = zox_ins(world, prefab_static_instance_mesh);
        zox_set(e, TransformMatrix, { float4x4_position(p) });
        zox_set_link(world, e, InstanceLink, zox_tst_stress_mesh);
        zox_tst_stress_instances[i] = e;
    }
    zox_tst_stress_count = count;
    zox_tst_stress_spawn_ms[zox_tst_stress_repeat] = get_time_ms() - begin;
}

static inline void zox_tst_stress_clear(ecs* world) {
    const double begin = get_time_ms();
    for (int i = 0; i < zox_tst_stress_count; i++) {
        zox_delete(zox_tst_stress_instances[i]);
    }
    free(zox_tst_stress_instances);
    zox_tst_stress_instances = NULL;
    zox_tst_stress_count = 0;
    zox_tst_stress_delete_ms[zox_tst_stress_repeat] = get_time_ms() - begin;
}

// the last of the default rounds puts half behind the camera
static inline byte zox_tst_stress_behind(int round) {
    return !getenv("zox_tst_stress_counts") && round == zox_tst_stress_rounds - 1;
}

// zox_tst_stress_counts=1000,8000: rounds of these counts instead
static inline void zox_tst_stress_read_counts() {
    const char* counts = getenv("zox_tst_stress_counts");
    if (!counts) {
        return;
    }
    zox_tst_stress_rounds = 0;
    for (const char* c = counts; *c && zox_tst_stress_rounds < zox_tst_stress_rounds_max; c++) {
        zox_tst_stress_counts[zox_tst_stress_rounds++] = atoi(c);
        while (c[1] && c[1] != ',') {
            c++;
        }
        if (c[1] == ',') {
            c++;
        }
    }
}

static inline void zox_tst_stress_view(ecs* world) {
    const float3 eye = { 0, 0, 0 };
    zox_tst_stress_camera = spawn_viewport_camera(world, main_app, eye,
        camera_look_at(eye, (float3) { 0, -3, -28 }), 90, viewport_grid_cell(0, 1, 1));
    nohud = 1;
    const entity game_view = zox_valid(main_cameras[0]) ? zox_get_link(world, main_cameras[0], RenderTextureLink) : 0;
    if (zox_valid(game_view)) {
        zox_setv(game_view, Invisible, 1);
    }
    zox_log("[tst] vox_instances_stress: a draw call holds [%i] instances (the uniform buffer), the mesh has [%i] triangles",
        zox_get_safe_ubo_size(), mesh_index_count(world, zox_tst_stress_mesh) / 3);
}

// a round's numbers, once its repeats are done
static inline void zox_tst_stress_log(int r) {
    const int count = zox_tst_stress_counts[r];
    char what[64];
    zox_tst_stress_drawn[r] = zox_tst_stress_drawn_total / (float) zox_tst_stress_samples;
    snprintf(what, sizeof(what), "render_ms_%i%s", count, zox_tst_stress_behind(r) ? "_half_behind" : "");
    zox_tst_perf_rounds(what, zox_tst_stress_render_ms, zox_tst_stress_samples, "ms");
    snprintf(what, sizeof(what), "frame_ms_%i%s", count, zox_tst_stress_behind(r) ? "_half_behind" : "");
    zox_tst_perf_rounds(what, zox_tst_stress_frame_ms, zox_tst_stress_samples, "ms");
    zox_tst_stress_slowest[r] = zox_tst_stress_frame_ms[zox_tst_stress_samples - 1];  // sorted
    snprintf(what, sizeof(what), "spawn_ms_%i%s", count, zox_tst_stress_behind(r) ? "_half_behind" : "");
    zox_tst_perf_rounds(what, zox_tst_stress_spawn_ms, zox_tst_stress_repeats, "ms");
    snprintf(what, sizeof(what), "delete_ms_%i%s", count, zox_tst_stress_behind(r) ? "_half_behind" : "");
    zox_tst_perf_rounds(what, zox_tst_stress_delete_ms, zox_tst_stress_repeats, "ms");
    zox_log("[tst] [metric] vox_instances_stress [%i] instances: drawn [%.0f] a frame", count, zox_tst_stress_drawn[r]);
}

// a held frame: its render system and wall time, its instances drawn
static inline void zox_tst_stress_sample() {
    const double now = get_time_ms();
    if (zox_tst_stress_frame > zox_tst_stress_warmup) {
        const int i = zox_tst_stress_repeat * zox_tst_stress_frames + zox_tst_stress_frame - zox_tst_stress_warmup - 1;
        zox_tst_stress_render_ms[i] = zox_vox_instance_render_ms - zox_tst_stress_render_last;
        zox_tst_stress_frame_ms[i] = now - zox_tst_stress_wall_last;
        zox_tst_stress_drawn_total += zox_drawn_vox_instances - zox_tst_stress_drawn_last;
    }
    zox_tst_stress_render_last = zox_vox_instance_render_ms;
    zox_tst_stress_wall_last = now;
    zox_tst_stress_drawn_last = zox_drawn_vox_instances;
}

byte zox_tst_vox_instances_stress_ready(ecs* world) {
    if (!zox_tst_world_ready(world)) {
        return 0;
    }
    zox_tst_progress(zox_tst_stress_round * 1000 + zox_tst_stress_repeat * 100 + zox_tst_stress_frame);
    if (zox_tst_stress_stage == 0) {
        zox_tst_waiting = "the fixture block's mesh on the gpu";
        zox_tst_stress_mesh = zox_tst_stress_find_mesh(world);
        if (!zox_tst_stress_mesh) {
            return 0;
        }
        zox_tst_stress_read_counts();
        zox_tst_stress_view(world);
        zox_tst_stress_stage = 1;
        return 0;
    }
    zox_tst_waiting = "the rounds of instances";
    // the game's camera far under them, so only the test's draws them (each camera draws what it sees)
    if (zox_valid(main_cameras[0])) {
        zox_setv(main_cameras[0], Position3D, ((float3) { 0, -10000, 0 }));
    }
    const int r = zox_tst_stress_round;
    if (!zox_tst_stress_count) {
        check_opengl_error_unlogged();  // clear earlier ones, this round's own after
        zox_tst_stress_spawn(world, zox_tst_stress_counts[r], zox_tst_stress_behind(r));
        zox_tst_stress_frame = 0;
        return 0;
    }
    zox_tst_stress_frame++;
    zox_tst_stress_sample();
    if (zox_tst_stress_frame < zox_tst_stress_warmup + zox_tst_stress_frames) {
        return 0;
    }
    zox_tst_stress_gl_errors[r] |= check_opengl_error_unlogged();
    zox_tst_stress_clear(world);
    if (++zox_tst_stress_repeat < zox_tst_stress_repeats) {
        return 0;
    }
    zox_tst_stress_log(r);
    zox_tst_stress_repeat = 0;
    zox_tst_stress_drawn_total = 0;
    return ++zox_tst_stress_round >= zox_tst_stress_rounds;
}

void zox_tst_vox_instances_stress_check(ecs* world) {
    for (int r = 0; r < zox_tst_stress_rounds; r++) {
        // drawn counts every instance a camera draws, the test's camera sees them all (the main one is off)
        // all in view drawn; half behind: those culled
        const byte behind = zox_tst_stress_behind(r);
        const float expected = behind ? zox_tst_stress_counts[r] * 0.5f : zox_tst_stress_counts[r];
        zox_tst_check(fabsf(zox_tst_stress_drawn[r] - expected) < 1, "[%i] instances%s: [%.0f] drawn a frame, not [%.0f]",
            zox_tst_stress_counts[r], behind ? " (half behind)" : "", zox_tst_stress_drawn[r], expected);
        zox_tst_check(zox_tst_stress_slowest[r] <= zox_tst_stress_frame_cap, "[%i] instances: a frame took [%.0f]ms, over [%.0f]",
            zox_tst_stress_counts[r], zox_tst_stress_slowest[r], zox_tst_stress_frame_cap);
        zox_tst_check(!zox_tst_stress_gl_errors[r], "[%i] instances: gl errors (the uniform buffer holds [%i])",
            zox_tst_stress_counts[r], zox_get_safe_ubo_size());
    }
    if (zox_valid(zox_tst_stress_camera)) {
        zox_delete(zox_tst_stress_camera);
    }
}

void zox_tsts_vox_instances_stress() {
#ifndef zox_module_universe
    zox_tst_add("vox_instances_stress", zox_tst_vox_instances_stress_ready, zox_tst_vox_instances_stress_check, 180);
    zox_tst_set_setup("vox_instances_stress", NULL, 1);
    zox_tst_set_app("vox_instances_stress");
    zox_tst_set_stress("vox_instances_stress");
#endif
}
