// Break the block under the player's crosshair in a live game, and hold the next edit
// until the old faces vanish. Capture the first before/after pair and any stuck frame.
//  - each step waits on its state, not the wall clock: the first hit's block health, then the voxel and its faces
//    gone; stuck is the terrain settled (nothing streaming, lighting or meshing) with them still there (it waited
//    0.25s, 1.5s and failed at 5s: under load the 32 breaks outran the runner's timeout, or a slow mesh failed)
static int play_break_count, play_break_phase, play_break_aim_frames, play_break_settled;
static entity play_break_chunk;
static byte3 play_break_pos;
static double play_break_at;

#if defined(zox_opengl) && defined(zox_windows)
static entity probe_camera;
static float3 probe_center;
static float probe_scale;
static const char* probe_writer;
static float probe_previous_depth;
static int probe_x, probe_y;
static entity probe_chunk, probe_mesh;
static byte probe_lod;
static float probe_draw_scale;

static void probe_draw(entity camera, entity chunk, entity mesh, byte lod, float scale) {
    if (camera != probe_camera || play_break_phase != 2 || zox_current_time - play_break_at < 3) return;
    float depth;
    glReadPixels(probe_x, probe_y, 1, 1, GL_DEPTH_COMPONENT, GL_FLOAT, &depth);
    if (depth != probe_previous_depth) {
        probe_chunk = chunk;
        probe_mesh = mesh;
        probe_lod = lod;
        probe_draw_scale = scale;
        probe_previous_depth = depth;
        probe_writer = "chunk_gpu_render_system";
    }
}
static int probe_surface = -1, probe_checked;

// Sample the player's depth attachment before HUD composition. Project the front
// intersection of the eye-to-centre ray with the selected voxel into window depth.
static void probe_break_depth(entity camera, const char* system, float4x4 vp, float3 eye, float2 origin, float2 size) {
    if (camera != probe_camera || !play_break_phase || play_break_phase == 3) return;
    const float3 d = float3_sub(eye, probe_center);
    const float extent = fmaxf(fabsf(d.x), fmaxf(fabsf(d.y), fabsf(d.z)));
    if (extent <= probe_scale * 0.5f) { probe_surface = -1; return; }
    const float3 front = float3_add(probe_center, float3_scale(d, probe_scale * 0.5f / extent));
    const float4 clip = float4x4_multiply_float4(vp, (float4){front.x,front.y,front.z,1});
    if (clip.w <= 0 || fabsf(clip.x) >= clip.w || fabsf(clip.y) >= clip.w) { probe_surface = -1; return; }
    const float4 mid = float4x4_multiply_float4(vp, (float4){probe_center.x,probe_center.y,probe_center.z,1});
    const float u = 0.5f + 0.5f * clip.x / clip.w, v = 0.5f + 0.5f * clip.y / clip.w;
    float depth = 1;
    probe_x = (int)(origin.x + size.x*u);
    probe_y = (int)(origin.y + size.y*v);
    glReadPixels(probe_x, probe_y, 1, 1, GL_DEPTH_COMPONENT, GL_FLOAT, &depth);
    if (!system || depth != probe_previous_depth) probe_writer = system;
    probe_previous_depth = depth;
    const float delta = 2*depth - 1 - clip.z/clip.w;
    const float tolerance = fabsf(mid.z/mid.w - clip.z/clip.w) * 0.12f;
    probe_surface = delta < -tolerance ? -1 : delta <= tolerance ? 1 : 0;
}
#endif

static void play_break_setup(void) {
    zox_chunks3_gpu_meshing = 1;
}

// the first hit's block health (vodes3 block_health.c, as tst block_break): a stat child of its voxel's block entity
static byte play_break_hurt(ecs* world) {
    const VoxelNode* leaf = get_VoxelNode(zox_get(play_break_chunk, VoxelNode), zox_getv(play_break_chunk, NodeDepth), play_break_pos);
    const entity block = leaf && is_linked_VoxelNode(leaf) ? get_entity_VoxelNode(leaf) : 0;
    const entity health = zox_valid(block) ? zox_get_child_by_id(world, block, zox_id(StatState)) : 0;
    return zox_valid(health) && zox_has(health, StatValue);
}

static byte play_break_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) return 0;
    const entity player = zox_tst_player_character(world);
    const entity camera = zox_tst_head_camera(world, zox_get_link(world, player, SkeletonLink));
    if (!zox_valid(camera) || zox_screenshot_request[0]) return 0;
    zox_tst_waiting = play_break_phase ? "the punched block to clear the player view" : "an exposed terrain face in the player view";
    if (play_break_phase == 3) return 1;
    if (!play_break_phase) {
        if (play_break_aim_frames && play_break_aim_frames % 240 == 0) {
            float3 position = zox_getv(player, Position3D);
            position.x += 4;
            position.y += 1;
            zox_setv(player, Position3D, position);
        }
        const float yaw = play_break_aim_frames / 6 * 0.618f;
        const float pitch = 0.55f + 0.08f * ((play_break_aim_frames / 6) % 9);
        const float4 rotation = euler_to_quaternion((float3){pitch, yaw, 0});
        const float3 ahead = float4_rotate_float3(rotation, (float3){0,0,-1});
        zox_setv(camera, LocalRotation3D, euler_to_quaternion((float3){ahead.y < 0 ? pitch : -pitch, yaw, 0}));
        if (++play_break_aim_frames % 6) return 0;
        const RaycastVoxelData* ray = raycast_of(world, player);
        if (!ray || ray->result != rayhit_terrain || !zox_valid(ray->chunk) ||
            !zox_valid(ray->hit_block) || zox_has(ray->hit_block, BlockInvinsible) ||
            punched_faces(world, ray->chunk, ray->positionl) <= 0) return 0;
        play_break_chunk = ray->chunk;
        play_break_pos = ray->positionl;
#if defined(zox_opengl) && defined(zox_windows)
        probe_camera = camera;
        probe_scale = zox_getv(local_terrain, BlockScale);
        probe_center = local_block_position_to_real_position(play_break_pos, zox_getv(play_break_chunk, ChunkPosition),
            zox_getv(local_terrain, NodeDepth), probe_scale);
        probe_surface = -1;
        test_camera_depth = probe_break_depth;
        test_chunk_draw = probe_draw;
#endif
        if (!play_break_count)
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("player_before.bmp"));
        play_break_phase = 1;
        return 0;
    }
    if (play_break_phase == 1) {
#if defined(zox_opengl) && defined(zox_windows)
        if (probe_surface != 1) { play_break_phase = 0; return 0; }
#endif
        damage_terrain_block(world, 0, play_break_chunk, play_break_pos, 0.25f, float3_zero, float3_zero);
        play_break_at = zox_current_time;
        play_break_phase = 4;
        return 0;
    }
    if (!zox_valid(play_break_chunk)) {
        zox_tst_check(0, "target chunk unloaded during the observation");
        return 1;
    }
    if (play_break_phase == 4) {
        zox_tst_waiting = "the first hit's block health";
        if (!play_break_hurt(world)) return 0;
        damage_terrain_block(world, 0, play_break_chunk, play_break_pos, 1000, float3_zero, float3_zero);
        play_break_at = zox_current_time;
        play_break_settled = 0;
        play_break_phase = 2;
        return 0;
    }
    const byte voxel = getv_VoxelNode(zox_get(play_break_chunk, VoxelNode), zox_getv(play_break_chunk, NodeDepth), play_break_pos);
    const int faces = punched_faces(world, play_break_chunk, play_break_pos);
    int surface = 0;
#if defined(zox_opengl) && defined(zox_windows)
    surface = probe_surface;
#endif
    if (play_break_phase == 5) {
        if (zox_current_time - play_break_at < 5) return 0;
        zox_log("[tst] original surface after second edit [%i], voxel [%u], faces [%i]", surface, voxel, faces);
        return 1;
    }
    if (voxel || faces || surface == 1) {
        // stuck once its terrain has settled a few frames with them there (a stall fails a terrain never settling)
        play_break_settled = zox_tst_terrain_busy(world, local_terrain) ? 0 : play_break_settled + 1;
        if (play_break_settled < 5) return 0;
#if defined(zox_opengl) && defined(zox_windows)
        zox_log("[tst] writer is target chunk [%i], mesh [%llu], render depth [%u], draw scale [%f], voxel scale [%f], local [%u %u %u]", probe_chunk == play_break_chunk, (unsigned long long)probe_mesh, probe_lod, probe_draw_scale, probe_scale, play_break_pos.x, play_break_pos.y, play_break_pos.z);
        zox_log("[tst] player camera depth at original block surface [%i], depth writer [%s]", surface, probe_writer ? probe_writer : "clear");
#endif
        zox_tst_check(0, "break [%i] still has voxel [%i] and GPU faces [%i] with its terrain settled, [%.1fs] after",
            play_break_count, voxel, faces, zox_current_time - play_break_at);
        zox_log("[tst] its chunk [%s] depth [%i] of [%i] edited [%i] queued edits [%i] damages [%i], its block health [%i]",
            zox_getn(play_break_chunk), zox_getv(play_break_chunk, NodeDepth), zox_getv(local_terrain, NodeDepth),
            zox_has(play_break_chunk, Edited), zox_get(play_break_chunk, VoxelNodeQueue)->count,
            zox_get(play_break_chunk, BlockDamageQueue)->count, play_break_hurt(world));
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("player_stuck.bmp"));
        const byte depth = zox_getv(play_break_chunk, NodeDepth);
        const VoxelNode* tree = zox_get(play_break_chunk, VoxelNode);
        for (byte x = 0; x < (1 << depth); x++) {
            const byte3 other = {x, play_break_pos.y, play_break_pos.z};
            if (abs((int)x - play_break_pos.x) < 3 || !getv_VoxelNode(tree, depth, other)) continue;
            damage_terrain_block(world, 0, play_break_chunk, other, 1000, float3_zero, float3_zero);
            zox_log("[tst] second edit at [%u %u %u]", other.x, other.y, other.z);
            play_break_phase = 5;
            play_break_at = zox_current_time;
            return 0;
        }
        play_break_phase = 3;
        return 0;
    }
    if (!play_break_count)
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("player_after.bmp"));
#if defined(zox_opengl) && defined(zox_windows)
    probe_checked += surface == 0;
#endif
    zox_tst_progress(++play_break_count);
    play_break_phase = 0;
    return play_break_count == 32;
}

static void play_break_check(ecs* world) {
    (void)world;
#if defined(zox_opengl) && defined(zox_windows)
    test_camera_depth = NULL;
    test_chunk_draw = NULL;
    zox_log("[tst] player depth behind removed surface on [%i/32] breaks", probe_checked);
    zox_tst_check(probe_checked >= 24, "too few unoccluded post-break depth samples");
#endif
    zox_tst_check(play_break_count == 32, "cleared [%i/32] visible player targets", play_break_count);
}
