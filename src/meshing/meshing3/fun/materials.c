// chunk materials: a terrain chunk's faces are built and meshed per block material (blocks/dat/model_types.c)
//  - chunk > a ChunkMaterial child per material its voxels have (its BlockMaterial, ActiveMesh)
//    > a ChunkMesh child per lod
//  - spawned when the chunk's voxels change (chunk_mesh_spawn_system), kept while the chunk lives
#define zox_chunk_meshes_max 32     // a chunk's lod meshes, over all its materials

#ifdef zox_tests
struct {
    uint material_calls;
    uint mesh_calls;
    uint depth_calls;
    uint children;
    byte exclude;
} zox_tst_material_stats;
#endif

// a chunk's materials, into an array of zox_block_materials
static inline uint get_chunk_materials(ecs* world, entity chunk, entity* materials) {
    const uint count = zox_get_children_by_id(world, chunk, materials, zox_block_materials, zox_id(ChunkMaterial));
#ifdef zox_tests
    if (!zox_tst_material_stats.exclude) {
        __atomic_add_fetch(&zox_tst_material_stats.material_calls, 1, __ATOMIC_RELAXED);
        __atomic_add_fetch(&zox_tst_material_stats.children, count, __ATOMIC_RELAXED);
    }
#endif
    return count;
}

// a chunk's material for a block material, 0 if it has none
static inline entity get_chunk_material(ecs* world, entity chunk, byte material) {
    entity materials[zox_block_materials];
    const uint count = get_chunk_materials(world, chunk, materials);
    for (uint i = 0; i < count; i++) {
        if (zox_getv(materials[i], BlockMaterial) == material) {
            return materials[i];
        }
    }
    return 0;
}

// a chunk's meshes, every material's and lod's, into an array of zox_chunk_meshes_max
static inline uint get_chunk_meshes(ecs* world, entity chunk, entity* meshes) {
    entity materials[zox_block_materials];
    const uint materials_count = get_chunk_materials(world, chunk, materials);
    uint count = 0;
    for (uint i = 0; i < materials_count; i++) {
#ifdef zox_tests
        if (!zox_tst_material_stats.exclude) {
            __atomic_add_fetch(&zox_tst_material_stats.mesh_calls, 1, __ATOMIC_RELAXED);
        }
#endif
        count += zox_get_children_by_id(world, materials[i], &meshes[count], zox_chunk_meshes_max - count, zox_id(ChunkMesh));
    }
    return count;
}

// each block's liquid height in eighths, by block index - 1; 0 is a full block
static inline void get_block_heights(ecs* world, entity manager, byte* heights) {
    memset(heights, 0, 255);
    const BlockLinks* blocks = zox_valid(manager) && zox_has(manager, BlockLinks) ? zox_get(manager, BlockLinks) : NULL;
    for (int i = 0; blocks && i < blocks->length && i < 255; i++) {
        const entity block = blocks->value[i];
        if (zox_valid(block) && zox_has(block, BlockWaterLevel)) {
            const byte level = zox_getv(block, BlockWaterLevel);
            heights[i] = level < zox_water_level_source ? level : 0;
        }
    }
}

// a chunk mesh's chunk: its material's parent
static inline entity get_chunk_mesh_chunk(ecs* world, entity mesh) {
    const entity material = zox_get_parent(world, mesh);
    return zox_valid(material) ? zox_get_parent(world, material) : 0;
}

// A temporary nearest-first view of chunks or their meshes. Distance stays on the chunk, never copied onto its meshes.
static inline void chunk_render_distance_order(ecs* world, const entity* entities, int count, int* order) {
    byte distances[count];
    for (int i = 0; i < count; i++) {
        const entity parent = zox_get_parent(world, entities[i]);
        const entity chunk = zox_valid(parent) && zox_has(parent, ChunkMaterial) ? zox_get_parent(world, parent) : entities[i];
        distances[i] = zox_valid(chunk) && zox_has(chunk, RenderDistance) ? zox_getv(chunk, RenderDistance) : 255;
        order[i] = i;
    }
    for (int i = 1; i < count; i++) {
        const int index = order[i];
        int j = i - 1;
        while (j >= 0 && (distances[order[j]] > distances[index] ||
            (distances[order[j]] == distances[index] && entities[order[j]] > entities[index])))
        {
            order[j + 1] = order[j];
            j--;
        }
        order[j + 1] = index;
    }
}

// a material's mesh at a depth, 0 if it has none
static inline entity chunk_mesh_at_depth(ecs* world, entity material, byte depth) {
#ifdef zox_tests
    if (!zox_tst_material_stats.exclude) {
        __atomic_add_fetch(&zox_tst_material_stats.depth_calls, 1, __ATOMIC_RELAXED);
    }
#endif
    if (!zox_alive(material)) {
        return 0;
    }
    iter it = zox_children(world, material);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity mesh = it.entities[i];
            if (zox_has(mesh, ChunkMesh) && zox_getv(mesh, RenderDepth) == depth) {
                zox_children_end(it);
                return mesh;
            }
        }
    }
    return 0;
}

static inline byte get_node_materials(const VoxelNode* node, const byte* table);

// the chunk's block materials that need a terrain mesh; air and model-only blocks don't
static inline byte chunk_mesh_material_mask(ecs* world, entity chunk) {
    const VoxelNode* voxels = zox_get(chunk, VoxelNode);
    if (!voxels) {
        return 255;
    }
    if (!has_children_VoxelNode(voxels) && !voxels->value) {
        return 0;
    }
    byte table[256];
    get_block_materials(world, zox_get_link(world, chunk, BlockManagerLink), table);
    spinlock* lock = zox_has(chunk, VoxelNodeLock) ? &zox_getm(chunk, VoxelNodeLock)->value : NULL;
    if (lock) {
        spin_lock_read(lock);
    }
    const byte mask = get_node_materials(voxels, table);
    if (lock) {
        spin_unlock_read(lock);
    }
    return mask & ~1;
}

static inline byte chunk_needs_mesh(ecs* world, entity chunk) {
    return chunk_mesh_material_mask(world, chunk) != 0;
}

// a needed mesh is missing, hidden, building, or uploading; air and model-only chunks need none
static inline byte chunk_meshes_loading(ecs* world, entity chunk) {
    entity materials[zox_block_materials];
    const uint count = get_chunk_materials(world, chunk, materials);
    byte needed = 0;
    for (uint i = 0; i < count; i++) {
        needed |= 1 << zox_getv(materials[i], BlockMaterial);
    }
    if (!needed || zox_has(chunk, VoxelNodeDirty) || zox_has(chunk, VoxelNodePostDirty) || zox_has(chunk, ChunkUpdate)) {
        needed = chunk_mesh_material_mask(world, chunk);
    }
    if (!needed) {
        return 0;
    }
    for (uint i = 0; i < count; i++) {
        const byte material = zox_getv(materials[i], BlockMaterial);
        if (!(needed & (1 << material))) {
            continue;
        }
        const entity mesh = zox_get_link(world, materials[i], ActiveMesh);
        if (!zox_valid(mesh) || zox_has(mesh, Disabled) || !zox_has(mesh, MeshBuilt) ||
            zox_has(mesh, BuildMesh) || zox_has(mesh, MeshDirty) || zox_has(mesh, MeshColorsDirty) ||
            (zox_has(mesh, MeshFence) && zox_getv(mesh, MeshFence)))
        {
            return 1;
        }
        needed &= ~(1 << material);
    }
    return needed != 0;
}

// stops the chunk's shown meshes building, as its depth changed and new ones take over
static inline void chunk_meshes_stop_building(ecs* world, entity chunk) {
    entity materials[zox_block_materials];
    const uint count = get_chunk_materials(world, chunk, materials);
    for (uint i = 0; i < count; i++) {
        const entity mesh = zox_get_link(world, materials[i], ActiveMesh);
        if (zox_valid(mesh) && !zox_has(mesh, BuildDisabled)) {
            zox_add(mesh, BuildDisabled);
        }
    }
}

// the faces showing at a voxel of a chunk at depth, a bit per direction (1 << (direction + 1)), by the meshes' rule
//  (sys/build_grid.c): beside a voxel that doesn't hide it (block_material_hides), across into its neighbour chunks,
//  into a missing one only its top; 0 for air. Worked out from the voxels, so it holds with gpu meshing too (the raycast
//  gizmo outlined nothing there: no SidesOctree was built for gpu meshed chunks)
static inline byte get_chunk_sides(ecs* world, entity chunk, byte depth, byte3 position) {
    if (!zox_valid(chunk) || !zox_has(chunk, VoxelNode)) {
        return 0;
    }
    byte materials[256];
    get_block_materials(world, zox_get_link(world, chunk, BlockManagerLink), materials);
    spinlock* lock = &(zox_getm(chunk, VoxelNodeLock)->value);
    spin_lock_read(lock);
    const byte voxel = getv_VoxelNode(zox_get(chunk, VoxelNode), depth, position);
    spin_unlock_read(lock);
    if (!voxel || materials[voxel] == zox_block_material_none) {
        return 0;
    }
    const int length = octree_size(depth);
    const ChunkNeighbors* neighbors = zox_get(chunk, ChunkNeighbors);
    byte sides = 0;
    for (byte d = 0; d < 6; d++) {
        int3 n = move_position(byte3_to_int3(position), d);
        entity holder = chunk;
        if (n.x < 0 || n.y < 0 || n.z < 0 || n.x >= length || n.y >= length || n.z >= length) {
            holder = neighbors->value[d];
            if (!zox_valid(holder) || !zox_has(holder, VoxelNode)) {
                sides |= (d == direction_up) << (d + 1);
                continue;
            }
            n = (int3) { (n.x + length) % length, (n.y + length) % length, (n.z + length) % length };
        }
        spinlock* holder_lock = &(zox_getm(holder, VoxelNodeLock)->value);
        spin_lock_read(holder_lock);
        const byte other = getv_VoxelNode(zox_get(holder, VoxelNode), depth, (byte3) { n.x, n.y, n.z });
        spin_unlock_read(holder_lock);
        sides |= !(other && block_material_hides(materials[other], materials[voxel])) << (d + 1);
    }
    return sides;
}

// the block materials in a voxel octree, a bit each (1 << material)
static inline byte get_node_materials(const VoxelNode* node, const byte* table) {
    if (!has_children_VoxelNode(node)) {
        return 1 << table[node->value];
    }
    const VoxelNode* kids = get_children_VoxelNode(node);
    byte mask = 0;
    for (byte i = 0; i < 8 && kids; i++) {
        mask |= get_node_materials(&kids[i], table);
    }
    return mask;
}
