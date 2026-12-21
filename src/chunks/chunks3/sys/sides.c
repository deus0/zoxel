// a neighbour unsettled: every face into it shows (chunk_side_depth)

// a chunk's faces: which show is worked out from its voxels and its neighbours' (sys/build_grid.c, the meshes' rule),
//  these are the pieces of it shared: what hides a face, the depths chunks draw at, locking their trees together

// a node's block material, every block solid without a table
static inline byte node_material(
    const byte* materials,
    const VoxelNode* node)
{
    byte value = node->value;
    if (!value) {
        return zox_block_material_none;
    }
    return materials ?
        materials[value] :
        zox_block_material_solid;
}

// delves down a voxel node, but only one one side
// Returns 0 if any of it doesn't hide a face of the material (air, a see through other material)
static inline byte get_node_sides_all_hide(
    const byte* materials,
    byte material,
    const VoxelNode* node,
    byte axis,
    byte side,
    byte distance)
{
    if (!node) {
        return 0;
    }
    // at end of node tree, return if it hides
    if (!distance || !has_children_VoxelNode(node)) {
        return block_material_hides(node_material(materials, node), material);
    }
    VoxelNode* kids = get_children_VoxelNode(node);
    if (!kids) {
        zox_loge("get_node_sides_all_hide: null children.");
        return 0;
    }
    distance--;
    const byte* indices = side_child_indices[axis][side];
    for (byte i = 0; i < 4; i++) {
        if (!get_node_sides_all_hide(
            materials,
            material,
            &kids[indices[i]],
            axis,
            side,
            distance
        )) {
            return 0;
        }
    }
    return 1;
}

// TODO: Only generate sides at target depth
static inline byte zox_lock_voxel_trees(
    spinlock* root_lock,
    spinlock** neighbor_locks,
    spinlock** locked_locks)
{
    byte count = 0;
    if (root_lock) {
        locked_locks[count++] = root_lock;
    }
    for (byte i = 0; i < 6; i++) {
        spinlock* lock = neighbor_locks[i];
        if (!lock) {
            continue;
        }
        byte duplicate = 0;
        for (byte j = 0; j < count; j++) {
            if (locked_locks[j] == lock) {
                duplicate = 1;
                break;
            }
        }
        if (!duplicate) {
            locked_locks[count++] = lock;
        }
    }
    // Deterministic ordering.
    for (byte i = 1; i < count; i++) {
        spinlock* lock = locked_locks[i];
        uintptr_t key = (uintptr_t) lock;
        byte j = i;
        while (j > 0 &&
            (uintptr_t) locked_locks[j - 1] > key)
        {
            locked_locks[j] = locked_locks[j - 1];
            j--;
        }
        locked_locks[j] = lock;
    }
    for (byte i = 0; i < count; i++) {
        spin_lock(locked_locks[i]);
    }
    return count;
}

static inline void zox_unlock_voxel_trees(
    spinlock** locked_locks,
    byte count)
{
    for (byte i = count; i > 0; i--) {
        spin_unlock(locked_locks[i - 1]);
    }
}

// what a sided mesh's fill finds of its middle tree by walking its nodes (gpu_mesh_grid_fill), no pass over its cells
typedef struct {
    int3 extent[2];     // its drawn cells' (kind's) lower and upper corners: a model's bounds
    uint faces;         // its drawn cells' faces that show (their neighbour's side doesn't hide, as the shader's
                        //  face_shows), before greedy merges them: its room (the gpu counts what it writes)
} gpu_mesh_shape;

// a drawn node's outer cells' faces that show (gpu_mesh_shape's faces): each cell one past its sides whose side
//  facing it doesn't hide (the sides grid's bit d ^ 1); start its corner in the grid (the middle tree's: one past it
//  is still in the grid)
static inline uint gpu_mesh_node_faces(const byte* sides, int3 start, int span, int length) {
    uint faces = 0;
    for (byte d = 0; d < 6; d++) {
        const byte axis = d >> 1;
        const int plane = d & 1 ? span : -1;
        for (int a = 0; a < span; a++)
        for (int b = 0; b < span; b++) {
            const int3 p = axis == 0 ? (int3) { plane, a, b } : axis == 1 ? (int3) { a, plane, b } :
                (int3) { a, b, plane };
            faces += !((sides[((start.x + p.x) * length + start.y + p.y) * length + start.z + p.z] >> (d ^ 1)) & 1);
        }
    }
    return faces;
}

// a tree's sides that hide a kind's faces into a sided grid (gpu_mesh_grid_fill), cells past it skipped: each node at
//  target its bits, bit d its side facing d all hiding at full detail (get_node_sides_all_hide), as the cpu's colored
//  walk hides a face at a lod
static inline void gpu_mesh_grid_sides(const VoxelNode* node, const byte* materials, byte kind, byte depth, byte target,
    int3 position, int3 origin, byte* sides, int length)
{
    const int span = 1 << (target - depth);
    const int3 start = { origin.x + position.x * span, origin.y + position.y * span, origin.z + position.z * span };
    if (start.x >= length || start.y >= length || start.z >= length ||
        start.x + span <= 0 || start.y + span <= 0 || start.z + span <= 0)
    {
        return;
    }
    if (depth < target && has_children_VoxelNode(node)) {
        const VoxelNode* kids = get_children_VoxelNode(node);
        for (byte i = 0; i < octree_length; i++) {
            gpu_mesh_grid_sides(&kids[i], materials, kind, depth + 1, target, octree_child_position_int3(position, i),
                origin, sides, length);
        }
        return;
    }
    byte hides = 0;
    for (byte d = 0; d < 6; d++) {
        hides |= get_node_sides_all_hide(materials, kind, node, d >> 1, d & 1, 8) << d;
    }
    const int x0 = start.x < 0 ? 0 : start.x, x1 = start.x + span > length ? length : start.x + span;
    const int y0 = start.y < 0 ? 0 : start.y, y1 = start.y + span > length ? length : start.y + span;
    const int z0 = start.z < 0 ? 0 : start.z, z1 = start.z + span > length ? length : start.z + span;
    for (int x = x0; x < x1; x++)
    for (int y = y0; y < y1; y++) {
        memset(sides + (x * length + y) * length + z0, hides, z1 - z0);
    }
}

// the middle tree's shape (gpu_mesh_shape) from its filled sides grid, node by node: each drawn node at target its
//  corners and its outer cells' faces that show (a node's inner faces hide: its cells' sides all hide each other)
static inline void gpu_mesh_grid_shape(const VoxelNode* node, const byte* materials, byte kind, byte depth, byte target,
    int3 position, const byte* sides, int length, gpu_mesh_shape* shape)
{
    if (depth < target && has_children_VoxelNode(node)) {
        const VoxelNode* kids = get_children_VoxelNode(node);
        for (byte i = 0; i < octree_length; i++) {
            gpu_mesh_grid_shape(&kids[i], materials, kind, depth + 1, target, octree_child_position_int3(position, i),
                sides, length, shape);
        }
        return;
    }
    if (!node->value || materials[node->value] != kind) {
        return;
    }
    const int span = 1 << (target - depth);
    const int3 low = { position.x * span, position.y * span, position.z * span };
    int3* extent = shape->extent;
    extent[0] = (int3) { int_min(extent[0].x, low.x), int_min(extent[0].y, low.y), int_min(extent[0].z, low.z) };
    extent[1] = (int3) { int_max(extent[1].x, low.x + span), int_max(extent[1].y, low.y + span),
        int_max(extent[1].z, low.z + span) };
    shape->faces += gpu_mesh_node_faces(sides, (int3) { low.x + 1, low.y + 1, low.z + 1 }, span, length);
}

// a mesh's grid at depth (gpu_mesh_grid's layout: a cell of border round it, x then y then z, zeroed by the caller) from
//  its tree and the 26 round it (OCTREE_INDEX's order, NULL missing), its bit OCTREE_INDEX in the returned present
//  for each there: terrain's chunks (smooth_grid_fill) and models (chunks3 sys/vox_gpu.c), the cpu's alone
//  - locks: each tree's, held while it's read; NULL the caller holds them
//  - stops: each tree's drawn depth (a neighbour drawn coarser, its nodes fill their cubes), NULL each at depth
//  - sides (a sided mesh, a model's, NULL terrain's): each cell's sides that hide kind's faces (materials:
//      vox_material_table's, gpu_mesh_grid_sides); its neighbours' cells their sides alone, their voxels left air
//      (ambient occlusion stops at the chunk, vox_lookup_solid)
//  - shape (a sided mesh's, NULL none): its drawn cells' corners and faces, by node once its sides are all filled
//      (gpu_mesh_grid_shape): its bounds and room without a pass over its cells
static inline uint gpu_mesh_grid_fill(byte* voxels, byte* sides, const VoxelNode** trees, spinlock** locks, byte depth,
    const byte* stops, const byte* materials, byte kind, gpu_mesh_shape* shape)
{
    const int size = octree_size(depth);
    const int length = size + 2;
    uint present = 0;
    for (sbyte z = -1; z <= 1; z++)
    for (sbyte y = -1; y <= 1; y++)
    for (sbyte x = -1; x <= 1; x++) {
        const byte i = OCTREE_INDEX(x, y, z);
        if (!trees[i] || (locks && !locks[i])) {
            continue;
        }
        present |= 1u << i;
        const int3 origin = { x * size + 1, y * size + 1, z * size + 1 };
        if (locks) {
            spin_lock(locks[i]);
        }
        if (!sides || i == OCTREE_INDEX(0, 0, 0)) {
            octree_fill_grid_stop(trees[i], sizeof(VoxelNode), octree_type_offset_VoxelNode, 0, depth, int3_zero,
                origin, voxels, length, 0, stops ? stops[i] : depth);
        }
        if (sides) {
            gpu_mesh_grid_sides(trees[i], materials, kind, 0, depth, int3_zero, origin, sides, length);
        }
        if (locks) {
            spin_unlock(locks[i]);
        }
    }
    if (shape) {
        shape->extent[0] = int3_single(size);
        shape->extent[1] = int3_zero;
        shape->faces = 0;
        const byte middle = OCTREE_INDEX(0, 0, 0);
        if (sides && trees[middle] && (!locks || locks[middle])) {
            if (locks) {
                spin_lock(locks[middle]);
            }
            gpu_mesh_grid_shape(trees[middle], materials, kind, 0, depth, int3_zero, sides, length, shape);
            if (locks) {
                spin_unlock(locks[middle]);
            }
        }
    }
    return present;
}

// the depth a chunk draws at: its RenderDepth, no deeper than its voxels (NodeDepth only grows, a chunk the stream
//  left keeps its detail and draws coarser)
static inline byte chunk_drawn_depth(ecs* world, entity chunk) {
    const byte node_depth = zox_getv(chunk, NodeDepth);
    if (!zox_has(chunk, RenderDepth)) {
        return node_depth;
    }
    const byte render_depth = zox_getv(chunk, RenderDepth);
    return render_depth < node_depth ? render_depth : node_depth;
}

// what a chunk's neighbours work out their faces against: open while it's unsettled (its lod changing, ChunkLodDirty,
//  or generating), else the depth it draws (chunk_drawn_depth)
//  - unsettled it'll draw something else soon (a swap, voxels generated finer, its first mesh): built against what it
//    drew, a face it hid showed a hole when it changed first; open, faces it covers are behind its voxels, unseen, and
//    they're rebuilt against it once it settles (chunk_mesh_transition_system) (tst chunk_mesh_flicker)
static inline byte chunk_side_depth(ecs* world, entity chunk) {
    if (zox_has(chunk, ChunkLodDirty) || (zox_has(chunk, GenerateChunk) && zox_getv(chunk, GenerateChunk))) {
        return chunk_side_open;
    }
    return chunk_drawn_depth(world, chunk);
}

static inline byte chunk_active_depth(ecs* world, entity chunk);
static inline uint chunk_draw_revision(ecs* world, entity chunk);

// what a mesh built without a plan (MeshBorderDepths) reads of a neighbour: with atomic swaps the depth it shows
//  (chunk_active_depth), as a plan would; a swap replaces the meshes round it itself (transition.c). Open while it
//  was unsettled (chunk_side_depth, legacy swaps) a shown mesh rebuilt mid swap (smooth lights' "older than its
//  chunk's voxels", a planless BuildMesh) drew its whole border into the neighbour, stable once that settled, as
//  nothing rebuilt it (tst chunk_mesh_flicker: ~half its runs, both sides "swapping [0] to [n]")
//  - its materials at different depths (chunk_side_mixed, mid swap) it's the legacy rule's
static inline byte chunk_border_depth(ecs* world, entity neighbor) {
    if ((zox_has(neighbor, GenerateChunk) && zox_getv(neighbor, GenerateChunk)) ||
        (zox_has(neighbor, ChunkLodDirty) && zox_getv(neighbor, ChunkLodDirty) == zox_chunk_lod_dirty_generating))
    {
        return chunk_side_open;
    }
    if (zox_chunks3_atomic_transitions) {
        const byte active = chunk_active_depth(world, neighbor);
        if (active != chunk_side_mixed) {
            return active;
        }
    }
    return chunk_side_depth(world, neighbor);
}

// a chunk's meshes rebuild (BuildMesh), against its voxels and its neighbours' as they are then: its voxels or a
//  neighbour changed. Added even when one seems built already: a mesh building this frame had its BuildMesh's removal
//  deferred, has() still saw it, and it kept the faces from before (holes as lods changed). A mesh not spawned yet
//  starts building anyway (pre/mesh.c)
static inline void chunk_meshes_rebuild(ecs* world, entity chunk) {
    entity meshes[zox_chunk_meshes_max];
    const uint count = get_chunk_meshes(world, chunk, meshes);
    const ChunkNeighbors* neighbors = zox_get(chunk, ChunkNeighbors);
    for (uint i = 0; i < count; i++) {
        if (!zox_has(meshes[i], Disabled) && neighbors) {
            MeshBorderDepths planned;
            MeshBorderRevisions revisions;
            for (byte d = 0; d < 6; d++) {
                const entity neighbor = neighbors->value[d];
                planned.value[d] = chunk_active_depth(world, neighbor);
                revisions.value[d] = chunk_draw_revision(world, neighbor);
            }
            zox_set_data(meshes[i], MeshBorderDepths, planned);
            zox_set_data(meshes[i], MeshBorderRevisions, revisions);
        }
        zox_add(meshes[i], BuildMesh);
    }
}

// a chunk unloaded from its parent (its ChunkLinks): its neighbours now border the edge, their links to it cleared and
//  their old faces against it rebuilt, it's taken from the links and deleted. A column at once (streaming,
//  tunk_unload_system) skips up and down, those go with it; one alone (tst lod_light_flash) its six
static inline void chunk3_unload(ecs* world, entity chunk, ChunkLinks* links, int3 position, byte column) {
    const ChunkNeighbors* neighbors = zox_get(chunk, ChunkNeighbors);
    for (byte d = 0; d < chunk_neighbors_length; d++) {
        const entity neighbor = neighbors->value[d];
        if ((column && (d == direction_up || d == direction_down)) || !zox_valid(neighbor)) {
            continue;
        }
        ChunkNeighbors* back = zox_getm(neighbor, ChunkNeighbors);
        if (back->value[reverse_direction(d)] == chunk) {
            back->value[reverse_direction(d)] = 0;
            chunk_meshes_rebuild(world, neighbor);
        }
    }
    int3_hashmap_remove(links->value, position);
    zox_delete(chunk);
}

// its neighbours rebuild their faces against it (chunk_side_depth): it's unsettled now, or settled at another depth (a
//  face it hid at its old depth stayed hidden: holes where lods met as you walked about)
static inline void chunk_neighbors_rebuild_sides(ecs* world, entity chunk) {
    const ChunkNeighbors* neighbors = zox_get(chunk, ChunkNeighbors);
    for (byte n = 0; n < chunk_neighbors_length; n++) {
        const entity neighbor = neighbors->value[n];
        if (zox_valid(neighbor) && zox_has(neighbor, Chunk3)) {
            chunk_meshes_rebuild(world, neighbor);
        }
    }
}
