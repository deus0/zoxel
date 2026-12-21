// Gpu meshing of vox model lods (doc/plans/chunks_refactor.md phase 4): a GpuMesh VoxLodMesh (zox_vox_gpu_meshing)
//  is meshed by the compute shader (fun/gpu_mesh.c) straight into its own buffers, the cpu's build skips it
//  - its model's voxels at its lod filled into a grid (gpu_mesh_grid_fill, terrain's, with each cell's sides), its
//      faces counted on the gpu: written only if they fit its room (MeshFaceRoom), its count read back
//      (vox_gpu_count_system, terrain's readback: gpu_mesh_counted) then drawn (MeshRenderCount); over its room it
//      keeps its last faces, its room grows to the count (GridFaces) and it's meshed again
//  - filled then dispatched at once (vox_gpu_mesh), or a frame apart: a body's filled on worker threads
//      (vox_gpu_fill), dispatched on the main thread (vox_gpu_dispatch, bones/sys/skeleton_gpu.c), its grid kept till
//      its count's back (meshed again from it if it didn't fit)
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
//      shows (cloned: a dropped or held item) meshed at once
GpuMesher zox_vox_gpu_mesher;
double zox_vox_gpu_budget_ms = 2.0;
uint zox_vox_gpu_budget_frame = UINT32_MAX;
double zox_vox_gpu_budget_used = 0;
byte zox_vox_gpu_rush = 0;      // after a gpu restore: every mesh in the next frame, as a cpu mesh's upload is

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

// meshes a tree at a depth into a mesh's buffers at once (filled, then dispatched), a vox_gpu_dispatch_* returned; its
//  trees locked by the caller. bounds_out its drawn voxels' corners (none: nothing dispatched, it has no faces), the
//  rest as vox_gpu_fill and vox_gpu_dispatch
static byte vox_gpu_mesh_tree(const VoxelNode* root, const VoxelNode** neighbors, const ColorRGBs* palette,
    const ColorGlows* glows, const byte* materials, byte node_depth, byte depth, byte kind, int3 size, float scale,
    guint2 mesh, guint colors, uint* room, uint wanted, float3* bounds_out, guint2* command, ulong* fence)
{
    if (!vox_gpu_mesher() || !palette->length) {
        return vox_gpu_dispatch_none;
    }
    byte* grid = calloc(gpu_mesh_grid_bytes(depth) * 2, 1);
    uint present = 0;
    gpu_mesh_shape shape;
    vox_gpu_fill(grid, root, neighbors, materials, kind, depth, &present, &shape);
    vox_gpu_bounds(shape.extent, size, scale, node_depth, depth, bounds_out);
    // its room the fill's count (or more read back), so it's dispatched once
    wanted = wanted > shape.faces ? wanted : shape.faces;
    const byte dispatched = !vox_gpu_drawn(&shape) ? vox_gpu_dispatch_none : vox_gpu_dispatch(grid, wanted, present,
        palette, glows, materials, node_depth, depth, kind, size, scale, mesh, colors, room, NULL, command, fence);
    free(grid);
    return dispatched;
}

// a model's materials (vox_material_table) and the depth it meshes at (no deeper than its voxels), 0 if it has no
//  voxels of kind (see through ones)
static inline byte vox_gpu_materials(ecs* world, entity vox, byte kind, byte* depth, byte* materials) {
    const byte node_depth = zox_getv(vox, NodeDepth);
    if (*depth > node_depth) {
        *depth = node_depth;
    }
    const byte other = vox_material_table(zox_has(vox, MaterialIDs) ? zox_get(vox, MaterialIDs) : NULL, materials);
    return other || kind == zox_block_material_solid;
}

// meshes one lod of a model into its buffers (mesh: indices x, vertices y; colors), a vox_gpu_dispatch_* returned
//  - bounds: its drawn voxels' lower and upper corners in its space; wanted: its GridFaces
byte vox_gpu_mesh(ecs* world, entity vox, byte depth, byte kind, guint2 mesh, guint colors, uint* room, uint wanted,
    float3* bounds_out, guint2* command, ulong* fence)
{
    if (!zox_valid(vox) || !zox_has(vox, VoxelNode) || !zox_has(vox, ColorRGBs) || !zox_has(vox, ChunkSize)) {
        return vox_gpu_dispatch_none;
    }
    byte materials[256];
    if (!vox_gpu_materials(world, vox, kind, &depth, materials)) {
        return vox_gpu_dispatch_none;
    }
    spinlock* lock = zox_octree_lock(world, vox);
    zox_octree_lock_begin(lock);
    const byte dispatched = vox_gpu_mesh_tree(zox_get(vox, VoxelNode), NULL, zox_get(vox, ColorRGBs),
        zox_has(vox, ColorGlows) ? zox_get(vox, ColorGlows) : NULL, materials, zox_getv(vox, NodeDepth), depth, kind,
        zox_getv(vox, ChunkSize), zox_getv(vox, BlockScale), mesh, colors, room, wanted, bounds_out, command, fence);
    zox_octree_lock_end(lock);
    return dispatched;
}

// a gpu mesh's count buffers and fence (MeshCommandGPULink, MeshFence), NULL without them
static inline guint2* vox_gpu_command_of(ecs* world, entity e) {
    return zox_has(e, MeshCommandGPULink) ? &zox_getm(e, MeshCommandGPULink)->value : NULL;
}

static inline ulong* vox_gpu_fence_of(ecs* world, entity e) {
    return zox_has(e, MeshFence) ? &zox_getm(e, MeshFence)->value : NULL;
}

// the faces its grid wants (GridFaces, read back when they didn't fit), 0 not known
static inline uint vox_gpu_wanted_of(ecs* world, entity e) {
    return zox_has(e, GridFaces) ? zox_getv(e, GridFaces) : 0;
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

// a mesh just meshed (a vox_gpu_dispatch_*): its corners (vertices, NULL set when filled); its count comes back
//  (vox_gpu_count_system), its last faces drawn till then; nothing dispatched or its buffers grown, nothing drawn
static inline void vox_gpu_meshed(ecs* world, entity e, byte dispatched, const float3* bounds, MeshRenderCount* count,
    MeshVertices* vertices)
{
    if (vertices) {
        vox_gpu_corners(vertices, dispatched != vox_gpu_dispatch_none, bounds);
    }
    if (dispatched != vox_gpu_dispatch_kept) {
        count->value = 0;
        mesh_clones_sync_gpu(world, e);
    }
}

void vox_lod_gpu_mesh_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(RenderDepth);
    zox_sys_in(MeshGPULink);
    zox_sys_in(ColorsGPULink);
    zox_sys_out(MeshFaceRoom);
    zox_sys_out(MeshRenderCount);
    zox_sys_out(MeshVertices);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(RenderDepth, depth);
        zox_sys_i(MeshGPULink, mesh);
        zox_sys_i(ColorsGPULink, colors);
        zox_sys_o(MeshFaceRoom, room);
        zox_sys_o(MeshRenderCount, count);
        zox_sys_o(MeshVertices, vertices);
        if (!mesh->value.x || !mesh->value.y || !colors->value) {
            continue;   // its buffers come with its initialize
        }
        const entity vox = zox_get_parent(world, e);
        if (zox_has(vox, ColorRGBs) && !zox_get(vox, ColorRGBs)->length) {
            continue;   // voxels not ready, built again on VoxelNodeDirty
        }
        // shown (cloned: an item dropped or held, waiting on it) before the rest of the realm's models
        static uint turn = UINT32_MAX;
        if (!zox_has(e, MeshCloned) && !vox_gpu_budget_turn(&turn)) {
            continue;
        }
        const double begin = get_time_ms();
        const byte kind = zox_has(e, TransparentMesh) ? zox_block_material_liquid : zox_block_material_solid;
        float3 bounds[2];
        const byte dispatched = vox_gpu_mesh(world, vox, depth->value, kind, mesh->value, colors->value, &room->value,
            vox_gpu_wanted_of(world, e), bounds, vox_gpu_command_of(world, e), vox_gpu_fence_of(world, e));
        zox_vox_gpu_budget_used += get_time_ms() - begin;
        vox_gpu_meshed(world, e, dispatched, bounds, count, vertices);
        zox_remove(e, BuildMesh);
    }
    zox_sys_on_end();
} zoxd_system(vox_lod_gpu_mesh_system);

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

// a colored chunk3 parent's chunk (a model bigger than a chunk, spawn_chunk3_parent_colored_chunk) on the gpu: its solid
//  voxels into its own mesh, its see through ones into its see through child, faces into its neighbours hidden as the
//  cpu's (chunk_colors_build_system); its parent's palette and material ids
void chunk_colors_gpu_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(VoxelNode);
    zox_sys_in(NodeDepth);
    zox_sys_in(RenderDepth);
    zox_sys_in(ChunkNeighbors);
    zox_sys_in(ColorRGBs);
    zox_sys_in(ChunkSize);
    zox_sys_in(BlockScale);
    zox_sys_in(MeshGPULink);
    zox_sys_in(ColorsGPULink);
    zox_sys_out(MeshFaceRoom);
    zox_sys_out(MeshRenderCount);
    zox_sys_out(MeshVertices);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(VoxelNode, voxels);
        zox_sys_i(NodeDepth, ndepth);
        zox_sys_i(RenderDepth, rdepth);
        zox_sys_i(ChunkNeighbors, neighbors);
        zox_sys_i(ColorRGBs, vcolors);
        zox_sys_i(ChunkSize, csize);
        zox_sys_i(BlockScale, scale);
        zox_sys_i(MeshGPULink, mesh);
        zox_sys_i(ColorsGPULink, colors);
        zox_sys_o(MeshFaceRoom, room);
        zox_sys_o(MeshRenderCount, count);
        zox_sys_o(MeshVertices, vertices);
        static uint turn = UINT32_MAX;
        if (!mesh->value.x || !mesh->value.y || !colors->value || !vox_gpu_budget_turn(&turn)) {
            continue;
        }
        const entity owner = vcolors->length ? e : zox_get_parent(world, e);
        const ColorRGBs* palette = vcolors->length ? vcolors :
            (zox_valid(owner) && zox_has(owner, ColorRGBs) ? zox_get(owner, ColorRGBs) : vcolors);
        if (!palette->length) {
            continue;
        }
        const ColorGlows* glows = zox_valid(owner) && zox_has(owner, ColorGlows) ? zox_get(owner, ColorGlows) : NULL;
        const double begin = get_time_ms();
        const VoxelNode* noctrees[6];
        for (byte j = 0; j < 6; j++) {
            noctrees[j] = neighbors->value[j] ? zox_get(neighbors->value[j], VoxelNode) : NULL;
        }
        byte materials[256];
        const byte other = vox_material_table(zox_has(owner, MaterialIDs) ? zox_get(owner, MaterialIDs) : NULL, materials);
        const byte depth = rdepth->value < ndepth->value ? rdepth->value : ndepth->value;
        spinlock* neighbor_locks[6];
        zox_octree_neighbor_locks(world, neighbors, neighbor_locks);
        spinlock* locked[7];
        const byte locked_count = zox_lock_voxel_trees(zox_octree_lock(world, e), neighbor_locks, locked);
        float3 bounds[2];
        byte dispatched = vox_gpu_mesh_tree(voxels, noctrees, palette, glows, materials, ndepth->value, depth,
            zox_block_material_solid, csize->value, scale->value, mesh->value, colors->value, &room->value,
            vox_gpu_wanted_of(world, e), bounds, vox_gpu_command_of(world, e), vox_gpu_fence_of(world, e));
        vox_gpu_meshed(world, e, dispatched, bounds, count, vertices);
        const entity shell = other ? vox_gpu_shell_of(world, e) : 0;
        if (zox_valid(shell) && zox_has(shell, GpuMesh)) {
            const guint2 shell_mesh = zox_getv(shell, MeshGPULink);
            const guint shell_colors = zox_getv(shell, ColorsGPULink);
            if (shell_mesh.x && shell_mesh.y && shell_colors) {
                dispatched = vox_gpu_mesh_tree(voxels, noctrees, palette, glows, materials, ndepth->value, depth,
                    zox_block_material_liquid, csize->value, scale->value, shell_mesh, shell_colors,
                    &zox_getm(shell, MeshFaceRoom)->value, vox_gpu_wanted_of(world, shell), bounds,
                    vox_gpu_command_of(world, shell), vox_gpu_fence_of(world, shell));
                vox_gpu_meshed(world, shell, dispatched, bounds, zox_getm(shell, MeshRenderCount),
                    zox_getm(shell, MeshVertices));
            }
        }
        zox_unlock_voxel_trees(locked, locked_count);
        zox_remove(e, BuildMesh);
        zox_vox_gpu_budget_used += get_time_ms() - begin;
    }
    zox_sys_on_end();
} zoxd_system(chunk_colors_gpu_system);

// a gpu vox mesh's count, read once the gpu's done (it never waits, gpu_mesh_counted as terrain's): fitting its room
//  it's drawn (a skeleton mesh built, its swap can go), its clones copy it and its kept grid's freed; over it nothing
//  was written, its last faces still drawn: its grid's faces kept (GridFaces) and it's meshed again, its room grown
//  to them first, from its kept grid (a body's, GridFilled) or its tree (BuildMesh: a lod, or a colored chunk, its see
//  through child's too)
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
                const byte own = zox_has(e, VoxLodMesh) || zox_has(e, ColorChunk) || grid;
                zox_add(own ? e : zox_get_parent(world, e), BuildMesh);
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
