// Gpu meshing of vox model lods (doc/plans/chunks_refactor.md phase 4): a GpuMesh VoxLodMesh (zox_vox_gpu_meshing)
//  is meshed by the compute shader (fun/gpu_mesh.c) straight into its own buffers, the cpu's build skips it
//  - its tree at its lod filled into a grid on worker threads (vox_gpu_grid_system, a body's bones/sys/skeleton_gpu.c:
//      gpu_mesh_grid_fill, terrain's, with each cell's sides), its faces counted there (its room, GridFaces), then
//      dispatched the next frame on the main thread (vox_gpu_mesh_system, vox_gpu_dispatch_grid); the gpu counts what
//      it writes, read back (vox_gpu_count_system, terrain's readback: gpu_mesh_counted) then drawn
//      (MeshRenderCount); its grid kept till then: over its room (rare) it keeps its last faces, its room grows to the
//      count and it's meshed again from its kept grid
//  - one path for lods, colored chunk3 parents' chunks (their neighbours' trees round them) and their see through
//      children, and bodies: vox_gpu_source (its tree, palette, kind and depth), vox_gpu_fill_grid and
//      vox_gpu_dispatch_grid
//  - its kind's voxels only (a TransparentMesh's see through ones), coloured by its palette with ambient occlusion
//  - vertices in the model's space as the cpu's (bounds centred), vec4s (vox_instance_render reads them strided),
//      colours rgba8
//  - its MeshVertices only its drawn voxels' two far corners: its size for culling (instance_mesh_radius) and framing,
//      found as its grid's filled (by node, not a pass over its cells)
//  - one mesher (the program and its grid buffers) for every model, made on the first mesh, disposed with the gpu
//      (gpu_dispose_vox_gpu), its meshes meshed again after (gpu_restore_vox_gpu); each mesh its own command and count
//      buffers (MeshCommandGPULink)
//  - a main thread budget a frame shared by lods, chunks and skeleton meshes (a realm's models spawned at once), the rest
//      next frame; each kind its turn, one a frame at least whatever's spent (vox_gpu_budget_turn), and a lod something
//      shows (cloned: a dropped or held item) dispatched at once
GpuMesher zox_vox_gpu_mesher;
double zox_vox_gpu_budget_ms = 2.0;
uint zox_vox_gpu_budget_frame = UINT32_MAX;
double zox_vox_gpu_budget_used = 0;
byte zox_vox_gpu_rush = 0;      // after a gpu restore: every mesh in the next frame, as a cpu mesh's upload is
#define zox_vox_gpu_grid_budget_ms 3.0     // a worker thread's, filling grids (as terrain's)

// this frame's budget spent: leave the rest for the next
static inline byte vox_gpu_budget_spent() {
    if (zox_vox_gpu_budget_frame != ecs_run_count) {
        zox_vox_gpu_budget_frame = ecs_run_count;
        zox_vox_gpu_budget_used = 0;
        zox_vox_gpu_rush = zox_vox_gpu_rush == 1 ? 2 : 0;   // the frame after it was asked for
    }
    return zox_vox_gpu_budget_used >= zox_vox_gpu_budget_ms && !zox_disable_process_skips && !zox_vox_gpu_rush;
}

// a kind's turn (lods, chunks, skeleton meshes, its own turn frame): this frame's budget spent, unless the kind's
//  meshed none yet this frame; whichever kind ran first used it all and the others starved (a realm's item models
//  starved bodies, tst body_views; bodies then a dropped item's model, tst dropped_vox_item)
static inline byte vox_gpu_budget_turn(uint* turn) {
    if (vox_gpu_budget_spent() && *turn == ecs_run_count) {
        return 0;
    }
    *turn = ecs_run_count;
    return 1;
}

// a model's grids at depth into grid (gpu_mesh_grid_bytes(depth) each, zeroed): its voxels, then each cell's sides that
//  hide a kind's faces (gpu_mesh_grid_fill, terrain's fill: the shader's lights grid), a skinned one's bones after them
//  (the caller's); shape its drawn cells' corners and its faces (NULL none, gpu_mesh_shape), present its
//  trees' bits. Its faces aren't counted here: the gpu counts them (vox_gpu_count_system). The cpu's alone (a body's
//  on worker threads, bones/sys/skeleton_gpu.c), its trees locked by the caller
//  - materials: vox_material_table's, kind the mesh's
//  - neighbors: a chunk's 6 neighbour chunks' trees at depth (a colored chunk3 parent's), NULL a model alone
void vox_gpu_fill(byte* grid, const VoxelNode* root, const VoxelNode** neighbors, const byte* materials, byte kind,
    byte depth, uint* present, gpu_mesh_shape* shape)
{
    const VoxelNode* trees[27] = { NULL };
    trees[OCTREE_INDEX(0, 0, 0)] = root;
    for (byte d = 0; neighbors && d < 6; d++) {
        const int s = d & 1 ? 1 : -1;
        trees[OCTREE_INDEX(0, 0, 0) + (d >> 1 == 0 ? s : d >> 1 == 1 ? s * 3 : s * 9)] = neighbors[d];
    }
    *present = gpu_mesh_grid_fill(grid, grid + gpu_mesh_grid_bytes(depth), trees, NULL, depth, NULL, materials, kind,
        shape);
}

// does a model draw any cells (vox_gpu_fill's shape): none, it has no faces and isn't dispatched
static inline byte vox_gpu_drawn(const gpu_mesh_shape* shape) {
    return shape->extent[1].x > shape->extent[0].x;
}

// a model's drawn cells' corners (vox_gpu_fill's extent) in its space: size, scale its ChunkSize and BlockScale (centred,
//  as the cpu's), node_depth its tree's
static inline void vox_gpu_bounds(const int3* extent, int3 size, float scale, byte node_depth, byte depth,
    float3* bounds_out)
{
    const float3 bounds = calculate_vox_bounds(size, scale);
    const float voxel = scale * octree_size(node_depth) / octree_size(depth);
    for (byte b = 0; b < 2; b++) {
        bounds_out[b] = float3_add(float3_scale(float3_from_int3(extent[b]), voxel), float3_scale(bounds, -1));
    }
}

// the shared mesher, 0 without compute (the mesh goes back to the cpu)
static inline GpuMesher* vox_gpu_mesher() {
    if (!zox_vox_gpu_mesher.program) {
        if (!gpu_mesher_create(&zox_vox_gpu_mesher, 6)) {
            return NULL;
        }
        // greedy's scratch made with it (a gpu restore counts it back at once), for 32³ models, grown in place
        zox_vox_gpu_mesher.scratch_bytes = gpu_mesh_greedy_bytes(5);
        zox_vox_gpu_mesher.scratch = zox_gpu_storage_buffer(zox_vox_gpu_mesher.scratch_bytes, NULL);
    }
    return &zox_vox_gpu_mesher;
}

// a mesh's buffers grown to the faces its grid wants (its fill's count, gpu_mesh_shape, or GridFaces read back when
//  they didn't fit), no more: the count is its unmerged faces, all greedy can write; at least a voxel's (vulkan can't
//  bind empty buffers); weights a skinned mesh's, 0 unskinned. 1 when they grew: their faces are gone
static byte vox_gpu_room(GpuMesher* mesher, uint wanted, guint2 mesh, guint colors, guint weights, uint* room) {
    const uint faces = wanted > 6 ? wanted : 6;
    const byte grow = faces > *room;
    if (grow) {
        *room = faces;
        zox_gpu_storage_upload(mesh.x, (size_t) *room * 6 * sizeof(uint), NULL);
        zox_gpu_storage_upload(mesh.y, (size_t) *room * 4 * sizeof(float4), NULL);
        zox_gpu_storage_upload(colors, (size_t) *room * 4 * sizeof(uint), NULL);
        if (weights) {
            zox_gpu_storage_upload(weights, (size_t) *room * 4 * sizeof(uint), NULL);
        }
    }
    mesher->max_faces = *room;
    return grow;
}

// a model's filled grids (vox_gpu_fill) dispatched by a mesher, its buffers sized (max_faces) and its place set: its
//  kind's voxels, coloured by its palette (materials: vox_material_table's)
static void vox_gpu_mesh_grid(GpuMesher* mesher, const byte* grid, byte depth, uint present, const byte* materials,
    byte kind, const ColorRGBs* palette, const ColorGlows* glows)
{
    gpu_mesher_set_material(mesher, materials, kind);
    gpu_mesher_set_colors(mesher, palette->value, palette->length, glows ? glows->value : NULL, glows ? glows->length : 0,
        materials);
    mesher->sided = 1;
    mesher->edge_faces = 1;
    gpu_mesh_grid(mesher, grid, grid + gpu_mesh_grid_bytes(depth), depth, present, 0, NULL);
}

// a skeleton mesh's skinning (bones/sys/skeleton_gpu.c fills it): its weights buffer, its bones and their parents
typedef struct {
    guint weights;
    uint bones_count;
    uint parents[64];
} vox_gpu_skin;

// what vox_gpu_dispatch did
#define vox_gpu_dispatch_none 0     // nothing (no compute, no palette, no count buffers)
#define vox_gpu_dispatch_kept 1     // dispatched into its buffers, its last faces drawn till its count's back
#define vox_gpu_dispatch_grown 2    // dispatched into its buffers grown: their faces gone, nothing drawn till then

// a model's filled grids (vox_gpu_fill: present) meshed into a mesh's buffers (mesh: indices x, vertices y; colors), a
//  vox_gpu_dispatch_* returned; main thread, the gpu's. Its count comes back later (vox_gpu_count_system)
//  - wanted: the faces its grid wants (GridFaces, read back), 0 not known: its buffers as they are
//  - size, scale: its ChunkSize and BlockScale (its space centred, as the cpu's), node_depth its tree's
//  - skin: a skeleton mesh's, its grid's bones after its sides; NULL unskinned
//  - command, fence: its count buffers (MeshCommandGPULink, made here) and MeshFence; greedy meshing on, its faces
//      merge first (up to zox_greedy_depth_max)
byte vox_gpu_dispatch(const byte* grid, uint wanted, uint present, const ColorRGBs* palette, const ColorGlows* glows,
    const byte* materials, byte node_depth, byte depth, byte kind, int3 size, float scale, guint2 mesh, guint colors,
    uint* room, const vox_gpu_skin* skin, guint2* command, ulong* fence)
{
    GpuMesher* shared = vox_gpu_mesher();
    if (!shared || !palette->length || !command || !fence) {
        return vox_gpu_dispatch_none;
    }
    // its count buffers made with its first mesh (terrain's gpu restore makes them again by its room)
    if (!command->x) {
        *command = (guint2) { zox_gpu_storage_buffer(sizeof(zox_gpu_mesh_command_reset), zox_gpu_mesh_command_reset),
            zox_gpu_storage_buffer_read(sizeof(zox_gpu_mesh_count_reset), zox_gpu_mesh_count_reset) };
    }
    // the shared mesher, writing into this mesh's buffers, counting into its own
    GpuMesher mesher = *shared;
    mesher.indices = mesh.x;
    mesher.vertices = mesh.y;
    mesher.vertex_colors = colors;
    mesher.command = command->x;
    mesher.count = command->y;
    mesher.fence = 0;
    const float3 bounds = calculate_vox_bounds(size, scale);
    const float voxel = scale * octree_size(node_depth) / octree_size(depth);
    mesher.place = (float4) { -bounds.x, -bounds.y, -bounds.z, voxel };
    mesher.skinned = skin != NULL;
    if (skin) {
        mesher.vertex_lights = skin->weights;
        mesher.bones_count = skin->bones_count;
        memcpy(mesher.parents, skin->parents, sizeof(mesher.parents));
    }
    // merged on the gpu up to 64³ (its scratch, a key a face: 12MB there, 100MB at 128³)
    mesher.greedy = zox_greedy_mesh && depth <= zox_greedy_depth_max;
    const byte grown = vox_gpu_room(&mesher, wanted, mesh, colors, skin ? skin->weights : 0, room);
    vox_gpu_mesh_grid(&mesher, grid, depth, present, materials, kind, palette, glows);
    shared->scratch_bytes = mesher.scratch_bytes;   // grown in place
    zox_gpu_fence_dispose(*fence);
    *fence = mesher.fence;
    return grown ? vox_gpu_dispatch_grown : vox_gpu_dispatch_kept;
}

// a gpu mesh's count buffers and fence (MeshCommandGPULink, MeshFence), NULL without them
static inline guint2* vox_gpu_command_of(ecs* world, entity e) {
    return zox_has(e, MeshCommandGPULink) ? &zox_getm(e, MeshCommandGPULink)->value : NULL;
}

static inline ulong* vox_gpu_fence_of(ecs* world, entity e) {
    return zox_has(e, MeshFence) ? &zox_getm(e, MeshFence)->value : NULL;
}

// is a mesh's count coming back (vox_gpu_count_system reads it)
static inline byte vox_gpu_pending(ecs* world, entity e) {
    return zox_has(e, MeshFence) && zox_getv(e, MeshFence);
}

// a mesh's corners (MeshVertices, culling): its drawn voxels' (vox_gpu_bounds), none without any
static inline void vox_gpu_corners(MeshVertices* vertices, byte drawn, const float3* bounds) {
    resize_MeshVertices(vertices, drawn ? 2 : 0);
    if (drawn) {
        vertices->value[0] = bounds[0];
        vertices->value[1] = bounds[1];
    }
}

// a mesh just meshed (a vox_gpu_dispatch_*): its count comes back (vox_gpu_count_system), its last faces drawn till
//  then; nothing dispatched or its buffers grown, nothing drawn
static inline void vox_gpu_meshed(ecs* world, entity e, byte dispatched, MeshRenderCount* count) {
    if (dispatched != vox_gpu_dispatch_kept) {
        count->value = 0;
        mesh_clones_sync_gpu(world, e);
    }
}

// what a gpu vox mesh meshes: its tree's entity (vox: a lod's model, a colored chunk, a see through child's chunk, a
//  body's vox), what colours it (owner: its palette's, glows' and material ids'), its kind and the depth it's drawn at
//  (no deeper than its voxels), its materials (vox_material_table's: drawable, 0 if it has no voxels of its kind)
typedef struct {
    entity vox;
    entity owner;
    byte kind;
    byte depth;
    byte drawable;
    byte materials[256];
} vox_gpu_source;

// a source from its tree's and colours' entities; 0 not ready (no tree, no palette yet: it waits)
byte vox_gpu_source_set(ecs* world, vox_gpu_source* source, entity vox, entity owner, byte kind,
    byte depth)
{
    if (!zox_valid(vox) || !zox_has(vox, VoxelNode) || !zox_has(vox, ChunkSize) || !zox_valid(owner) ||
        !zox_has(owner, ColorRGBs) || !zox_get(owner, ColorRGBs)->length)
    {
        return 0;
    }
    const byte node_depth = zox_getv(vox, NodeDepth);
    source->vox = vox;
    source->owner = owner;
    source->kind = kind;
    source->depth = depth < node_depth ? depth : node_depth;
    const byte other = vox_material_table(zox_has(owner, MaterialIDs) ? zox_get(owner, MaterialIDs) : NULL,
        source->materials);
    source->drawable = other || kind == zox_block_material_solid;
    return 1;
}

// a lod's, a colored chunk's or its see through child's source: a lod its model's at its RenderDepth, a chunk its own
//  (its parent's palette when it has none), its see through child its chunk's
static inline byte vox_gpu_source_of(ecs* world, entity e, vox_gpu_source* source) {
    const byte kind = zox_has(e, TransparentMesh) ? zox_block_material_liquid : zox_block_material_solid;
    const entity vox = zox_has(e, ColorChunk) ? e : zox_get_parent(world, e);
    if (!zox_valid(vox)) {
        return 0;
    }
    const entity depth_of = zox_has(e, VoxLodMesh) ? e : vox;
    const entity owner = zox_has(vox, ColorRGBs) && zox_get(vox, ColorRGBs)->length ? vox :
        zox_get_parent(world, vox);
    return vox_gpu_source_set(world, source, vox, owner, kind, zox_getv(depth_of, RenderDepth));
}

// a source's tree's neighbours (a colored chunk's ChunkNeighbors: their trees, NULL each missing or a model alone),
//  their bits as vox_gpu_fill's present
static inline uint vox_gpu_neighbors(ecs* world, entity vox, const VoxelNode** trees) {
    const ChunkNeighbors* neighbors = zox_has(vox, ChunkNeighbors) ? zox_get(vox, ChunkNeighbors) : NULL;
    uint present = 1u << OCTREE_INDEX(0, 0, 0);
    for (byte d = 0; d < 6; d++) {
        const entity neighbor = neighbors ? neighbors->value[d] : 0;
        trees[d] = neighbor && zox_has(neighbor, VoxelNode) ? zox_get(neighbor, VoxelNode) : NULL;
        if (trees[d]) {
            const int s = d & 1 ? 1 : -1;
            present |= 1u << (OCTREE_INDEX(0, 0, 0) + (d >> 1 == 0 ? s : d >> 1 == 1 ? s * 3 : s * 9));
        }
    }
    return present;
}

// fills a gpu vox mesh's grid (GridVoxels: its voxels and sides, room for grids of them, a body's bones after) from its
//  source's tree and its neighbours' (lock: locked here, else by the caller), its faces (wanted: GridFaces, no fewer
//  than read back) and corners (MeshVertices); worker threads. 0 when nothing's drawn: its grid freed
byte vox_gpu_fill_grid(ecs* world, const vox_gpu_source* source, byte grids, GridVoxels* grid, uint* wanted,
    MeshVertices* vertices, byte lock)
{
    byte drawn = 0;
    float3 bounds[2];
    if (source->drawable) {
        const size_t cells = gpu_mesh_grid_bytes(source->depth);
        resize_GridVoxels(grid, cells * grids);
        if (grid->value) {
            memset(grid->value, 0, cells * 2);
            const entity vox = source->vox;
            const VoxelNode* neighbors[6];
            vox_gpu_neighbors(world, vox, neighbors);
            spinlock* locks[6];
            zox_octree_neighbor_locks(world, zox_has(vox, ChunkNeighbors) ? zox_get(vox, ChunkNeighbors) : NULL,
                locks);
            spinlock* locked[7];
            const byte locked_count = lock ? zox_lock_voxel_trees(zox_octree_lock(world, vox), locks, locked) : 0;
            uint present;
            gpu_mesh_shape shape;
            vox_gpu_fill(grid->value, zox_get(vox, VoxelNode), neighbors, source->materials, source->kind,
                source->depth, &present, &shape);
            zox_unlock_voxel_trees(locked, locked_count);
            drawn = vox_gpu_drawn(&shape);
            // its room the fill's count (or more read back), so it's dispatched once
            *wanted = *wanted > shape.faces ? *wanted : shape.faces;
            vox_gpu_bounds(shape.extent, zox_getv(vox, ChunkSize), zox_getv(vox, BlockScale),
                zox_getv(vox, NodeDepth), source->depth, bounds);
        }
    }
    if (!drawn) {
        resize_GridVoxels(grid, 0);
    }
    vox_gpu_corners(vertices, drawn, bounds);
    return drawn;
}

#define vox_gpu_dispatch_refill 3   // its depth changed since it filled: filled again (BuildMesh), nothing dispatched

// dispatches a gpu vox mesh's filled grid (GridFilled, grids as filled) from its source (NULL gone: nothing drawn),
//  main thread, a vox_gpu_dispatch_* returned: its count comes back (vox_gpu_count_system), its grid kept till then
//  (meshed again from it if it didn't fit), freed now if nothing was dispatched
byte vox_gpu_dispatch_grid(ecs* world, entity e, const vox_gpu_source* source, byte grids, GridVoxels* grid,
    uint wanted, const vox_gpu_skin* skin, guint2 mesh, guint colors, uint* room, MeshRenderCount* count)
{
    byte dispatched = vox_gpu_dispatch_none;
    if (source && grid->length) {
        if (grid->length != (int) gpu_mesh_grid_bytes(source->depth) * grids) {
            resize_GridVoxels(grid, 0);
            zox_remove(e, GridFilled);
            zox_add(e, BuildMesh);
            return vox_gpu_dispatch_refill;
        }
        const VoxelNode* neighbors[6];
        const entity vox = source->vox;
        const entity owner = source->owner;
        dispatched = vox_gpu_dispatch(grid->value, wanted, vox_gpu_neighbors(world, vox, neighbors),
            zox_get(owner, ColorRGBs), zox_has(owner, ColorGlows) ? zox_get(owner, ColorGlows) : NULL,
            source->materials, zox_getv(vox, NodeDepth), source->depth, source->kind, zox_getv(vox, ChunkSize),
            zox_getv(vox, BlockScale), mesh, colors, room, skin, vox_gpu_command_of(world, e),
            vox_gpu_fence_of(world, e));
    }
    vox_gpu_meshed(world, e, dispatched, count);
    if (dispatched == vox_gpu_dispatch_none) {
        resize_GridVoxels(grid, 0);
    }
    zox_remove(e, GridFilled);
    return dispatched;
}

byte zox_vox_gpu_mesher_disposed = 0;    // made again with the gpu

// the gpu's gone (android's context lost): the mesher goes with it
void gpu_dispose_vox_gpu(ecs* world) {
    (void) world;
    if (zox_vox_gpu_mesher.program) {
        gpu_mesher_dispose(&zox_vox_gpu_mesher);
        zox_vox_gpu_mesher_disposed = 1;
    }
}

// a new gpu: the mesher made again (as it was), every gpu meshed lod meshed again (their buffers made anew by
//  rendering's restore, its cpu uploads taken off: their arrays are empty)
void gpu_restore_vox_gpu(ecs* world) {
    if (zox_vox_gpu_mesher_disposed) {
        zox_vox_gpu_mesher_disposed = 0;
        vox_gpu_mesher();
    }
    zox_vox_gpu_rush = 1;
    zox_each_begin(MeshFaceRoom);
        zox_each_o(MeshFaceRoom, room);
        if (zox_has(e, VoxLodMesh) || zox_has(e, SkeletonMesh) || zox_has(e, ColorChunk)) {
            // one with count buffers: terrain's restore makes them again by its room, and zeroes it (gpu_restore.c)
            if (!zox_has(e, MeshCommandGPULink)) {
                room->value = 0;
            }
            zox_setv(e, MeshRenderCount, 0);
            zox_remove(e, MeshDirty);
            zox_remove(e, SkeletonMeshDirty);
            zox_add(e, BuildMesh);
        }
    zox_each_end();
}

// a colored chunk's see through child (set_chunk3_parent_colored_materials), 0 if it has none
static inline entity vox_gpu_shell_of(ecs* world, entity chunk) {
    iter it = zox_children(world, chunk);
    while (zox_children_next(it)) {
        for (int j = 0; j < it.count; j++) {
            if (zox_has(it.entities[j], TransparentMesh)) {
                const entity shell = it.entities[j];
                zox_children_end(it);
                return shell;
            }
        }
    }
    return 0;
}

// NOTE: Fills gpu vox meshes' grids (lods, colored chunks and their see through children) from their trees
//  (BuildMesh): worker threads, within a budget a thread; dispatched the next frame (vox_gpu_mesh_system). A colored
//  chunk's see through child fills after it
void vox_gpu_grid_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_budget(vox_gpu_grid, zox_vox_gpu_grid_budget_ms);
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GridVoxels);
    zox_sys_out(GridFaces);
    zox_sys_out(MeshVertices);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(GridVoxels, grid);
        zox_sys_o(GridFaces, wanted);
        zox_sys_o(MeshVertices, vertices);
        if (zox_sys_budget_spent(vox_gpu_grid)) {
            break;
        }
        vox_gpu_source source;
        if (!vox_gpu_source_of(world, e, &source)) {
            continue;   // voxels not ready, built again on VoxelNodeDirty
        }
        zox_sys_budget_start(vox_gpu_grid);
        vox_gpu_fill_grid(world, &source, 2, grid, &wanted->value, vertices, 1);
        if (zox_has(e, ColorChunk)) {
            const entity shell = vox_gpu_shell_of(world, e);
            if (zox_valid(shell) && zox_has(shell, GpuMesh)) {
                zox_add(shell, BuildMesh);
            }
        }
        zox_remove(e, BuildMesh);
        zox_add(e, GridFilled);
        zox_sys_budget_end(vox_gpu_grid);
    }
    zox_sys_on_end();
} zoxd_system(vox_gpu_grid_system);

// NOTE: Meshes gpu vox meshes (lods, colored chunks and their see through children) from their filled grids
//  (GridFilled): main thread (the gpu's), the models' budget; a lod something shows (cloned: a dropped or held item)
//  at once
void vox_gpu_mesh_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(MeshGPULink);
    zox_sys_in(ColorsGPULink);
    zox_sys_in(GridFaces);
    zox_sys_out(GridVoxels);
    zox_sys_out(MeshFaceRoom);
    zox_sys_out(MeshRenderCount);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(MeshGPULink, mesh);
        zox_sys_i(ColorsGPULink, colors);
        zox_sys_i(GridFaces, wanted);
        zox_sys_o(GridVoxels, grid);
        zox_sys_o(MeshFaceRoom, room);
        zox_sys_o(MeshRenderCount, count);
        if (!mesh->value.x || !mesh->value.y || !colors->value) {
            continue;   // its buffers come with its initialize
        }
        static uint turn = UINT32_MAX;
        if (!zox_has(e, MeshCloned) && !vox_gpu_budget_turn(&turn)) {
            continue;
        }
        const double begin = get_time_ms();
        vox_gpu_source source;
        if (!vox_gpu_source_of(world, e, &source)) {
            continue;   // voxels not ready, filled again on VoxelNodeDirty
        }
        vox_gpu_dispatch_grid(world, e, &source, 2, grid, wanted->value, NULL, mesh->value,
            colors->value, &room->value, count);
        zox_vox_gpu_budget_used += get_time_ms() - begin;
    }
    zox_sys_on_end();
} zoxd_system(vox_gpu_mesh_system);

// a gpu vox mesh's count, read once the gpu's done (it never waits, gpu_mesh_counted as terrain's): fitting its room
//  it's drawn (a skeleton mesh built, its swap can go), its clones copy it and its kept grid's freed; over it nothing
//  was written, its last faces still drawn: its grid's faces kept (GridFaces) and it's meshed again, its room grown
//  to them first, from its kept grid (GridFilled), or its tree if a newer fill took it (BuildMesh)
void vox_gpu_count_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(MeshCommandGPULink);
    zox_sys_out(MeshFence);
    zox_sys_out(MeshRenderCount);
    zox_sys_out(MeshFaceRoom);
    zox_sys_out(GridFaces);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(MeshCommandGPULink, command);
        zox_sys_o(MeshFence, fence);
        zox_sys_o(MeshRenderCount, count);
        zox_sys_o(MeshFaceRoom, room);
        zox_sys_o(GridFaces, wanted);
        uint faces = 0;
        if (!gpu_mesh_counted(&fence->value, command->value.y, &faces)) {
            continue;
        }
        GridVoxels* grid = zox_has(e, GridVoxels) ? zox_getm(e, GridVoxels) : NULL;
        if (faces > room->value) {
            wanted->value = faces;
            if (grid && grid->length) {
                zox_add(e, GridFilled);
            } else {
                zox_add(e, BuildMesh);
            }
            continue;
        }
        count->value = faces * 6;
        if (!faces && zox_has(e, MeshVertices)) {
            resize_MeshVertices(zox_getm(e, MeshVertices), 0);
        }
        // its grid, unless a newer one waits to be meshed
        if (grid && !zox_has(e, GridFilled)) {
            resize_GridVoxels(grid, 0);
        }
        if (zox_has(e, SkeletonMesh)) {
            zox_add(e, MeshBuilt);
        }
        mesh_clones_sync_gpu(world, e);
    }
    zox_sys_on_end();
} zoxd_system(vox_gpu_count_system);
