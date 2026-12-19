// tst: vode_fade_out, a block vox streamed out fades out, no pop (sys/despawn.c vode_fade_out, doc/design/blocks.md)
//  - the fixture's single vox block (vox_blocks.c) in the all air chunk (air_chunk.c), faded in, its chunk then set a
//    lod coarser as the streamer does (stream_tunk_distance): its voxel let go at once, the block vox left fading out
//    under the chunk
//  - the chunk back to full detail mid fade: the same block vox linked again, faded back in from where it was
//  - streamed out again: faded out to hidden, then deleted; streamed back, a new one fades in from hidden
//  - streamed out once more and its chunk deleted (a teleport): the fading one goes with it at once
//  - run: bash bsh/tst.sh vode_fade_out
byte zox_tst_vfo_stage = 0;
int zox_tst_vfo_frames = 0;
entity zox_tst_vfo_chunk = 0;
entity zox_tst_vfo_vode = 0;
byte3 zox_tst_vfo_at;
float zox_tst_vfo_turned = 0;     // its fade as it was loaded again
float zox_tst_vfo_hidden = 0;     // the most hidden it was seen fading out, before it was deleted
byte zox_tst_vfo_deleted = 0;

void zox_tst_vode_fade_out_setup() {
    mesh_fade_time = 1;     // long enough to turn it back mid fade at a test's frame rate
}

static inline entity zox_tst_vfo_linked(ecs* world) {
    const VoxelNode* node = get_VoxelNode(zox_get(zox_tst_vfo_chunk, VoxelNode), zox_getv(zox_tst_vfo_chunk, NodeDepth),
        zox_tst_vfo_at);
    return node && is_linked_VoxelNode(node) ? get_entity_VoxelNode(node) : 0;
}

// its chunk a lod coarser (streamed out) or at full detail again, as stream_tunk_distance sets them
static inline void zox_tst_vfo_stream(ecs* world, byte out) {
    const entity chunk = zox_tst_vfo_chunk;
    const byte depth = zox_getv(zox_tst_world_terrain, NodeDepth);
    zox_setv(chunk, RenderDistance, out ? 2 : 0);
    zox_setv(chunk, RenderDepth, out ? depth - 1 : depth);
    zox_setv(chunk, RenderDistanceDirty, zox_dirty_trigger);
    zox_setv(chunk, ChunkLodDirty, zox_chunk_lod_dirty_start);
    zox_tst_vfo_stage++;
    zox_tst_vfo_frames = 0;
}

static inline byte zox_tst_vfo_leaving(ecs* world, entity e) {
    return zox_valid(e) && zox_has(e, MeshFadeOut) && zox_get_parent(world, e) == zox_tst_vfo_chunk;
}

byte zox_tst_vode_fade_out_ready(ecs* world) {
    if (!zox_tst_vfo_chunk) {
        const entity chunk = zox_tst_air_chunk(world);
        if (!chunk) {
            return 0;
        }
        const byte half = octree_size(zox_getv(chunk, NodeDepth)) / 2;
        zox_tst_vfo_at = (byte3) { half, half, half };
        a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) {
            .value = zox_tst_vox_value(world, zox_tst_vox_single), .position = zox_tst_vfo_at });
        zox_tst_vfo_chunk = chunk;
        return 0;
    }
    zox_tst_vfo_frames++;
    zox_tst_progress(zox_tst_vfo_stage * 10000 + zox_tst_vfo_frames);
    if (zox_tst_vfo_stage == 7) {
        // a frame on, the deletes merged
        zox_tst_vfo_deleted = !zox_alive(zox_tst_vfo_vode);
        zox_tst_vfo_stage++;
        return 1;
    }
    const entity linked = zox_tst_vfo_linked(world);
    const entity vode = zox_tst_vfo_vode;
    if (zox_tst_vfo_stage == 0) {
        zox_tst_waiting = "the block vox spawned and faded in";
        if (!zox_valid(linked) || zox_has(linked, MeshFading)) {
            return 0;
        }
        zox_tst_vfo_vode = linked;
        zox_tst_vfo_stream(world, 1);
        return 0;
    }
    if (zox_tst_vfo_stage == 1) {
        zox_tst_waiting = "its voxel let go, the block vox fading out";
        if (linked) {
            return 0;
        }
        zox_tst_check(zox_tst_vfo_leaving(world, vode), "streamed out, the block vox isn't left fading out under its chunk");
        if (!zox_tst_vfo_leaving(world, vode)) {
            return 1;
        }
        if (zox_getv(vode, MeshFade) < 0.3f) {
            return 0;
        }
        zox_tst_vfo_stream(world, 0);
        return 0;
    }
    if (zox_tst_vfo_stage == 2) {
        zox_tst_waiting = "loaded again mid fade, the block vox linked again";
        if (!linked) {
            zox_tst_vfo_turned = zox_valid(vode) ? zox_getv(vode, MeshFade) : -1;
            return 0;
        }
        zox_tst_check(linked == vode, "loaded again mid fade, a new block vox spawned, not the fading one turned back");
        zox_tst_check(!zox_has(linked, MeshFadeOut) && zox_has(linked, MeshFading), "turned back, it isn't fading in");
        const double life = zox_has(linked, DestroyInTime) ? zox_getv(linked, DestroyInTime) : 0;
        zox_tst_check(life == 0, "turned back, it's still to be deleted in [%.2f]", life);
        // from where it was, not hidden again or drawn whole
        const float fade = zox_getv(linked, MeshFade);
        zox_log("[tst] [metric] vode_fade_out turned back at fade [%.2f], linked again at [%.2f]", zox_tst_vfo_turned, fade);
        zox_tst_check(fade > 0.1f && fade < 0.95f, "turned back, its fade jumped to [%.2f] from [%.2f]", fade,
            zox_tst_vfo_turned);
        zox_tst_vfo_stage++;
        return 0;
    }
    if (zox_tst_vfo_stage == 3) {
        zox_tst_waiting = "the turned back block vox faded in";
        if (zox_has(linked, MeshFading)) {
            return 0;
        }
        zox_tst_vfo_stream(world, 1);
        return 0;
    }
    if (zox_tst_vfo_stage == 4) {
        zox_tst_waiting = "streamed out again, faded out and deleted";
        if (zox_valid(vode)) {
            if (zox_has(vode, MeshFadeOut) && zox_getv(vode, MeshFade) > zox_tst_vfo_hidden) {
                zox_tst_vfo_hidden = zox_getv(vode, MeshFade);
            }
            return 0;
        }
        zox_log("[tst] [metric] vode_fade_out deleted [%i] frames after streaming out, at fade [%.2f]", zox_tst_vfo_frames,
            zox_tst_vfo_hidden);
        zox_tst_check(zox_tst_vfo_hidden > 0.9f, "it was deleted at fade [%.2f], before it faded out", zox_tst_vfo_hidden);
        zox_tst_vfo_stream(world, 0);
        return 0;
    }
    if (zox_tst_vfo_stage == 5) {
        zox_tst_waiting = "streamed back, a new block vox fading in";
        if (!linked) {
            return 0;
        }
        zox_tst_check(linked != vode && zox_getv(linked, MeshFade) > 0.5f, "streamed back, the new block vox isn't hidden [%.2f]",
            zox_getv(linked, MeshFade));
        zox_tst_vfo_vode = linked;
        zox_tst_vfo_stream(world, 1);
        return 0;
    }
    zox_tst_waiting = "streamed out once more, fading out, then its chunk deleted";
    if (linked || !zox_tst_vfo_leaving(world, vode)) {
        return 0;
    }
    zox_delete(zox_tst_vfo_chunk);
    zox_tst_vfo_stage++;
    return 0;
}

void zox_tst_vode_fade_out_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_vfo_stage == 8, "it stopped at stage [%i]", zox_tst_vfo_stage);
    zox_tst_check(zox_tst_vfo_deleted, "its chunk deleted (a teleport), the fading block vox outlived it");
}

void zox_tsts_vode_fade_out(ecs* world) {
    zox_tst_add("vode_fade_out", zox_tst_vode_fade_out_ready, zox_tst_vode_fade_out_check, 60);
    zox_tst_set_setup("vode_fade_out", zox_tst_vode_fade_out_setup, 1);
}
