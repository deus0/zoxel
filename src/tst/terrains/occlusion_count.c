// tst: occlusion_count, a tool (doc/plans/occlusion_culling.md step 0): of the chunks the frustum keeps, how many the
//  land hides, counted two ways before either is built
//  - flood: each chunk's sides joined through its open voxels (not light solid: a door's open), a flood from the
//    camera's chunk through them, only away from the camera; a chunk in view it never reached is hidden. Never hides
//    a seen chunk
//  - rays: from the camera to each chunk's centre and corners, hidden if every ray hits the land first. Can miss a gap
//    (a window), so it may hide a seen chunk: counted against the flood
//  - the drawn indices (MeshRenderCount) of the hidden chunks too: the gpu's share, not just the chunk count
//  - where: the player's spawn (often in a house), then zox_tst_occlusion_up blocks above it (32 by default: over the
//    land), each in the camera's view and all round (no frustum)
//  - run: bash bsh/tst.sh occlusion_count --vulkan --gpu --release [--far 16 --vertical 3]
#define zox_occ_grid_max (1 << 18)
#define zox_occ_dirs 6

int zox_occ_stage = 0;
int zox_occ_settled = 0;
int zox_occ_frames = 0;
float3 zox_occ_spawn;

static inline int3 zox_occ_min(int3 a, int3 b) {
    return (int3) { a.x < b.x ? a.x : b.x, a.y < b.y ? a.y : b.y, a.z < b.z ? a.z : b.z };
}

static inline int3 zox_occ_max(int3 a, int3 b) {
    return (int3) { a.x > b.x ? a.x : b.x, a.y > b.y ? a.y : b.y, a.z > b.z ? a.z : b.z };
}

static const int3 zox_occ_dir[zox_occ_dirs] = {
    { -1, 0, 0 }, { 1, 0, 0 }, { 0, -1, 0 }, { 0, 1, 0 }, { 0, 0, -1 }, { 0, 0, 1 }
};

typedef struct {
    int3 min;
    int3 size;
    int count;
    int* at;            // grid to chunk index, -1 none
    entity* chunks;
    int3* positions;
    byte (*joins)[zox_occ_dirs];   // side i joins sides joins[i] (bits)
    byte* visited;
} zox_occ_land;

static inline int zox_occ_index(const zox_occ_land* land, int3 p) {
    const int3 q = int3_sub(p, land->min);
    if (q.x < 0 || q.y < 0 || q.z < 0 || q.x >= land->size.x || q.y >= land->size.y || q.z >= land->size.z) {
        return -1;
    }
    return land->at[q.x + land->size.x * (q.y + land->size.y * q.z)];
}

// a chunk's open voxels flooded: each patch touching sides joins them all; an unmade chunk joins every side (shown)
static inline void zox_occ_joins(ecs* world, entity chunk, byte depth, const byte* solidity, byte joins[zox_occ_dirs],
    short* label, short* queue)
{
    memset(joins, 0, zox_occ_dirs);
    if (!zox_has(chunk, VoxelNode)) {
        memset(joins, 0x3f, zox_occ_dirs);
        return;
    }
    const VoxelNode* node = zox_get(chunk, VoxelNode);
    const int l = octree_size(depth);
    const int n = l * l * l;
    for (int i = 0; i < n; i++) {
        const int x = i % l, y = (i / l) % l, z = i / (l * l);
        const byte v = getv_VoxelNode(node, depth, (byte3) { x, y, z });
        label[i] = v && solidity[v - 1] == 1 ? -1 : 0;    // -1 solid, 0 open and unvisited
    }
    short patch = 0;
    for (int s = 0; s < n; s++) {
        if (label[s]) {
            continue;
        }
        patch++;
        byte sides = 0;
        int head = 0, tail = 0;
        queue[tail++] = s;
        label[s] = patch;
        while (head < tail) {
            const int i = queue[head++];
            const int x = i % l, y = (i / l) % l, z = i / (l * l);
            sides |= (x == 0) | (x == l - 1) << 1 | (y == 0) << 2 | (y == l - 1) << 3 | (z == 0) << 4 | (z == l - 1) << 5;
            for (int d = 0; d < zox_occ_dirs; d++) {
                const int nx = x + zox_occ_dir[d].x, ny = y + zox_occ_dir[d].y, nz = z + zox_occ_dir[d].z;
                if (nx < 0 || ny < 0 || nz < 0 || nx >= l || ny >= l || nz >= l) {
                    continue;
                }
                const int j = nx + l * (ny + l * nz);
                if (!label[j]) {
                    label[j] = patch;
                    queue[tail++] = j;
                }
            }
        }
        for (int d = 0; d < zox_occ_dirs; d++) {
            if (sides & (1 << d)) {
                joins[d] |= sides;
            }
        }
    }
}

static inline byte zox_occ_in_view(ecs* world, entity chunk) {
    return !zox_getv(chunk, Invisible);
}

// a chunk's drawn indices, its meshes that draw (the frustum's own state, before any occlusion)
static inline uint zox_occ_indices(ecs* world, entity chunk) {
    entity meshes[zox_chunk_meshes_max];
    const uint count = get_chunk_meshes(world, chunk, meshes);
    uint indices = 0;
    for (uint i = 0; i < count; i++) {
        const entity m = meshes[i];
        if (zox_has(m, Disabled) || zox_getv(m, Invisible)) {
            continue;
        }
        indices += zox_getv(m, MeshRenderCount);
    }
    return indices;
}

// the flood from the camera's chunk: into a neighbour only by sides its way in joins, never back toward the camera
//  (a direction's opposite once used), only through chunks in view when view
static inline void zox_occ_flood(ecs* world, zox_occ_land* land, int start, byte view) {
    memset(land->visited, 0, land->count);
    typedef struct { int index; signed char in; byte used; } step;
    step* queue = malloc(sizeof(step) * land->count);
    int head = 0, tail = 0;
    queue[tail++] = (step) { start, -1, 0 };
    land->visited[start] = 1;
    while (head < tail) {
        const step s = queue[head++];
        for (int d = 0; d < zox_occ_dirs; d++) {
            const int back = d ^ 1;
            if (s.used & (1 << back)) {
                continue;
            }
            if (s.in >= 0 && !(land->joins[s.index][(int) s.in] & (1 << d))) {
                continue;
            }
            const int n = zox_occ_index(land, int3_add(land->positions[s.index], zox_occ_dir[d]));
            if (n < 0 || land->visited[n] || (view && !zox_occ_in_view(world, land->chunks[n]))) {
                continue;
            }
            land->visited[n] = 1;
            queue[tail++] = (step) { n, back, s.used | (1 << d) };
        }
    }
    free(queue);
}

// every ray from the camera to the chunk's centre and its corners (half a block in) hits the land first
static inline byte zox_occ_rays_hidden(ecs* world, entity character, float3 eye, entity chunk) {
    const float3 centre = float3_add(zox_getv(chunk, Position3D), zox_getv(chunk, Bounds3D));
    const float3 extents = zox_getv(chunk, Bounds3D);
    const float inset = zox_getv(local_terrain, BlockScale) * 0.5f;
    for (int c = 0; c < 9; c++) {
        float3 target = centre;
        if (c < 8) {
            target.x += (c & 1 ? 1 : -1) * (extents.x - inset);
            target.y += (c & 2 ? 1 : -1) * (extents.y - inset);
            target.z += (c & 4 ? 1 : -1) * (extents.z - inset);
        }
        const float3 to = float3_sub(target, eye);
        const float distance = float3_length(to);
        if (distance < 0.001f) {
            return 0;
        }
        RaycastVoxelData data = { 0 };
        const byte hit = raycast_terrain(world, character, local_terrain, eye, float3_scale(to, 1 / distance), distance,
            &data);
        if (hit != rayhit_terrain || data.distance >= distance) {
            return 0;
        }
    }
    return 1;
}

// a chunk the camera sees through a gap: any of a 6x6x6 grid of rays through it reaches it clear (the rays' truth,
//  for the 9 rays' hides the flood kept)
static inline byte zox_occ_dense_seen(ecs* world, entity character, float3 eye, entity chunk) {
    const float3 centre = float3_add(zox_getv(chunk, Position3D), zox_getv(chunk, Bounds3D));
    const float3 extents = zox_getv(chunk, Bounds3D);
    for (int c = 0; c < 216; c++) {
        const float3 target = {
            centre.x + extents.x * ((c % 6) / 2.5f - 1) * 0.95f,
            centre.y + extents.y * (((c / 6) % 6) / 2.5f - 1) * 0.95f,
            centre.z + extents.z * ((c / 36) / 2.5f - 1) * 0.95f
        };
        const float3 to = float3_sub(target, eye);
        const float distance = float3_length(to);
        RaycastVoxelData data = { 0 };
        const byte hit = raycast_terrain(world, character, local_terrain, eye, float3_scale(to, 1 / distance), distance,
            &data);
        if (hit != rayhit_terrain || data.distance >= distance) {
            return 1;
        }
    }
    return 0;
}

static inline float3 zox_occ_eye(ecs* world) {
    ecs_iter_t it = ecs_each_id(world, zox_id(Streamer));
    while (ecs_each_next(&it)) {
        for (int i = 0; i < it.count; i++) {
            const entity camera = it.entities[i];
            if (zox_has(camera, CameraPlanes) && zox_has(camera, Position3D)) {
                const float3 at = zox_getv(camera, Position3D);
                ecs_iter_fini(&it);
                return at;
            }
        }
    }
    return float3_zero;
}

static inline void zox_occ_measure(ecs* world, const char* where) {
    const double began = get_time_ms();
    const byte depth = zox_getv(local_terrain, NodeDepth);
    const int l = octree_size(depth);
    zox_occ_land land = { 0 };
    land.min = int3_single(INT32_MAX);
    int3 max = int3_single(INT32_MIN);
    land.chunks = malloc(sizeof(entity) * zox_occ_grid_max);
    land.positions = malloc(sizeof(int3) * zox_occ_grid_max);
    iter it = zox_children(world, local_terrain);
    while (zox_children_next(it)) {
        for (int j = 0; j < it.count && land.count < zox_occ_grid_max; j++) {
            const entity chunk = it.entities[j];
            if (!zox_has(chunk, Chunk3) || !zox_has(chunk, ChunkPosition)) {
                continue;
            }
            const int3 p = zox_getv(chunk, ChunkPosition);
            land.chunks[land.count] = chunk;
            land.positions[land.count++] = p;
            land.min = zox_occ_min(land.min, p);
            max = zox_occ_max(max, p);
        }
    }
    if (!land.count) {
        free(land.chunks);
        free(land.positions);
        return;
    }
    land.size = int3_add(int3_sub(max, land.min), int3_single(1));
    const int cells = land.size.x * land.size.y * land.size.z;
    land.at = malloc(sizeof(int) * cells);
    memset(land.at, 0xff, sizeof(int) * cells);
    for (int i = 0; i < land.count; i++) {
        const int3 q = int3_sub(land.positions[i], land.min);
        land.at[q.x + land.size.x * (q.y + land.size.y * q.z)] = i;
    }
    // each chunk's joins
    byte solidity[zox_light_solidity_length];
    memset(solidity, 1, zox_light_solidity_length);
    entity realm = 0;
    update_light_solidity(world, zox_get_link(world, local_terrain, BlockManagerLink), &realm, solidity);
    land.joins = malloc(zox_occ_dirs * land.count);
    land.visited = malloc(land.count);
    short* label = malloc(sizeof(short) * l * l * l);
    short* queue = malloc(sizeof(short) * l * l * l);
    for (int i = 0; i < land.count; i++) {
        zox_occ_joins(world, land.chunks[i], depth, solidity, land.joins[i], label, queue);
    }
    free(label);
    free(queue);
    const double joined = get_time_ms();
    // the camera's chunk
    const float3 eye = zox_occ_eye(world);
    const int3 eye_block = real_position_to_block_position(eye, zox_getv(local_terrain, BlockScale));
    const int start = zox_occ_index(&land, block_position_to_chunk_position(eye_block, depth));
    if (start < 0) {
        zox_log("[tst] occlusion_count: [%s] the camera's chunk isn't loaded", where);
    } else {
        const entity character = zox_tst_player_character(world);
        for (byte view = 1; view != 255; view--) {
            const double flood_began = get_time_ms();
            zox_occ_flood(world, &land, start, view);
            const double flooded = get_time_ms() - flood_began;
            int kept = 0, flood_hidden = 0, ray_hidden = 0, ray_only = 0, ray_wrong = 0, ray_seen = 0;
            double indices = 0, flood_indices = 0, ray_indices = 0;
            for (int i = 0; i < land.count; i++) {
                const entity chunk = land.chunks[i];
                if (view && !zox_occ_in_view(world, chunk)) {
                    continue;
                }
                kept++;
                const uint drawn = zox_occ_indices(world, chunk);
                indices += drawn;
                const byte by_flood = !land.visited[i];
                const byte by_rays = view && zox_occ_rays_hidden(world, character, eye, chunk);
                flood_hidden += by_flood;
                flood_indices += by_flood ? drawn : 0;
                ray_hidden += by_rays;
                ray_indices += by_rays ? drawn : 0;
                ray_only += by_rays && !by_flood;
                ray_wrong += by_rays && !by_flood && drawn;
                ray_seen += by_rays && !by_flood && drawn && zox_occ_dense_seen(world, character, eye, chunk);
            }
            zox_log("[tst] [metric] occlusion_count: [%s] %s chunks [%i] flood hides [%i] (%.0f%%, indices %.0f%%) "
                "in [%.2fms]", where, view ? "in view" : "all round", kept, flood_hidden, kept ? 100.0 * flood_hidden / kept : 0,
                indices ? 100 * flood_indices / indices : 0, flooded);
            if (view) {
                zox_log("[tst] [metric] occlusion_count: [%s] in view rays hide [%i] (%.0f%%, indices %.0f%%), [%i] of them "
                    "the flood kept ([%i] drawing, [%i] of those seen by a dense grid of rays: holes)", where, ray_hidden,
                    kept ? 100.0 * ray_hidden / kept : 0, indices ? 100 * ray_indices / indices : 0, ray_only, ray_wrong,
                    ray_seen);
            }
        }
    }
    zox_log("[tst] occlusion_count: [%s] [%i] chunks, joins made in [%.0fms] (%i blocks a side), all in [%.0fms]", where,
        land.count, joined - began, l, get_time_ms() - began);
    free(land.at);
    free(land.chunks);
    free(land.positions);
    free(land.joins);
    free(land.visited);
}

byte zox_tst_occlusion_count_ready(ecs* world) {
    if (zox_occ_stage == 0) {
        if (!zox_tst_player_spawn_ready(world)) {
            return 0;
        }
        zox_tst_waiting = "the land round the player to settle";
        const int busy = zox_tst_perf_busy(world);
        zox_tst_progress(-busy);
        zox_occ_settled = busy ? 0 : zox_occ_settled + 1;
        if (zox_occ_settled < 3) {
            return 0;
        }
        zox_occ_measure(world, "spawn");
        const entity character = zox_tst_player_character(world);
        zox_occ_spawn = zox_getv(character, Position3D);
        zox_occ_stage = 1;
        zox_occ_frames = 0;
        return 0;
    }
    // held up there a few frames: the frustum culled from there (its fall reset each frame)
    const char* up_text = getenv("zox_tst_occlusion_up");
    const float up = (up_text && up_text[0] ? atof(up_text) : 32) * zox_getv(local_terrain, BlockScale);
    const entity character = zox_tst_player_character(world);
    zox_setv(character, Position3D, float3_add(zox_occ_spawn, (float3) { 0, up, 0 }));
    if (zox_has(character, Velocity3D)) {
        zox_setv(character, Velocity3D, float3_zero);
    }
    zox_tst_waiting = "the camera above the land";
    if (++zox_occ_frames < 10) {
        return 0;
    }
    zox_occ_measure(world, "above");
    return 1;
}

void zox_tst_occlusion_count_check(ecs* world) {
    (void) world;
}
