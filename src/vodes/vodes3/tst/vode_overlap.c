// tst: vode_overlap, no two render-enabled vox instances (grass, flowers) in one terrain block cell: overlapping
//  copies were seen, one at another LOD over the other. Local voxel coordinates are shifted to the terrain's finest
//  grid, so another LOD's offset and scale cannot hide a copy. The shared detector and its deliberate-copy antithesis
//  are proven quickly by vox_instance_overlap (rendering3/tst/overlap.c); this test supplies streaming and LODs.
//  - sample standing until 30 visible frames and three quiet frames; move 24 blocks, require real LOD/visible-set
//    activity, then take 30 more samples and three quiet frames (120 samples a stage caps a broken run)
//  - save the spawned chunks, delete and reload the same realm, then repeat both stages on its loaded chunks
//  - logs up to four pairs' names, parents, render depths, disabled states and linked LOD meshes
//  - a world of its own, a streaming camera, no player, npcs or game ui
//  - run: bash bsh/tst.sh vode_overlap (and with zox_tst_settings=<your settings.cfg> for Block Res 5)
#define zox_tst_overlap_max 65536
#define zox_tst_overlap_stage_samples 30
#define zox_tst_overlap_stage_cap 120
#define zox_tst_overlap_save_max 2048
zox_tst_overlap_spot zox_tst_overlap_spots[zox_tst_overlap_max];
int3 zox_tst_overlap_save_positions[zox_tst_overlap_save_max];
int zox_tst_overlap_count = 0;
int zox_tst_overlap_copies = 0;     // most copies seen in a frame
int zox_tst_overlap_frames = 0;     // frames sampled
int zox_tst_overlap_most = 0;       // most instances seen in a frame
int zox_tst_overlap_stage_most = 0; // this stage's proof, not an earlier world's
byte zox_tst_overlap_logged = 0;
byte zox_tst_overlap_sampling = 0;
byte zox_tst_overlap_stage = 0;
int zox_tst_overlap_stage_frames = 0;
int zox_tst_overlap_previous = -1;
int zox_tst_overlap_quiet = 0;
byte zox_tst_overlap_frame_activity = 0;
byte zox_tst_overlap_changed = 0;
byte zox_tst_overlap_moved = 0;
byte zox_tst_overlap_reloaded = 0;
byte zox_tst_overlap_loaded = 0;
int zox_tst_overlap_saved = 0;
int3 zox_tst_overlap_stream_start = { 0 };
entity zox_tst_overlap_camera = 0;

static inline void zox_tst_overlap_log(ecs* world, entity e) {
    if (!zox_alive(e)) {
        zox_log("[tst]   [%lu] deleted before its overlap was logged", e);
        return;
    }
    const entity parent = zox_get_parent(world, e);
    const entity instance = zox_get_link(world, e, InstanceLink);
    const char* name = zox_getn(e);
    const char* parent_name = zox_alive(parent) ? zox_getn(parent) : NULL;
    const char* instance_name = zox_alive(instance) ? zox_getn(instance) : NULL;
    zox_log("[tst]   [%s] %lu parent [%s] %lu render depth [%i] disabled [%i] mesh [%s] %lu",
        name ? name : "unnamed", e, parent_name ? parent_name : "none", parent,
        zox_has(e, RenderDepth) ? zox_getv(e, RenderDepth) : -1,
        zox_has(e, Invisible) ? zox_getv(e, Invisible) : -1,
        instance_name ? instance_name : "none", instance);
}

void tst_vode_overlap_system(iter* it) {
    zox_sys_on_begin();
    if (!zox_tst_overlap_sampling) {
        return;
    }
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Invisible);
    zox_sys_in(VoxelLocalPosition);
    const byte terrain_depth = zox_getv(zox_tst_world_terrain, NodeDepth);
    const int terrain_length = octree_size(terrain_depth);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_tst_overlap_frame_activity |= zox_has(e, RenderDepthDirty) &&
            zox_getv(e, RenderDepthDirty) == zox_dirty_active;
        zox_sys_i(Invisible, disabled);
        zox_sys_i(VoxelLocalPosition, local);
        const entity chunk = zox_get_parent(world, e);
        if (zox_tst_overlap_reloaded && zox_valid(chunk) && zox_has(chunk, Loaded)) {
            zox_tst_overlap_loaded = 1;
        }
        if (disabled->value || !zox_valid(zox_get_link(world, e, InstanceLink)) ||
            !zox_valid(chunk) || !zox_has(chunk, NodeDepth) || !zox_has(chunk, ChunkPosition) ||
            zox_tst_overlap_count >= zox_tst_overlap_max)
        {
            continue;
        }
        const byte chunk_depth = zox_getv(chunk, NodeDepth);
        if (chunk_depth > terrain_depth) {
            continue;
        }
        const int lod_scale = 1 << (terrain_depth - chunk_depth);
        const int3 chunk_position = zox_getv(chunk, ChunkPosition);
        const int3 at = {
            chunk_position.x * terrain_length + local->value.x * lod_scale,
            chunk_position.y * terrain_length + local->value.y * lod_scale,
            chunk_position.z * terrain_length + local->value.z * lod_scale,
        };
        zox_tst_overlap_spots[zox_tst_overlap_count++] = (zox_tst_overlap_spot) { .at = at, .e = e };
    }
    zox_sys_on_end();
} zoxd_system(tst_vode_overlap_system);

// after the probe ran this frame: the copies among the places gathered
static inline void zox_tst_overlap_count_copies(ecs* world) {
    int2 pairs[4];
    const int copies = zox_tst_overlap_pairs(zox_tst_overlap_spots, zox_tst_overlap_count, pairs, 4);
    for (int i = 0; i < copies && zox_tst_overlap_logged < 4; i++) {
        zox_tst_overlap_logged++;
        const int3 a = zox_tst_overlap_spots[pairs[i].x].at;
        zox_log("[tst] vode_overlap: a copy in terrain block cell [%i %i %i]", a.x, a.y, a.z);
        zox_tst_overlap_log(world, zox_tst_overlap_spots[pairs[i].x].e);
        zox_tst_overlap_log(world, zox_tst_overlap_spots[pairs[i].y].e);
    }
    zox_tst_overlap_copies = copies > zox_tst_overlap_copies ? copies : zox_tst_overlap_copies;
    zox_tst_overlap_most = zox_tst_overlap_count > zox_tst_overlap_most ? zox_tst_overlap_count : zox_tst_overlap_most;
    zox_tst_overlap_stage_most = zox_tst_overlap_count > zox_tst_overlap_stage_most ?
        zox_tst_overlap_count : zox_tst_overlap_stage_most;
    const byte activity = zox_tst_overlap_frame_activity ||
        (zox_tst_overlap_previous >= 0 && zox_tst_overlap_previous != zox_tst_overlap_count);
    zox_tst_overlap_frame_activity = 0;
    zox_tst_overlap_changed |= zox_tst_overlap_stage == 1 && activity;
    zox_tst_overlap_quiet = activity ? 0 : zox_tst_overlap_quiet + 1;
    zox_tst_overlap_previous = zox_tst_overlap_count;
    zox_tst_overlap_frames++;
    zox_tst_overlap_stage_frames++;
    zox_tst_overlap_count = 0;
}

byte zox_tst_vode_overlap_ready(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    if (!terrain) {
        return 0;
    }
    if (!zox_tst_overlap_camera) {
        const BlockLinks* blocks = zox_get(zox_tst_world_realm, BlockLinks);
        entity model = 0;
        for (int i = 0; i < blocks->length; i++) {
            const entity block = blocks->value[i];
            if (!model) {
                model = spawn_model_grass(world, zox_getv(zox_tst_world_realm, Seed), block_depth, color_green);
            }
            zox_set_link(world, block, ModelLink, model);
            zox_set_link(world, block, BlockPrefabLink, prefab_block_vox_instanced);
        }
        const float chunk = octree_size(zox_getv(terrain, NodeDepth)) * zox_getv(terrain, BlockScale);
        const float3 eye = { 0, chunk * 3, -chunk * 2 };
        const float3 target = { 0, -chunk, chunk * 3 };
        zox_tst_overlap_camera = spawn_viewport_camera(world, main_app, eye, camera_look_at(eye, target), 70,
            viewport_grid_cell(0, 1, 1));
        prefab_add_streamer(world, zox_tst_overlap_camera);
        zox_set_link(world, zox_tst_overlap_camera, StreamLink, terrain);
        zox_setv(zox_tst_overlap_camera, StreamerLevel, 1);
        return 0;
    }
    zox_tst_overlap_count_copies(world);
    if (zox_tst_overlap_stage == 1) {
        zox_tst_overlap_moved |= !int3_equals(zox_getv(zox_tst_overlap_camera, StreamPosition), zox_tst_overlap_stream_start);
    }
    zox_tst_progress(zox_tst_overlap_stage * 1000 + zox_tst_overlap_frames);
    if (!zox_tst_overlap_sampling) {
        zox_tst_overlap_sampling = 1;
    }
    if (zox_tst_overlap_stage == 0) {
        zox_tst_waiting = "30 settled samples standing";
        const byte settled = (zox_tst_overlap_stage_most && zox_tst_overlap_stage_frames >= zox_tst_overlap_stage_samples &&
            zox_tst_overlap_quiet >= 3) || zox_tst_overlap_stage_frames >= zox_tst_overlap_stage_cap;
        if (!settled) {
            return 0;
        }
        // move 24 blocks: lods change round the camera
        zox_tst_overlap_stream_start = zox_getv(zox_tst_overlap_camera, StreamPosition);
        const float scale = zox_getv(terrain, BlockScale);
        float3 p = zox_getv(zox_tst_overlap_camera, Position3D);
        p.x += 24 * scale;
        zox_setv(zox_tst_overlap_camera, Position3D, p);
        zox_tst_overlap_stage = 1;
        zox_tst_overlap_stage_frames = 0;
        zox_tst_overlap_stage_most = 0;
        zox_tst_overlap_previous = -1;
        zox_tst_overlap_quiet = 0;
        return 0;
    }
    if (zox_tst_overlap_stage == 1) {
        zox_tst_waiting = "LOD activity, then 30 settled samples after moving";
        const byte settled = (zox_tst_overlap_stage_most && zox_tst_overlap_changed && zox_tst_overlap_stage_frames >= zox_tst_overlap_stage_samples &&
            zox_tst_overlap_quiet >= 3) || zox_tst_overlap_stage_frames >= zox_tst_overlap_stage_cap;
        if (!settled) {
            return 0;
        }
        if (zox_tst_overlap_reloaded) {
            return 1;
        }
        zox_tst_overlap_stage = 2;
        return 0;
    }
    if (zox_tst_overlap_stage == 2) {
        zox_tst_waiting = "the spawned chunks to save";
        // found first, then marked: adding moved them to other tables while their query iterated (it crashed)
        entity chunks[zox_tst_overlap_save_max];
        int count = 0;
        zox_each_begin(TerrainChunk);
            if (!zox_is_prefab(e) && zox_get_parent(world, e) == terrain && zox_has(e, BlocksSpawned)) {
                if (count < zox_tst_overlap_save_max) {
                    chunks[count++] = e;
                }
                zox_tst_overlap_saved++;
            }
        zox_each_end();
        for (int i = 0; i < count; i++) {
            zox_add(chunks[i], Edited);
            zox_add(chunks[i], SaveDirty);
            zox_tst_overlap_save_positions[i] = zox_getv(chunks[i], ChunkPosition);
        }
        zox_tst_overlap_stage = 3;
        return 0;
    }
    zox_tst_waiting = "the saved chunk files";
    for (int i = 0; i < zox_tst_overlap_saved && i < zox_tst_overlap_save_max; i++) {
        char filename[128];
        get_chunk_filename(filename, zox_tst_overlap_save_positions[i]);
        char* path = join_path(zox_getv(zox_tst_world_realm, FolderPath), filename);
        const byte exists = path && file_exists(path);
        free(path);
        if (!exists) {
            return 0;
        }
    }
    zox_tst_waiting = "the same realm loading its saved chunks";
    zox_tst_overlap_sampling = 0;
    zox_delete(zox_tst_overlap_camera);
    zox_tst_overlap_camera = 0;
    zox_delete(zox_tst_world_realm);
    zox_tst_world_realm = 0;
    zox_tst_world_terrain = 0;
    zox_tst_overlap_reloaded = 1;
    zox_tst_overlap_stage = 0;
    zox_tst_overlap_stage_frames = 0;
    zox_tst_overlap_previous = -1;
    zox_tst_overlap_quiet = 0;
    return 0;
}

void zox_tst_vode_overlap_check(ecs* world) {
    zox_tst_overlap_sampling = 0;
    int loaded_chunks = 0, loaded_spawned = 0, loaded_can = 0;
    zox_each_begin(TerrainChunk);
        if (!zox_is_prefab(e) && zox_get_parent(world, e) == zox_tst_world_terrain && zox_has(e, Loaded)) {
            loaded_chunks++;
            loaded_spawned += zox_has(e, BlocksSpawned);
            loaded_can += zox_has(e, CanVodes);
        }
    zox_each_end();
    int loaded_instances = 0, loaded_links = 0, loaded_visible = 0;
    zox_each_begin(RendererInstance);
        const entity chunk = zox_get_parent(world, e);
        if (zox_valid(chunk) && zox_has(chunk, Loaded)) {
            loaded_instances++;
            loaded_links += zox_valid(zox_get_link(world, e, InstanceLink));
            loaded_visible += !zox_getv(e, Invisible);
        }
    zox_each_end();
    zox_log("[tst] vode_overlap reload: loaded chunks [%i], spawned [%i], can spawn [%i], instances [%i], links [%i], visible [%i]",
        loaded_chunks, loaded_spawned, loaded_can, loaded_instances, loaded_links, loaded_visible);
    zox_log("[tst] [metric] vode_overlap [%i] frames, up to [%i] visible instances, up to [%i] copies in a frame, LOD activity [%i], saved [%i] chunks, loaded instances [%i]",
        zox_tst_overlap_frames, zox_tst_overlap_most, zox_tst_overlap_copies, zox_tst_overlap_changed,
        zox_tst_overlap_saved, zox_tst_overlap_loaded);
    zox_tst_check(zox_tst_overlap_most, "no visible vox instances seen");
    zox_tst_check(zox_tst_overlap_saved, "no spawned chunks were saved for the reload");
    zox_tst_check(zox_tst_overlap_loaded, "no vox instances came from a loaded chunk");
    zox_tst_check(zox_tst_overlap_changed, "no LOD or visible-instance activity followed the 24-block move");
    zox_tst_check(zox_tst_overlap_moved, "the camera's stream position never followed the 24-block move");
    zox_tst_check(!zox_tst_overlap_copies, "[%i] vox instances drawn over another at the same place", zox_tst_overlap_copies);
}

void zox_tst_vode_overlap_setup(void) {
    zox_tst_world_setup();
    snprintf(zox_saves_root, sizeof(zox_saves_root), "%s", zox_tst_path("saves"));
    zox_mkdir(zox_saves_root);
    disable_npcs = 1;
}

void zox_tsts_vode_overlap(ecs* world) {
#ifndef zox_module_universe
    zox_tst_add("vode_overlap", zox_tst_vode_overlap_ready, zox_tst_vode_overlap_check, 90);
    zox_tst_set_game("vode_overlap");
    zox_tst_set_setup("vode_overlap", zox_tst_vode_overlap_setup, 1);
    zox_system_1(
        tst_vode_overlap_system,
        zoxp_render,
        [in] core.Invisible,
        [in] blocks.VoxelLocalPosition,
        [none] rendering.RendererInstance
    );
#endif
}
