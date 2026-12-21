// tst: play_still, the whole game, the player spawned and standing still once the land settles, for
//  zox_tst_play_still_seconds (10 by default): nothing moves, so no chunk near the camera stops drawing
//  - each chunk material at render distance 1 drawn or not, frame to frame: one that drew, then draws nothing, is a
//    hole (logged with its meshes and the cameras' view of it); it fails on any
//  - the bug it holds (2026-12-21): culling read the camera planes while another worker still wrote them, the house
//    the player stood in hidden for a frame, 9 to 52 times in 30s at far 16 (pipeline_syncs checks that order too)
//  - logs what's still changing standing still: chunks meshing, swapping lods, lighting, each 10 frames
//  - zox_tst_play_still_gif=1: recorded too (play_still.gif), bash bsh/tools/blinks.sh counts its flicker
//  - run: bash bsh/tst.sh play_still --vulkan --gpu --release [--far 16 --vertical 3]
int zox_tst_play_still_stage = 0;
int zox_tst_play_still_settled = 0;
double zox_tst_play_still_began = 0;
int zox_tst_play_still_drawn = 0;
int zox_tst_play_still_samples = 0;
int zox_tst_play_still_busy[4];     // samples with chunks meshing, swapping, lighting, generating

// each chunk material near the camera (render distance 1) drawn or not, frame to frame: one that drew and now draws
//  nothing (no mesh shown or fading out, visible, with a count) is a hole, logged with each of its meshes' state
#define zox_tst_play_still_materials_max 4096
entity zox_tst_play_still_materials[2][zox_tst_play_still_materials_max];
byte zox_tst_play_still_drew[2][zox_tst_play_still_materials_max];
int zox_tst_play_still_materials_count[2];
int zox_tst_play_still_holes = 0;

static inline byte zox_tst_play_still_drawable(ecs* world, entity mesh) {
    if (zox_has(mesh, Disabled) && !zox_has(mesh, MeshFadeOut)) {
        return 0;
    }
    if (zox_getv(mesh, Invisible) || !zox_getv(mesh, MeshRenderCount)) {
        return 0;
    }
    return zox_has(mesh, GpuMesh) ? zox_getv(mesh, VaoGPULink) != 0 : zox_getv(mesh, MeshGPULink).x != 0;
}

static inline void zox_tst_play_still_log_material(ecs* world, entity material) {
    entity meshes[zox_chunk_meshes_max];
    const uint count = zox_get_children_by_id(world, material, meshes, zox_chunk_meshes_max, zox_id(ChunkMesh));
    zox_log("[tst] play_still:   material [%lu] active [%lu] preparing [%lu] meshes [%u]", material,
        zox_get_link(world, material, ActiveMesh), zox_get_link(world, material, PreparingMesh), count);
    for (uint i = 0; i < count; i++) {
        const entity m = meshes[i];
        zox_log("[tst] play_still:     mesh [%lu] depth [%i] disabled [%i] fade_out [%i] fading [%i] fade [%.2f] invisible [%i] "
            "count [%i] fence [%lu] built [%i] build [%i] dirty [%i]", m, zox_getv(m, RenderDepth), zox_has(m, Disabled),
            zox_has(m, MeshFadeOut), zox_has(m, MeshFading), mesh_fade_of(world, m), zox_getv(m, Invisible),
            zox_getv(m, MeshRenderCount), zox_has(m, MeshFence) ? zox_getv(m, MeshFence) : 0, zox_has(m, MeshBuilt),
            zox_has(m, BuildMesh), zox_has(m, MeshDirty));
    }
}

// the streamer cameras' view of a chunk as chunk_frustum_system tests it, each of its three tests
static inline void zox_tst_play_still_log_cull(ecs* world, entity chunk) {
    const float3 position = zox_getv(chunk, Position3D);
    const float3 extents = zox_getv(chunk, Bounds3D);
    const bounds b = { float3_add(position, extents), float3_scale(extents, fudge_frustum_extents) };
    zox_log("[tst] play_still:   chunk invisible [%i] at [%.1f %.1f %.1f] extents [%.1f %.1f %.1f]", zox_getv(chunk, Invisible),
        b.center.x, b.center.y, b.center.z, b.extents.x, b.extents.y, b.extents.z);
    ecs_iter_t it = ecs_each_id(world, zox_id(Streamer));
    while (ecs_each_next(&it)) {
        for (int i = 0; i < it.count; i++) {
            const entity camera = it.entities[i];
            if (!zox_has(camera, CameraPlanes) || !zox_has(camera, Position3DBounds)) {
                continue;
            }
            const plane* planes = zox_get(camera, CameraPlanes)->value;
            const float6 limits = zox_getv(camera, Position3DBounds);
            const float3 at = zox_has(camera, Position3D) ? zox_getv(camera, Position3D) : float3_zero;
            zox_log("[tst] play_still:   camera [%lu] at [%.2f %.2f %.2f] sphere [%i] box [%i] planes [%i] bounds [%.1f %.1f %.1f %.1f %.1f %.1f]",
                camera, at.x, at.y, at.z, is_sphere_in_frustum(planes, b.center, float3_length(b.extents)),
                is_bounds_in_position_bounds(limits, b), is_in_frustum(planes, b, 1),
                limits.x, limits.y, limits.z, limits.w, limits.u, limits.v);
        }
    }
}

static inline void zox_tst_play_still_holes_check(ecs* world) {
    const int now = zox_tst_play_still_drawn % 2, before = 1 - now;
    int n = 0;
    iter it = zox_children(world, local_terrain);
    while (zox_children_next(it)) {
        for (int j = 0; j < it.count; j++) {
            const entity chunk = it.entities[j];
            if (!zox_has(chunk, Chunk3) || zox_getv(chunk, RenderDistance) > 1) {
                continue;
            }
            entity materials[zox_block_materials];
            const uint materials_count = get_chunk_materials(world, chunk, materials);
            for (uint k = 0; k < materials_count && n < zox_tst_play_still_materials_max; k++) {
                const entity material = materials[k];
                entity meshes[zox_chunk_meshes_max];
                const uint count = zox_get_children_by_id(world, material, meshes, zox_chunk_meshes_max, zox_id(ChunkMesh));
                byte drew = 0;
                for (uint m = 0; m < count && !drew; m++) {
                    drew = zox_tst_play_still_drawable(world, meshes[m]);
                }
                zox_tst_play_still_materials[now][n] = material;
                zox_tst_play_still_drew[now][n] = drew;
                n++;
                if (drew) {
                    continue;
                }
                for (int b = 0; b < zox_tst_play_still_materials_count[before]; b++) {
                    if (zox_tst_play_still_materials[before][b] == material && zox_tst_play_still_drew[before][b]) {
                        zox_tst_play_still_holes++;
                        zox_log("[tst] play_still: frame [%i] gif [%i] a hole: chunk [%lu] distance [%i] drew, now nothing",
                            zox_tst_play_still_drawn, zox_gif_recorder.frames, chunk, zox_getv(chunk, RenderDistance));
                        zox_tst_play_still_log_material(world, material);
                        zox_tst_play_still_log_cull(world, chunk);
                        break;
                    }
                }
            }
        }
    }
    zox_tst_play_still_materials_count[now] = n;
}

byte zox_tst_play_still_ready(ecs* world) {
    if (zox_tst_play_still_stage == 0) {
        if (!zox_tst_player_spawn_ready(world)) {
            return 0;
        }
        zox_tst_waiting = "the land round the player to settle";
        const int busy = zox_tst_perf_busy(world);
        zox_tst_progress(-busy);
        zox_tst_play_still_settled = busy ? 0 : zox_tst_play_still_settled + 1;
        if (zox_tst_play_still_settled < 3) {
            return 0;
        }
        const char* gif = getenv("zox_tst_play_still_gif");
        if (gif && gif[0] == '1') {
            const char* fps = getenv("zox_tst_gif_fps");
            zox_gif_record(zox_tst_path("play_still.gif"), fps && fps[0] ? atof(fps) : 60);
        }
        zox_tst_play_still_began = get_time_ms();
        zox_tst_play_still_stage = 1;
        return 0;
    }
    zox_tst_play_still_drawn++;
    zox_tst_play_still_holes_check(world);
    if (zox_tst_play_still_drawn % 10 == 0) {
        zox_tst_perf_busy(world);
        zox_tst_play_still_samples++;
        zox_tst_play_still_busy[0] += zox_tst_perf_meshing > 0;
        zox_tst_play_still_busy[1] += zox_tst_perf_swapping > 0;
        zox_tst_play_still_busy[2] += zox_tst_perf_lighting > 0;
        zox_tst_play_still_busy[3] += zox_tst_perf_generating > 0;
        if (zox_tst_perf_meshing || zox_tst_perf_swapping) {
            zox_log("[tst] play_still: frame [%i] meshing [%i] swapping [%i] lighting [%i]", zox_tst_play_still_drawn,
                zox_tst_perf_meshing, zox_tst_perf_swapping, zox_tst_perf_lighting);
        }
    }
    const char* seconds_text = getenv("zox_tst_play_still_seconds");
    const double seconds = seconds_text && seconds_text[0] ? atof(seconds_text) : 10;
    const double held = (get_time_ms() - zox_tst_play_still_began) / 1000;
    zox_tst_waiting = "standing still, recording";
    zox_tst_progress(held * 100);
    if (held < seconds) {
        return 0;
    }
    zox_log("[tst] [metric] play_still: holes [%i] (a nearby chunk material drew, then nothing)", zox_tst_play_still_holes);
    zox_log("[tst] [metric] play_still: [%.1fs] drawn [%i] frames ([%.0f] fps), of [%i] samples busy: meshing [%i] "
        "swapping [%i] lighting [%i] generating [%i]", held, zox_tst_play_still_drawn, zox_tst_play_still_drawn / held,
        zox_tst_play_still_samples, zox_tst_play_still_busy[0], zox_tst_play_still_busy[1], zox_tst_play_still_busy[2],
        zox_tst_play_still_busy[3]);
    if (zox_gif_recorder.file) {
        zox_gif_stop();
    }
    return 1;
}

void zox_tst_play_still_check(ecs* world) {
    zox_tst_check(zox_tst_play_still_drawn > 0, "nothing drawn standing still");
    zox_tst_check(zox_tst_play_still_holes == 0, "[%i] holes: a chunk beside the camera drew, then nothing, standing "
        "still (logged above)", zox_tst_play_still_holes);
}
