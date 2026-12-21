// Gpu meshing of skeleton meshes (doc/plans/chunks_refactor.md phase 4): a GpuMesh SkeletonMesh (zox_vox_gpu_meshing)
//  is meshed, coloured and weighted by the compute shader (chunks3/sys/vox_gpu.c) in one go: its vertices' two bones
//  and weight by generate.c's rule (bone_parts_vertex) from its vox's bones grid, into its BoneIndexGPULink
//  - BuildMesh: voxels changed, or its skeleton did (bone_index_generate_system asks for it instead of the weights)
//  - it waits while its vox's voxels are changing (its parts table may be newer than them, generate.c)
//  - filled on worker threads (skeleton_mesh_grid_system: its voxels, sides and bones in GridVoxels, its corners into
//      MeshVertices), then GridFilled: dispatched the next frame on the main thread (skeleton_mesh_gpu_system)
//      (doc/plans/model_grids.md: a 128³ body's 7-10ms off the frame); its faces counted on the gpu
//  - then MeshBuilt once its count is back (vox_gpu_count_system): skeleton_meshes_system swaps it in; over its room
//      it's dispatched again from its kept grid, grown (GridFaces), the grid freed once it fits
#define zox_skeleton_mesh_grid_budget_ms 3.0     // a worker thread's, filling grids (as terrain's)

// its skeleton's bones skin it: bones on, and its count fits a byte each
static inline byte skeleton_gpu_skinned(const BoneLinks* bones) {
    return !disable_bones && bones->length && bones->length <= 255;
}

// its vox's bones at depth in gpu_mesh_grid's layout: each cell's bone (bone_parts_most), 255 air and round it; not
//  skinned every cell air, every vertex the first bone's (as generate_weights' zeroes)
static void skeleton_gpu_bones_grid(ecs* world, entity vox, byte skinned, byte depth, byte* grid) {
    memset(grid, 255, gpu_mesh_grid_bytes(depth));
    if (!skinned || !zox_has(vox, BoneNode) || !zox_has(vox, CombineBones)) {
        return;
    }
    const int size = octree_size(depth);
    const int length = size + 2;
    byte* bones = malloc(size * size * size);
    bone_parts_fill(bones, size, zox_get(vox, CombineBones), zox_get(vox, BoneNode), 0, depth, int3_zero);
    for (int x = 0; x < size; x++)
    for (int y = 0; y < size; y++) {
        memcpy(grid + ((x + 1) * length + y + 1) * length + 1, bones + (x * size + y) * size, size);
    }
    free(bones);
}

// NOTE: Fills a gpu skeleton mesh's grids from its vox (BuildMesh): worker threads, within a budget a thread
void skeleton_mesh_grid_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_budget(skeleton_mesh_grid, zox_skeleton_mesh_grid_budget_ms);
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(RenderDepth);
    zox_sys_out(GridVoxels);
    zox_sys_out(GridFaces);
    zox_sys_out(MeshVertices);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(RenderDepth, render_depth);
        zox_sys_o(GridVoxels, grid);
        zox_sys_o(GridFaces, wanted);
        zox_sys_o(MeshVertices, vertices);
        if (zox_sys_budget_spent(skeleton_mesh_grid)) {
            break;
        }
        // a stale mesh (its voxels changed, a new one building) keeps its old faces and weights
        if (zox_has(e, SkeletonMeshStale)) {
            zox_remove(e, BuildMesh);
            continue;
        }
        const entity skeleton = zox_get_parent(world, e);
        const entity vox = get_skeleton_vox(world, skeleton);
        if (!zox_valid(vox) || !zox_has(skeleton, BoneLinks) || zox_has(vox, VoxelNodeDirty) ||
            zox_has(vox, VoxelNodePostDirty) || zox_has(vox, ChunkUpdate) ||
            (zox_has(vox, ColorRGBs) && !zox_get(vox, ColorRGBs)->length))
        {
            continue;
        }
        zox_sys_budget_start(skeleton_mesh_grid);
        byte depth = render_depth->value;
        byte materials[256];
        byte drawn = 0;
        float3 bounds[2];
        if (zox_has(vox, VoxelNode) && zox_has(vox, ColorRGBs) && zox_has(vox, ChunkSize) &&
            vox_gpu_materials(world, vox, zox_block_material_solid, &depth, materials))
        {
            const size_t cells = gpu_mesh_grid_bytes(depth);
            resize_GridVoxels(grid, cells * 3);
            if (grid->value) {
                memset(grid->value, 0, cells * 2);
                uint present;
                gpu_mesh_shape shape;
                spinlock* lock = zox_octree_lock(world, vox);
                zox_octree_lock_begin(lock);
                vox_gpu_fill(grid->value, zox_get(vox, VoxelNode), NULL, materials, zox_block_material_solid, depth,
                    &present, &shape);
                drawn = vox_gpu_drawn(&shape);
                // its room the fill's count (or more read back), so it's dispatched once
                wanted->value = wanted->value > shape.faces ? wanted->value : shape.faces;
                if (drawn) {
                    skeleton_gpu_bones_grid(world, vox, skeleton_gpu_skinned(zox_get(skeleton, BoneLinks)), depth,
                        grid->value + cells * 2);
                }
                zox_octree_lock_end(lock);
                vox_gpu_bounds(shape.extent, zox_getv(vox, ChunkSize), zox_getv(vox, BlockScale),
                    zox_getv(vox, NodeDepth), depth, bounds);
            }
        }
        // nothing drawn: no grid, no faces
        if (!drawn) {
            resize_GridVoxels(grid, 0);
        }
        vox_gpu_corners(vertices, drawn, bounds);
        zox_remove(e, BuildMesh);
        zox_add(e, GridFilled);
        zox_sys_budget_end(skeleton_mesh_grid);
    }
    zox_sys_on_end();
} zoxd_system(skeleton_mesh_grid_system);

// NOTE: Meshes a gpu skeleton mesh from its filled grids (GridFilled), uploads and dispatches them; main thread (the
//  gpu's), its kind's turn of the models' budget. Its grid's kept till its count's back (vox_gpu_count_system: meshed
//  again from it, bigger, if it didn't fit), then freed
void skeleton_mesh_gpu_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(RenderDepth);
    zox_sys_in(MeshGPULink);
    zox_sys_in(ColorsGPULink);
    zox_sys_in(BoneIndexGPULink);
    zox_sys_in(GridFaces);
    zox_sys_out(GridVoxels);
    zox_sys_out(MeshFaceRoom);
    zox_sys_out(MeshRenderCount);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(RenderDepth, render_depth);
        zox_sys_i(MeshGPULink, mesh);
        zox_sys_i(ColorsGPULink, colors);
        zox_sys_i(BoneIndexGPULink, weights);
        zox_sys_i(GridFaces, wanted);
        zox_sys_o(GridVoxels, grid);
        zox_sys_o(MeshFaceRoom, room);
        zox_sys_o(MeshRenderCount, count);
        if (!mesh->value.x || !mesh->value.y || !colors->value || !weights->value) {
            continue;   // its buffers come with its initialize
        }
        const entity skeleton = zox_get_parent(world, e);
        const entity vox = get_skeleton_vox(world, skeleton);
        // stale since it filled (its voxels changed, a new one building): it keeps its old faces and weights
        if (zox_has(e, SkeletonMeshStale) || !zox_valid(vox) || !zox_has(skeleton, BoneLinks)) {
            resize_GridVoxels(grid, 0);
            zox_remove(e, GridFilled);
            continue;
        }
        // its kind's turn (one a frame at least): a realm's models meshing used it all, a body waited unbuilt
        static uint turn = UINT32_MAX;
        if (!vox_gpu_budget_turn(&turn)) {
            continue;
        }
        const double begin = get_time_ms();
        byte dispatched = vox_gpu_dispatch_none;
        byte depth = render_depth->value;
        byte materials[256];
        if (grid->length && vox_gpu_materials(world, vox, zox_block_material_solid, &depth, materials)) {
            // its vox's depth changed since it filled: filled again
            if (grid->length != (int) gpu_mesh_grid_bytes(depth) * 3) {
                resize_GridVoxels(grid, 0);
                zox_remove(e, GridFilled);
                zox_add(e, BuildMesh);
                continue;
            }
            const BoneLinks* bones = zox_get(skeleton, BoneLinks);
            vox_gpu_skin skin = { .weights = weights->value, .bones_count = bones->length };
            if (skeleton_gpu_skinned(bones)) {
                byte parents[256];
                memset(parents, 255, sizeof(parents));
                bone_parents_fill(world, bones, parents);
                memcpy(skin.parents, parents, sizeof(skin.parents));
            } else {
                skin.bones_count = 0;
                memset(skin.parents, 255, sizeof(skin.parents));
            }
            dispatched = vox_gpu_dispatch(grid->value, wanted->value, 1u << OCTREE_INDEX(0, 0, 0),
                zox_get(vox, ColorRGBs), zox_has(vox, ColorGlows) ? zox_get(vox, ColorGlows) : NULL, materials,
                zox_getv(vox, NodeDepth), depth, zox_block_material_solid, zox_getv(vox, ChunkSize),
                zox_getv(vox, BlockScale), mesh->value, colors->value, &room->value, &skin,
                vox_gpu_command_of(world, e), vox_gpu_fence_of(world, e));
        }
        zox_vox_gpu_budget_used += get_time_ms() - begin;
        vox_gpu_meshed(world, e, dispatched, NULL, count, NULL);
        if (dispatched == vox_gpu_dispatch_none) {
            resize_GridVoxels(grid, 0);
        }
        zox_remove(e, GridFilled);
        // built now (no faces), or once its count's back (vox_gpu_count_system)
        if (!vox_gpu_pending(world, e)) {
            zox_add(e, MeshBuilt);
        }
    }
    zox_sys_on_end();
} zoxd_system(skeleton_mesh_gpu_system);
