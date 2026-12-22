// Exercise the same damage entry point used by melee. Alternate the two faces of a chunk seam.
static entity break_streamer, break_chunk;
static byte3 break_pos;
static int break_gpu_faces;
static int break_trial, break_stage, break_frames;

// one mesh's displayed vertices, freed by the caller, its count of indices and the floats a vertex takes (4 on the
//  gpu, 3 on the cpu): 1, 0 if it draws nothing, -1 if a read failed
static int read_mesh_vertices(ecs* world, entity mesh, float** vertices, uint* count, uint* stride) {
    uint indices = zox_getv(mesh, MeshRenderCount);
    if (!indices || zox_has(mesh, Disabled)) return 0;
    const byte gpu = zox_has(mesh, GpuMesh);
    if (gpu && !zox_gpu_storage_read(zox_getv(mesh, MeshCommandGPULink).x, 0, sizeof(indices), &indices)) return -1;
    *count = indices;
    *stride = gpu ? 4 : 3;
    if (!indices) return 0;
    const size_t bytes = (indices / 6) * 4 * *stride * sizeof(float);
    float* read = malloc(bytes);
    if (!read || !zox_gpu_storage_read(zox_getv(mesh, MeshGPULink).y, 0, bytes, read)) {
        free(read);
        return -1;
    }
    *vertices = read;
    return 1;
}

// Check the -X face of the right chunk in the buffers used by its current draw.
static int right_face_drawn(ecs* world, entity chunk, byte3 pos, float block_scale) {
    entity meshes[zox_chunk_meshes_max];
    const uint count = get_chunk_meshes(world, chunk, meshes);
    for (uint m = 0; m < count; m++) {
        const entity mesh = meshes[m];
        float* vertices;
        uint indices, stride;
        const int read = read_mesh_vertices(world, mesh, &vertices, &indices, &stride);
        if (read < 0) return -1;
        if (!read) continue;
        const byte gpu = zox_has(mesh, GpuMesh);
        const float unit = gpu ? 1 : block_scale;
        const float y = (pos.y + 0.5f) * unit, z = (pos.z + 0.5f) * unit;
        for (uint f = 0; f < indices / 6; f++) {
            const float* v = vertices + f * 4 * stride;
            if (v[0] || v[stride] || v[2*stride] || v[3*stride]) continue;
            const float* opposite = v + 2 * stride;
            if (fminf(v[1], opposite[1]) < y && y < fmaxf(v[1], opposite[1]) &&
                fminf(v[2], opposite[2]) < z && z < fmaxf(v[2], opposite[2])) {
                if (gpu) break_gpu_faces++;
                free(vertices);
                return 1;
            }
        }
        free(vertices);
    }
    return 0;
}

// Count faces emitted by this specific voxel in the displayed solid GPU meshes.
// The packed direction distinguishes its face from the neighbour's opposite face.
int punched_faces(ecs* world, entity chunk, byte3 pos) {
    entity meshes[zox_chunk_meshes_max];
    const uint count = get_chunk_meshes(world, chunk, meshes);
    int found = 0;
    for (uint m = 0; m < count; m++) {
        const entity mesh = meshes[m];
        if (!zox_has(mesh, GpuMesh)) continue;
        float* vertices;
        uint indices, stride;
        const int read = read_mesh_vertices(world, mesh, &vertices, &indices, &stride);
        if (read < 0) return -1;
        if (!read) continue;
        const float4* verts = (const float4*) vertices;
        for (uint f = 0; f < indices / 6; f++) {
            const float4 a = verts[4*f], b = verts[4*f+2];
            const int direction = ((int)a.w >> 8) & 7;
            if (direction >= 6) continue;
            const int3 n = get_direction_int3(direction);
            if (floorf((a.x + b.x - n.x)*0.5f) == pos.x &&
                floorf((a.y + b.y - n.y)*0.5f) == pos.y &&
                floorf((a.z + b.z - n.z)*0.5f) == pos.z) found++;
        }
        free(vertices);
    }
    return found;
}

#ifndef zox_module_universe
#define block_breaks 6       // one after the other, each waits on the terrain: 10s in software
static int visible_breaks, break_clear_frames;
static byte moving_break_test;
static byte awaiting_first_dispatch;
static int first_dispatch_checks;

static void check_first_break_dispatch(ecs* world, entity chunk, entity mesh, byte depth, const byte* grid) {
    if (!awaiting_first_dispatch || chunk != break_chunk || zox_has(mesh, Disabled) ||
        depth != zox_getv(chunk, NodeDepth) || getv_VoxelNode(zox_get(chunk, VoxelNode), depth, break_pos)) return;
    awaiting_first_dispatch = 0;
    first_dispatch_checks++;
    const int length = (1 << depth) + 2;
    const int cell = ((break_pos.x + 1) * length + break_pos.y + 1) * length + break_pos.z + 1;
    const int faces = punched_faces(world, chunk, break_pos);
    zox_tst_check(!grid[cell] && faces == 0,
        "first dispatch after break [%i] uploaded voxel [%i], displayed faces [%i], local [%i %i %i]",
        break_trial, grid[cell], faces, break_pos.x, break_pos.y, break_pos.z);
}
static void moving_break_setup(void) {
    moving_break_test = 1;
    test_gpu_chunk_dispatched = check_first_break_dispatch;
    zox_chunks3_gpu_meshing = 1;
}
static byte block_break_ready(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    if (!terrain) return 0;
    if (!break_streamer) {
        break_streamer = spawn_streamer(world, prefab_streamer, terrain, float3_zero);
        zox_setv(break_streamer, StreamerLevel, stream_level_tunk);
        return 0;
    }
    const byte depth = zox_getv(terrain, NodeDepth);
    static char waiting[64];
    snprintf(waiting, sizeof(waiting), "break [%i] of [%i] at stage [%i]", break_trial, block_breaks, break_stage);
    zox_tst_waiting = waiting;
    const int side = 1 << depth;
    const entity right = int3_hashmap_get(zox_get(terrain, ChunkLinks)->value, (int3){1,-1,0});
    if (!break_stage) {
        if (zox_tst_terrain_busy(world, terrain)) return 0;
        const int x = break_trial % 2;
        break_chunk = int3_hashmap_get(zox_get(terrain, ChunkLinks)->value, (int3){x,-1,0});
        if (!zox_valid(right) || !zox_valid(break_chunk)) return 0;
        const BlockLinks* blocks = zox_get(zox_get_link(world, break_chunk, BlockManagerLink), BlockLinks);
        const int column = break_trial / 2;
        if (!x) {
            break_pos = (byte3){x ? 0 : side - 1, 0, column % side};
            int y = side - 1 - column / side;
            for (; y >= 0; y--) {
                break_pos.y = y;
                const byte id = getv_VoxelNode(zox_get(break_chunk, VoxelNode), depth, break_pos);
                const byte other = getv_VoxelNode(zox_get(right, VoxelNode), depth, (byte3){0,y,break_pos.z});
                if (other && other <= blocks->length && zox_has(blocks->value[other-1], BlockHealth) && !zox_has(blocks->value[other-1], BlockInvinsible) && id && id <= blocks->length && !zox_has(blocks->value[id-1], BlockInvinsible) &&
                    zox_has(blocks->value[id-1], BlockHealth)) break;
            }
            zox_tst_check(y >= 0, "no breakable block for trial [%i]", break_trial);
            if (y < 0) return 1;
            if (right_face_drawn(world, right, break_pos, zox_getv(terrain, BlockScale)) != 0) {
                zox_tst_check(0, "starting shared face was exposed or unreadable");
                return 1;
            }
        } else {
            break_pos.x = 0;
        }
        if (zox_chunks3_gpu_meshing) {
            const int before = punched_faces(world, break_chunk, break_pos);
            if (before < 0) {
                zox_tst_check(0, "could not read the punched mesh");
                return 1;
            }
            visible_breaks += before > 0;
        }
        damage_terrain_block(world, break_chunk, break_pos, 0.25f, float3_zero, float3_zero);
        break_stage = 1;
        break_frames = 0;
        return 0;
    }
    const VoxelNode* tree = zox_get(break_chunk, VoxelNode);
    if (break_stage == 1) {
        const VoxelNode* leaf = get_VoxelNode(tree, depth, break_pos);
        const entity block = leaf && is_linked_VoxelNode(leaf) ? get_entity_VoxelNode(leaf) : 0;
        // its health a child stat (vodes3 block_health.c)
        const entity health = zox_valid(block) ? zox_get_child_by_id(world, block, zox_id(StatState)) : 0;
        if (!zox_valid(health) || !zox_has(health, StatValue)) {
            if (++break_frames < 30) return 0;
            zox_tst_check(0, "first hit failed to create block health on trial [%i]", break_trial);
            return 1;
        }
        awaiting_first_dispatch = moving_break_test;
        damage_terrain_block(world, break_chunk, break_pos, zox_getv(health, StatValue), float3_zero, float3_zero);
        if (moving_break_test) {
            const float width = side * zox_getv(terrain, BlockScale);
            zox_setv(break_streamer, Position3D, ((float3){break_trial % 2 ? 0 : width, 0, 0}));
        }
        break_stage = 2;
        break_frames = 0;
        return 0;
    }
    if (getv_VoxelNode(tree, depth, break_pos)) {
        if (++break_frames < 30) return 0;
        zox_tst_check(0, "lethal hit left voxel solid on trial [%i] chunk x [%i] local [%i %i %i]",
            break_trial, break_trial % 2, break_pos.x, break_pos.y, break_pos.z);
        return 1;
    }
    // Inspect the terrain meshes while the broken block's crack vox pops.
    const int expected = !(break_trial % 2);
    const int drawn = right_face_drawn(world, right, break_pos, zox_getv(terrain, BlockScale));
    const int remaining = zox_chunks3_gpu_meshing ? punched_faces(world, break_chunk, break_pos) : 0;
    if (drawn != expected || remaining != 0) {
        break_clear_frames = 0;
        if (++break_frames < 180) return 0;
        zox_log("[tst] punched voxel still owns [%i] displayed faces before any further edit", remaining);
        zox_tst_check(0, "voxel is air but displayed face [%i], expected [%i], trial [%i] local [%i %i %i]",
            drawn, expected, break_trial, break_pos.x, break_pos.y, break_pos.z);
        return 1;
    }
    // Let pending uploads finish before another break can mask a stale rebuild.
    if (zox_tst_terrain_busy(world, terrain) || ++break_clear_frames < 5) return 0;
    if (awaiting_first_dispatch) {
        zox_tst_check(0, "chunk settled without dispatching the edit on break [%i]", break_trial);
        return 1;
    }
    break_clear_frames = 0;
    break_stage = 0;
    zox_tst_progress(++break_trial);
    return break_trial == block_breaks;
}

static void block_break_check(ecs* world) {
    (void) world;
    if (moving_break_test) {
        test_gpu_chunk_dispatched = NULL;
        zox_tst_check(first_dispatch_checks == block_breaks, "checked [%i/%i] first GPU dispatches", first_dispatch_checks, block_breaks);
    }
    zox_log("[tst] block breaks [%i], exposed faces observed on GPU-generated meshes [%i]", break_trial, break_gpu_faces);
    if (zox_chunks3_gpu_meshing) {
        zox_log("[tst] blocks with their own GPU faces visible before the hit [%i]", visible_breaks);
        zox_tst_check(visible_breaks >= block_breaks / 2, "too few visible punched blocks [%i]", visible_breaks);
        zox_tst_check(break_gpu_faces > 0, "GPU meshing enabled but no exposed GPU-generated face observed");
    }
    zox_tst_check(break_trial == block_breaks, "removed [%i/%i] blocks across the seam", break_trial, block_breaks);
}

#endif
